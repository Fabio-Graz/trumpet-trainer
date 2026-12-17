#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>

#include "utils/i18n/translator.hpp"

using trumpet::Translator;

namespace {

/// RAII helper: creates a temp directory with locale files and removes it
/// on destruction.
struct TempLocales {
    std::filesystem::path path;

    TempLocales()
    {
        path = std::filesystem::temp_directory_path() /
               ("trumpet_i18n_test_" + std::to_string(std::chrono::steady_clock::now()
                                                          .time_since_epoch()
                                                          .count()));
        std::filesystem::create_directories(path);

        // Write a minimal Italian locale.
        // Note: use a custom raw-string delimiter (JSON) because the JSON
        // contains `)"` inside the percentage format string, which would
        // prematurely terminate a plain R"(...)" literal.
        write("it.json", R"JSON({
            "app": {"title": "Trumpet Trainer"},
            "ui": {
                "note": "Nota:",
                "correct": "Corrette: {score}/{total} ({percentage:.1f}%)",
                "nested": {"deep": "Valore profondo"}
            }
        })JSON");

        // Write a minimal English locale.
        write("en.json", R"JSON({
            "app": {"title": "Trumpet Trainer"},
            "ui": {
                "note": "Note:",
                "correct": "Correct: {score}/{total} ({percentage:.1f}%)"
            }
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

TEST(TranslatorTest, LoadsAllLocales)
{
    TempLocales tmp;
    Translator t(tmp.path);
    auto langs = t.available_languages();
    EXPECT_EQ(langs.size(), 2u);
    EXPECT_TRUE(std::find(langs.begin(), langs.end(), "it") != langs.end());
    EXPECT_TRUE(std::find(langs.begin(), langs.end(), "en") != langs.end());
}

TEST(TranslatorTest, DefaultLanguageIsItalian)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_EQ(t.current_language(), "it");
}

TEST(TranslatorTest, SetLanguageSwitches)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_TRUE(t.set_language("en"));
    EXPECT_EQ(t.current_language(), "en");
    EXPECT_EQ(t.tr("ui.note"), "Note:");
}

TEST(TranslatorTest, SetUnknownLanguageReturnsFalse)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_FALSE(t.set_language("xx"));
    EXPECT_EQ(t.current_language(), "it");  // unchanged
}

TEST(TranslatorTest, TrSimpleKey)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_EQ(t.tr("ui.note"), "Nota:");
    EXPECT_EQ(t.tr("app.title"), "Trumpet Trainer");
}

TEST(TranslatorTest, TrNestedKey)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_EQ(t.tr("ui.nested.deep"), "Valore profondo");
}

TEST(TranslatorTest, TrMissingKeyReturnsDefault)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_EQ(t.tr("ui.nonexistent", "fallback"), "fallback");
}

TEST(TranslatorTest, TrMissingKeyReturnsKeyIfNoDefault)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_EQ(t.tr("ui.nonexistent"), "ui.nonexistent");
}

TEST(TranslatorTest, TrMissingKeyInOneLanguageFallsBackToDefault)
{
    TempLocales tmp;
    Translator t(tmp.path);
    t.set_language("en");
    // "ui.nested.deep" exists only in Italian.
    EXPECT_EQ(t.tr("ui.nested.deep", "fallback"), "fallback");
}

TEST(TranslatorTest, HasKey)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_TRUE(t.has_key("ui.note"));
    EXPECT_TRUE(t.has_key("ui.nested.deep"));
    EXPECT_FALSE(t.has_key("ui.nonexistent"));
}

TEST(TranslatorTest, HasKeyRespectsCurrentLanguage)
{
    TempLocales tmp;
    Translator t(tmp.path);
    EXPECT_TRUE(t.has_key("ui.nested.deep"));  // Italian has it
    t.set_language("en");
    EXPECT_FALSE(t.has_key("ui.nested.deep"));  // English doesn't
}

TEST(TranslatorTest, MissingLocalesDirReturnsZero)
{
    Translator t(std::filesystem::path("/nonexistent/path/for/test"));
    EXPECT_EQ(t.available_languages().size(), 0u);
    // tr() still works — returns the default or the key.
    EXPECT_EQ(t.tr("ui.note", "fallback"), "fallback");
    EXPECT_EQ(t.tr("ui.note"), "ui.note");
}

TEST(TranslatorTest, CorruptLocaleFileIsSkipped)
{
    TempLocales tmp;
    tmp.write("xx.json", "not valid json {{{");
    Translator t(tmp.path);
    // The corrupt file is skipped; the two valid ones are loaded.
    auto langs = t.available_languages();
    EXPECT_EQ(langs.size(), 2u);
    EXPECT_TRUE(std::find(langs.begin(), langs.end(), "xx") == langs.end());
}
