#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

#include "utils/i18n/translation_manager.hpp"
#include "utils/i18n/translator.hpp"

using trumpet::TranslationManager;
using trumpet::Translator;

namespace {

/// RAII helper: creates a temp directory with locale files.
struct TempLocales {
    std::filesystem::path path;

    TempLocales()
    {
        path = std::filesystem::temp_directory_path() /
               ("trumpet_tm_test_" + std::to_string(std::chrono::steady_clock::now()
                                                        .time_since_epoch()
                                                        .count()));
        std::filesystem::create_directories(path);

        write("it.json", R"JSON({
            "ui": {"note": "Nota:", "start": "Inizia"},
            "app": {"title": "Trumpet Trainer"}
        })JSON");

        write("en.json", R"JSON({
            "ui": {"note": "Note:", "start": "Start"},
            "app": {"title": "Trumpet Trainer"}
        })JSON");
    }

    ~TempLocales()
    {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }

    void write(const std::string& filename, const std::string& content)
    {
        std::ofstream f(path / filename);
        f << content;
    }
};

} // namespace

TEST(TranslationManagerTest, RegisterAppliesImmediately)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    std::string captured;
    tm.register_widget(1, "ui.note", [&captured](const std::string& s) {
        captured = s;
    });

    // The callback should have been invoked immediately with the Italian
    // translation (default language).
    EXPECT_EQ(captured, "Nota:");
}

TEST(TranslationManagerTest, ChangeLanguageUpdatesWidgets)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    std::string captured;
    tm.register_widget(1, "ui.note", [&captured](const std::string& s) {
        captured = s;
    });
    EXPECT_EQ(captured, "Nota:");

    EXPECT_TRUE(tm.change_language("en"));
    EXPECT_EQ(captured, "Note:");
}

TEST(TranslationManagerTest, ChangeUnknownLanguageReturnsFalse)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    EXPECT_FALSE(tm.change_language("xx"));
    // Language unchanged.
    EXPECT_EQ(t.current_language(), "it");
}

TEST(TranslationManagerTest, MultipleWidgetsUpdated)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    std::map<int, std::string> captured;
    tm.register_widget(1, "ui.note", [&captured](const std::string& s) { captured[1] = s; });
    tm.register_widget(2, "ui.start", [&captured](const std::string& s) { captured[2] = s; });
    tm.register_widget(3, "app.title", [&captured](const std::string& s) { captured[3] = s; });

    EXPECT_EQ(captured[1], "Nota:");
    EXPECT_EQ(captured[2], "Inizia");
    EXPECT_EQ(captured[3], "Trumpet Trainer");

    tm.change_language("en");
    EXPECT_EQ(captured[1], "Note:");
    EXPECT_EQ(captured[2], "Start");
    EXPECT_EQ(captured[3], "Trumpet Trainer");
}

TEST(TranslationManagerTest, UnregisterStopsUpdates)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    std::string captured;
    tm.register_widget(1, "ui.note", [&captured](const std::string& s) {
        captured = s;
    });
    EXPECT_EQ(captured, "Nota:");

    tm.unregister_widget(1);
    tm.change_language("en");
    // The callback should NOT have been called again.
    EXPECT_EQ(captured, "Nota:");
}

TEST(TranslationManagerTest, RegisteredCount)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    EXPECT_EQ(tm.get_registered_count(), 0u);
    tm.register_widget(1, "ui.note", [](const std::string&) {});
    tm.register_widget(2, "ui.start", [](const std::string&) {});
    EXPECT_EQ(tm.get_registered_count(), 2u);
    tm.unregister_widget(1);
    EXPECT_EQ(tm.get_registered_count(), 1u);
}

TEST(TranslationManagerTest, ClearRemovesAll)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    tm.register_widget(1, "ui.note", [](const std::string&) {});
    tm.register_widget(2, "ui.start", [](const std::string&) {});
    tm.clear();
    EXPECT_EQ(tm.get_registered_count(), 0u);
}

TEST(TranslationManagerTest, SignalEmittedOnLanguageChange)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    int signal_count = 0;
    tm.signal_language_changed().connect([&signal_count]() {
        ++signal_count;
    });

    tm.change_language("en");
    EXPECT_EQ(signal_count, 1);

    tm.change_language("it");
    EXPECT_EQ(signal_count, 2);

    // Unknown language: no signal.
    tm.change_language("xx");
    EXPECT_EQ(signal_count, 2);
}

TEST(TranslationManagerTest, MissingKeyFallsBackToKey)
{
    TempLocales tmp;
    Translator t(tmp.path);
    TranslationManager tm(t);

    std::string captured;
    tm.register_widget(1, "ui.nonexistent", [&captured](const std::string& s) {
        captured = s;
    });
    // The translator returns the key itself when the key is missing.
    EXPECT_EQ(captured, "ui.nonexistent");
}
