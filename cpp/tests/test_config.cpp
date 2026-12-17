#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>

#include "utils/config.hpp"

using trumpet::Config;
using trumpet::ExerciseResult;

namespace {

/// RAII helper: creates a temp directory and removes it on destruction.
struct TempDir {
    std::filesystem::path path;

    TempDir()
    {
        path = std::filesystem::temp_directory_path() /
               ("trumpet_test_" + std::to_string(std::chrono::steady_clock::now()
                                                     .time_since_epoch()
                                                     .count()));
        std::filesystem::create_directories(path);
    }

    ~TempDir()
    {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }

    std::filesystem::path config_file() const { return path / "config.json"; }
};

} // namespace

TEST(ConfigTest, DefaultsWhenFileMissing)
{
    TempDir tmp;
    Config cfg(tmp.config_file());

    EXPECT_EQ(cfg.get_int("exercise_length", -1), 10);
    EXPECT_TRUE(cfg.get_bool("show_hints", false));
    EXPECT_TRUE(cfg.get_bool("sound_enabled", false));
    EXPECT_EQ(cfg.get_string("language", ""), "it");
    EXPECT_FALSE(cfg.get_bool("use_english_notation", true));
    EXPECT_TRUE(cfg.get_bool("allow_alternate_fingerings", false));
    EXPECT_EQ(cfg.get_string("input_mode", ""), "keyboard");
    EXPECT_EQ(cfg.get_string("note_range_min", ""), "C4");
    EXPECT_EQ(cfg.get_string("note_range_max", ""), "C6");
    EXPECT_FALSE(cfg.get_bool("include_accidentals", true));
    EXPECT_EQ(cfg.get_string("note_display_mode", ""), "both");
    EXPECT_TRUE(cfg.get_bool("auto_start", false));
}

TEST(ConfigTest, CreatesFileOnFirstLoad)
{
    TempDir tmp;
    EXPECT_FALSE(std::filesystem::exists(tmp.config_file()));
    Config cfg(tmp.config_file());
    EXPECT_TRUE(std::filesystem::exists(tmp.config_file()));
}

TEST(ConfigTest, SetPersistsAcrossInstances)
{
    TempDir tmp;
    {
        Config cfg(tmp.config_file());
        cfg.set("language", "en");
        cfg.set("exercise_length", 20);
    }
    Config cfg2(tmp.config_file());
    EXPECT_EQ(cfg2.get_string("language", ""), "en");
    EXPECT_EQ(cfg2.get_int("exercise_length", 0), 20);
}

TEST(ConfigTest, UpdateSettingsPersists)
{
    TempDir tmp;
    {
        Config cfg(tmp.config_file());
        cfg.update_settings(nlohmann::json{
            {"language", "ru"},
            {"include_accidentals", true},
            {"note_range_min", "D4"},
        });
    }
    Config cfg2(tmp.config_file());
    EXPECT_EQ(cfg2.get_string("language", ""), "ru");
    EXPECT_TRUE(cfg2.get_bool("include_accidentals", false));
    EXPECT_EQ(cfg2.get_string("note_range_min", ""), "D4");
}

TEST(ConfigTest, MissingKeyReturnsDefault)
{
    TempDir tmp;
    Config cfg(tmp.config_file());
    EXPECT_EQ(cfg.get_int("nonexistent_key", 42), 42);
    EXPECT_EQ(cfg.get_string("nonexistent_key", "fallback"), "fallback");
    EXPECT_TRUE(cfg.get_bool("nonexistent_key", true));
}

TEST(ConfigTest, WrongTypeReturnsDefault)
{
    TempDir tmp;
    Config cfg(tmp.config_file());
    cfg.set("language", 123);  // wrong type: int instead of string
    EXPECT_EQ(cfg.get_string("language", "fallback"), "fallback");
}

TEST(ConfigTest, MissingKeysFilledFromDefaults)
{
    TempDir tmp;
    // Write a partial config file (only one key).
    {
        std::ofstream f(tmp.config_file());
        f << R"({"language": "en"})";
    }
    Config cfg(tmp.config_file());
    EXPECT_EQ(cfg.get_string("language", ""), "en");
    // Missing keys should be filled from defaults.
    EXPECT_EQ(cfg.get_int("exercise_length", -1), 10);
    EXPECT_TRUE(cfg.get_bool("show_hints", false));
}

TEST(ConfigTest, CorruptFileFallsBackToDefaults)
{
    TempDir tmp;
    {
        std::ofstream f(tmp.config_file());
        f << "not valid json {{{";
    }
    Config cfg(tmp.config_file());
    EXPECT_EQ(cfg.get_string("language", ""), "it");
    EXPECT_EQ(cfg.get_int("exercise_length", -1), 10);
}

TEST(ConfigTest, SaveAndLoadEmptyHistory)
{
    TempDir tmp;
    Config cfg(tmp.config_file());
    cfg.save_exercise_history({});
    auto loaded = cfg.load_exercise_history();
    EXPECT_TRUE(loaded.empty());
}

TEST(ConfigTest, SaveAndLoadHistoryRoundTrip)
{
    TempDir tmp;
    Config cfg(tmp.config_file());

    ExerciseResult r;
    r.score = 8;
    r.total = 10;
    r.percentage = 80.0;
    r.duration = 42.5;
    r.timestamp = std::chrono::system_clock::now();
    r.scale = "trumpet";
    r.sequence = {"C4", "E4", "G4"};
    r.answers = {true, false, true};
    r.reaction_times = {1.2, 2.5, std::nullopt};

    cfg.save_exercise_history({r});

    // Reload from a fresh Config instance to verify persistence.
    Config cfg2(tmp.config_file());
    auto loaded = cfg2.load_exercise_history();
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0].score, 8);
    EXPECT_EQ(loaded[0].total, 10);
    EXPECT_DOUBLE_EQ(loaded[0].percentage, 80.0);
    EXPECT_DOUBLE_EQ(loaded[0].duration, 42.5);
    EXPECT_EQ(loaded[0].scale, "trumpet");
    ASSERT_EQ(loaded[0].sequence.size(), 3u);
    EXPECT_EQ(loaded[0].sequence[0], "C4");
    EXPECT_EQ(loaded[0].sequence[1], "E4");
    EXPECT_EQ(loaded[0].sequence[2], "G4");
    ASSERT_EQ(loaded[0].answers.size(), 3u);
    EXPECT_TRUE(loaded[0].answers[0].value());
    EXPECT_FALSE(loaded[0].answers[1].value());
    EXPECT_TRUE(loaded[0].answers[2].value());
    ASSERT_EQ(loaded[0].reaction_times.size(), 3u);
    EXPECT_DOUBLE_EQ(loaded[0].reaction_times[0].value(), 1.2);
    EXPECT_DOUBLE_EQ(loaded[0].reaction_times[1].value(), 2.5);
    EXPECT_FALSE(loaded[0].reaction_times[2].has_value());
}

TEST(ConfigTest, UpdateRecentExerciseKeepsLast10)
{
    TempDir tmp;
    Config cfg(tmp.config_file());
    for (int i = 0; i < 15; ++i) {
        cfg.update_recent_exercise("trumpet", static_cast<double>(i));
    }
    auto recent = cfg.get("recent_exercises", nlohmann::json::array());
    ASSERT_TRUE(recent.is_array());
    EXPECT_EQ(recent.size(), 10u);
    // Most recent first: score 14 should be at index 0.
    EXPECT_DOUBLE_EQ(recent[0]["score"].get<double>(), 14.0);
}

TEST(ConfigTest, DefaultConfigHasAllExpectedKeys)
{
    auto defaults = Config::default_config();
    EXPECT_TRUE(defaults.contains("exercise_length"));
    EXPECT_TRUE(defaults.contains("show_hints"));
    EXPECT_TRUE(defaults.contains("sound_enabled"));
    EXPECT_TRUE(defaults.contains("theme"));
    EXPECT_TRUE(defaults.contains("recent_exercises"));
    EXPECT_TRUE(defaults.contains("language"));
    EXPECT_TRUE(defaults.contains("use_english_notation"));
    EXPECT_TRUE(defaults.contains("allow_alternate_fingerings"));
    EXPECT_TRUE(defaults.contains("input_mode"));
    EXPECT_TRUE(defaults.contains("note_range_min"));
    EXPECT_TRUE(defaults.contains("note_range_max"));
    EXPECT_TRUE(defaults.contains("include_accidentals"));
    EXPECT_TRUE(defaults.contains("note_display_mode"));
    EXPECT_TRUE(defaults.contains("auto_start"));
}
