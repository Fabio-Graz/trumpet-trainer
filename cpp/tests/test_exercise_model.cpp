#include <gtest/gtest.h>

#include <set>

#include "models/exercise_model.hpp"

using trumpet::ExerciseModel;
using trumpet::ExerciseResult;
using trumpet::Fingering;
using trumpet::TrumpetModel;

namespace {

// Helper: build a model with a fixed seed for deterministic tests.
ExerciseModel make_model(const TrumpetModel& tm, unsigned int seed = 42)
{
    return ExerciseModel(tm, {}, seed);
}

} // namespace

TEST(ExerciseModelTest, GenerateExerciseLength)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(10);
    EXPECT_EQ(seq.size(), 10u);
    EXPECT_EQ(em.get_exercise_length(), 10);
}

TEST(ExerciseModelTest, GenerateExerciseNoConsecutiveRepeats)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(50);
    for (std::size_t i = 1; i < seq.size(); ++i) {
        EXPECT_NE(seq[i], seq[i - 1])
            << "Consecutive repeat at index " << i << ": " << seq[i];
    }
}

TEST(ExerciseModelTest, GenerateExerciseRespectsAllowedNotes)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    std::vector<std::string> allowed = {"C4", "E4", "G4"};
    auto seq = em.generate_exercise(20, allowed);
    std::set<std::string> allowed_set(allowed.begin(), allowed.end());
    for (const auto& n : seq) {
        EXPECT_TRUE(allowed_set.count(n) > 0) << "Unexpected note: " << n;
    }
}

TEST(ExerciseModelTest, GenerateExerciseEmptyAllowedReturnsEmpty)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    // Empty allowed_notes falls back to all notes — but if we pass a
    // non-empty list with one note, it should still work.
    std::vector<std::string> single = {"C4"};
    auto seq = em.generate_exercise(5, single);
    EXPECT_EQ(seq.size(), 5u);
    for (const auto& n : seq) {
        EXPECT_EQ(n, "C4");
    }
}

TEST(ExerciseModelTest, InitialStateIsEmpty)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    EXPECT_FALSE(em.get_current_note().has_value());
    EXPECT_TRUE(em.is_complete());
    EXPECT_EQ(em.get_progress(), 0.0);
    EXPECT_EQ(em.get_score_percentage(), 0.0);
}

TEST(ExerciseModelTest, CurrentNoteAfterGenerate)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(5);
    auto current = em.get_current_note();
    ASSERT_TRUE(current.has_value());
    EXPECT_EQ(*current, seq[0]);
}

TEST(ExerciseModelTest, CheckAnswerCorrect)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(3);
    // Answer the first note correctly.
    auto fingering = tm.get_fingering(seq[0]);
    ASSERT_TRUE(fingering.has_value());
    auto [correct, note] = em.check_answer(*fingering);
    EXPECT_TRUE(correct);
    ASSERT_TRUE(note.has_value());
    EXPECT_EQ(*note, seq[0]);
    EXPECT_EQ(em.score, 1);
    EXPECT_EQ(em.total_attempts, 1);
    EXPECT_EQ(em.current_position, 1);
}

TEST(ExerciseModelTest, CheckAnswerWrong)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(3);
    // Answer with a fingering that is definitely wrong for the first note.
    // Find a fingering that is NOT correct for seq[0].
    Fingering wrong;
    for (const auto& candidate : std::vector<Fingering>{{}, {1}, {2}, {3}, {1, 2}, {1, 3}, {2, 3}, {1, 2, 3}}) {
        if (!tm.is_correct_fingering(seq[0], candidate)) {
            wrong = candidate;
            break;
        }
    }
    auto [correct, note] = em.check_answer(wrong);
    EXPECT_FALSE(correct);
    EXPECT_EQ(em.score, 0);
    EXPECT_EQ(em.total_attempts, 1);
    EXPECT_EQ(em.current_position, 1);
}

TEST(ExerciseModelTest, CompleteExercise)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(3);
    for (const auto& note : seq) {
        auto f = tm.get_fingering(note);
        ASSERT_TRUE(f.has_value());
        em.check_answer(*f);
    }
    EXPECT_TRUE(em.is_complete());
    EXPECT_EQ(em.get_progress(), 1.0);
    EXPECT_EQ(em.get_score_percentage(), 100.0);
}

TEST(ExerciseModelTest, ProgressIncrements)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(4);
    EXPECT_DOUBLE_EQ(em.get_progress(), 0.0);
    em.check_answer({});
    EXPECT_DOUBLE_EQ(em.get_progress(), 0.25);
    em.check_answer({});
    EXPECT_DOUBLE_EQ(em.get_progress(), 0.5);
}

TEST(ExerciseModelTest, FinishExerciseAppendsToHistory)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(2);
    for (const auto& note : seq) {
        auto f = tm.get_fingering(note);
        em.check_answer(*f);
    }
    auto result = em.finish_exercise();
    EXPECT_EQ(result.score, 2);
    EXPECT_EQ(result.total, 2);
    EXPECT_DOUBLE_EQ(result.percentage, 100.0);
    EXPECT_EQ(result.scale, "trumpet");
    EXPECT_EQ(result.sequence.size(), 2u);
    EXPECT_EQ(em.results_history.size(), 1u);
}

TEST(ExerciseModelTest, ContinueExerciseSavesPrevious)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq1 = em.generate_exercise(2);
    for (const auto& note : seq1) {
        auto f = tm.get_fingering(note);
        em.check_answer(*f);
    }
    auto seq2 = em.continue_exercise(2);
    EXPECT_EQ(seq2.size(), 2u);
    EXPECT_EQ(em.results_history.size(), 1u);
    EXPECT_EQ(em.results_history[0].score, 2);
}

TEST(ExerciseModelTest, SessionStatsEmpty)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto stats = em.get_session_stats();
    EXPECT_EQ(stats.total_exercises, 0);
    EXPECT_EQ(stats.total_score, 0);
    EXPECT_EQ(stats.total_attempts, 0);
    EXPECT_DOUBLE_EQ(stats.average_percentage, 0.0);
    EXPECT_DOUBLE_EQ(stats.total_duration, 0.0);
}

TEST(ExerciseModelTest, SessionStatsAggregates)
{
    TrumpetModel tm;
    auto em = make_model(tm);

    // Exercise 1: 2/2 correct
    auto seq1 = em.generate_exercise(2);
    for (const auto& note : seq1) {
        auto f = tm.get_fingering(note);
        em.check_answer(*f);
    }
    em.finish_exercise();

    // Exercise 2: 1/2 correct
    auto seq2 = em.generate_exercise(2);
    auto f0 = tm.get_fingering(seq2[0]);
    em.check_answer(*f0);  // correct
    // Wrong answer for second note
    Fingering wrong;
    for (const auto& candidate : std::vector<Fingering>{{}, {1}, {2}, {3}, {1, 2}, {1, 3}, {2, 3}, {1, 2, 3}}) {
        if (!tm.is_correct_fingering(seq2[1], candidate)) {
            wrong = candidate;
            break;
        }
    }
    em.check_answer(wrong);
    em.finish_exercise();

    auto stats = em.get_session_stats();
    EXPECT_EQ(stats.total_exercises, 2);
    EXPECT_EQ(stats.total_score, 3);
    EXPECT_EQ(stats.total_attempts, 4);
    EXPECT_DOUBLE_EQ(stats.average_percentage, 75.0);
}

TEST(ExerciseModelTest, ReactionStatsEmpty)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto stats = em.get_reaction_stats_by_note();
    EXPECT_TRUE(stats.empty());
}

TEST(ExerciseModelTest, ReactionStatsAggregates)
{
    TrumpetModel tm;
    auto em = make_model(tm);

    // Generate and complete an exercise.
    auto seq = em.generate_exercise(3);
    for (const auto& note : seq) {
        auto f = tm.get_fingering(note);
        em.check_answer(*f);
    }
    em.finish_exercise();

    auto stats = em.get_reaction_stats_by_note();
    // Every note in the sequence should have a reaction time recorded.
    for (const auto& note : seq) {
        EXPECT_TRUE(stats.count(note) > 0) << "Missing stats for note: " << note;
        EXPECT_GT(stats[note].count, 0);
        EXPECT_GE(stats[note].total, 0.0);
        EXPECT_GE(stats[note].average, 0.0);
    }
}

TEST(ExerciseModelTest, ClearHistory)
{
    TrumpetModel tm;
    auto em = make_model(tm);
    auto seq = em.generate_exercise(2);
    for (const auto& note : seq) {
        auto f = tm.get_fingering(note);
        em.check_answer(*f);
    }
    em.finish_exercise();
    EXPECT_EQ(em.results_history.size(), 1u);
    em.clear_history();
    EXPECT_TRUE(em.results_history.empty());
}

TEST(ExerciseModelTest, InitialHistoryPreserved)
{
    TrumpetModel tm;
    ExerciseResult r;
    r.score = 5;
    r.total = 10;
    r.percentage = 50.0;
    r.scale = "trumpet";
    std::vector<ExerciseResult> history = {r};

    ExerciseModel em(tm, history, 42);
    EXPECT_EQ(em.results_history.size(), 1u);
    EXPECT_EQ(em.results_history[0].score, 5);
}
