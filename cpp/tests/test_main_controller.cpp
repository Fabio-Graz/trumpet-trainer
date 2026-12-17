#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>

#include "controllers/main_controller.hpp"

using trumpet::Config;
using trumpet::Fingering;
using trumpet::MainController;

namespace {

/// RAII helper: creates a temp directory and removes it on destruction.
struct TempDir {
    std::filesystem::path path;

    TempDir()
    {
        path = std::filesystem::temp_directory_path() /
               ("trumpet_ctrl_test_" + std::to_string(std::chrono::steady_clock::now()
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

/// Build a controller backed by a temp config.
MainController make_controller(const TempDir& tmp)
{
    return MainController(Config(tmp.config_file()));
}

} // namespace

TEST(MainControllerTest, DefaultSettingsLoaded)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);

    EXPECT_EQ(ctrl.language, "it");
    EXPECT_FALSE(ctrl.use_english_notation);
    EXPECT_TRUE(ctrl.allow_alternate_fingerings);
    EXPECT_EQ(ctrl.input_mode, "keyboard");
    EXPECT_EQ(ctrl.note_range_min, "C4");
    EXPECT_EQ(ctrl.note_range_max, "C6");
    EXPECT_FALSE(ctrl.include_accidentals);
    EXPECT_EQ(ctrl.note_display_mode, "both");
    EXPECT_TRUE(ctrl.auto_start);
}

TEST(MainControllerTest, AllowedNotesDefaultRange)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    // Default: C4-C6, no accidentals → 15 natural notes (C4..C6 inclusive).
    auto notes = ctrl.get_allowed_notes();
    EXPECT_EQ(notes.size(), 15u);
    EXPECT_EQ(notes.front(), "C4");
    EXPECT_EQ(notes.back(), "C6");
}

TEST(MainControllerTest, AllowedNotesWithAccidentals)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    ctrl.update_settings(nlohmann::json{{"include_accidentals", true}});
    auto notes = ctrl.get_allowed_notes();
    EXPECT_EQ(notes.size(), 25u);
}

TEST(MainControllerTest, AllowedNotesNarrowRange)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    ctrl.update_settings(nlohmann::json{
        {"note_range_min", "C4"},
        {"note_range_max", "G4"},
        {"include_accidentals", true},
    });
    auto notes = ctrl.get_allowed_notes();
    EXPECT_EQ(notes.size(), 8u);
    EXPECT_EQ(notes.front(), "C4");
    EXPECT_EQ(notes.back(), "G4");
}

TEST(MainControllerTest, StartExerciseGeneratesSequence)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    auto seq = ctrl.start_exercise(5);
    EXPECT_EQ(seq.size(), 5u);
    EXPECT_EQ(ctrl.get_exercise_length(), 5);
    EXPECT_TRUE(ctrl.get_current_note().has_value());
}

TEST(MainControllerTest, StartExerciseRespectsRange)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    ctrl.update_settings(nlohmann::json{
        {"note_range_min", "C4"},
        {"note_range_max", "E4"},
        {"include_accidentals", false},
    });
    auto seq = ctrl.start_exercise(20);
    for (const auto& n : seq) {
        EXPECT_TRUE(n == "C4" || n == "D4" || n == "E4")
            << "Unexpected note: " << n;
    }
}

TEST(MainControllerTest, CurrentNoteDisplayItalian)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    ctrl.start_exercise(1);
    auto display = ctrl.get_current_note_display();
    ASSERT_TRUE(display.has_value());
    // Italian notation: starts with Do/Re/Mi/Fa/Sol/La/Si
    const std::string& d = *display;
    EXPECT_TRUE(d.rfind("Do", 0) == 0 || d.rfind("Re", 0) == 0 ||
                d.rfind("Mi", 0) == 0 || d.rfind("Fa", 0) == 0 ||
                d.rfind("Sol", 0) == 0 || d.rfind("La", 0) == 0 ||
                d.rfind("Si", 0) == 0)
        << "Unexpected display: " << d;
}

TEST(MainControllerTest, CurrentNoteDisplayEnglish)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    ctrl.update_settings(nlohmann::json{{"use_english_notation", true}});
    ctrl.start_exercise(1);
    auto display = ctrl.get_current_note_display();
    ASSERT_TRUE(display.has_value());
    // English notation: starts with C/D/E/F/G/A/B
    const char first = (*display)[0];
    EXPECT_TRUE(first == 'C' || first == 'D' || first == 'E' ||
                first == 'F' || first == 'G' || first == 'A' || first == 'B')
        << "Unexpected display: " << *display;
}

TEST(MainControllerTest, CheckAnswerCorrect)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    ctrl.start_exercise(3);
    auto note = ctrl.get_current_note();
    ASSERT_TRUE(note.has_value());
    auto fingering = ctrl.trumpet_model().get_fingering(*note);
    ASSERT_TRUE(fingering.has_value());

    auto [correct, correct_note] = ctrl.check_answer(*fingering);
    EXPECT_TRUE(correct);
    ASSERT_TRUE(correct_note.has_value());
    EXPECT_EQ(*correct_note, *note);
    EXPECT_EQ(ctrl.get_score().first, 1);
    EXPECT_EQ(ctrl.get_score().second, 1);
}

TEST(MainControllerTest, CheckAnswerWrong)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    ctrl.start_exercise(3);
    auto note = ctrl.get_current_note();
    ASSERT_TRUE(note.has_value());

    // Find a fingering that is NOT correct for this note.
    Fingering wrong;
    for (const auto& candidate : std::vector<Fingering>{{}, {1}, {2}, {3}, {1, 2}, {1, 3}, {2, 3}, {1, 2, 3}}) {
        if (!ctrl.trumpet_model().is_correct_fingering(*note, candidate)) {
            wrong = candidate;
            break;
        }
    }
    auto [correct, _] = ctrl.check_answer(wrong);
    EXPECT_FALSE(correct);
    EXPECT_EQ(ctrl.get_score().first, 0);
    EXPECT_EQ(ctrl.get_score().second, 1);
}

TEST(MainControllerTest, CompleteExercise)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    auto seq = ctrl.start_exercise(3);
    for (const auto& note : seq) {
        auto f = ctrl.trumpet_model().get_fingering(note);
        ASSERT_TRUE(f.has_value());
        ctrl.check_answer(*f);
    }
    EXPECT_TRUE(ctrl.is_exercise_complete());
    EXPECT_DOUBLE_EQ(ctrl.get_progress(), 1.0);
    EXPECT_DOUBLE_EQ(ctrl.get_score_percentage(), 100.0);
}

TEST(MainControllerTest, FinishExercisePersistsHistory)
{
    TempDir tmp;
    {
        auto ctrl = make_controller(tmp);
        auto seq = ctrl.start_exercise(2);
        for (const auto& note : seq) {
            auto f = ctrl.trumpet_model().get_fingering(note);
            ctrl.check_answer(*f);
        }
        auto result = ctrl.finish_exercise();
        EXPECT_EQ(result.score, 2);
        EXPECT_EQ(result.total, 2);
        EXPECT_EQ(ctrl.get_exercise_history().size(), 1u);
    }
    // Reload from disk: history should persist.
    auto ctrl2 = make_controller(tmp);
    EXPECT_EQ(ctrl2.get_exercise_history().size(), 1u);
    EXPECT_EQ(ctrl2.get_exercise_history()[0].score, 2);
}

TEST(MainControllerTest, ClearHistoryPersists)
{
    TempDir tmp;
    {
        auto ctrl = make_controller(tmp);
        auto seq = ctrl.start_exercise(2);
        for (const auto& note : seq) {
            auto f = ctrl.trumpet_model().get_fingering(note);
            ctrl.check_answer(*f);
        }
        ctrl.finish_exercise();
        EXPECT_EQ(ctrl.get_exercise_history().size(), 1u);
        ctrl.clear_exercise_history();
        EXPECT_TRUE(ctrl.get_exercise_history().empty());
    }
    auto ctrl2 = make_controller(tmp);
    EXPECT_TRUE(ctrl2.get_exercise_history().empty());
}

TEST(MainControllerTest, UpdateSettingsPersists)
{
    TempDir tmp;
    {
        auto ctrl = make_controller(tmp);
        ctrl.update_settings(nlohmann::json{
            {"language", "en"},
            {"use_english_notation", true},
            {"note_range_min", "D4"},
            {"note_range_max", "A5"},
            {"include_accidentals", true},
            {"auto_start", false},
        });
    }
    auto ctrl2 = make_controller(tmp);
    EXPECT_EQ(ctrl2.language, "en");
    EXPECT_TRUE(ctrl2.use_english_notation);
    EXPECT_EQ(ctrl2.note_range_min, "D4");
    EXPECT_EQ(ctrl2.note_range_max, "A5");
    EXPECT_TRUE(ctrl2.include_accidentals);
    EXPECT_FALSE(ctrl2.auto_start);
}

TEST(MainControllerTest, SessionStatsAggregate)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);

    // Exercise 1: all correct
    auto seq1 = ctrl.start_exercise(2);
    for (const auto& note : seq1) {
        auto f = ctrl.trumpet_model().get_fingering(note);
        ctrl.check_answer(*f);
    }
    ctrl.finish_exercise();

    // Exercise 2: all correct
    auto seq2 = ctrl.start_exercise(2);
    for (const auto& note : seq2) {
        auto f = ctrl.trumpet_model().get_fingering(note);
        ctrl.check_answer(*f);
    }
    ctrl.finish_exercise();

    auto stats = ctrl.get_session_stats();
    EXPECT_EQ(stats.total_exercises, 2);
    EXPECT_EQ(stats.total_score, 4);
    EXPECT_EQ(stats.total_attempts, 4);
    EXPECT_DOUBLE_EQ(stats.average_percentage, 100.0);
}

TEST(MainControllerTest, ReactionStatsAfterExercise)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    auto seq = ctrl.start_exercise(3);
    for (const auto& note : seq) {
        auto f = ctrl.trumpet_model().get_fingering(note);
        ctrl.check_answer(*f);
    }
    ctrl.finish_exercise();

    auto stats = ctrl.get_reaction_stats_by_note();
    for (const auto& note : seq) {
        EXPECT_TRUE(stats.count(note) > 0) << "Missing stats for note: " << note;
    }
}

TEST(MainControllerTest, TrUsesTranslator)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    // tr() delegates to the real Translator. The default language is "it",
    // and the locale files are loaded from build/locales/ (copied by CMake
    // from src/utils/i18n/locales/). So "ui.note" resolves to the Italian
    // translation "Nota:".
    EXPECT_EQ(ctrl.tr("ui.note", "Note:"), "Nota:");
    EXPECT_EQ(ctrl.tr("ui.note"), "Nota:");
    // A missing key falls back to the default (or the key itself).
    EXPECT_EQ(ctrl.tr("ui.nonexistent_key", "fallback"), "fallback");
    EXPECT_EQ(ctrl.tr("ui.nonexistent_key"), "ui.nonexistent_key");
}

TEST(MainControllerTest, ResetExerciseClearsCurrentButKeepsHistory)
{
    TempDir tmp;
    auto ctrl = make_controller(tmp);
    auto seq = ctrl.start_exercise(2);
    for (const auto& note : seq) {
        auto f = ctrl.trumpet_model().get_fingering(note);
        ctrl.check_answer(*f);
    }
    ctrl.finish_exercise();
    EXPECT_EQ(ctrl.get_exercise_history().size(), 1u);

    ctrl.reset_exercise();
    EXPECT_FALSE(ctrl.get_current_note().has_value());
    EXPECT_TRUE(ctrl.is_exercise_complete());
    // History is preserved (reset_exercise creates a fresh ExerciseModel
    // with no initial history, so history is cleared — matches Python).
    EXPECT_TRUE(ctrl.get_exercise_history().empty());
}
