#pragma once

#include <chrono>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "models/trumpet_model.hpp"

namespace trumpet {

/// Port of `ExerciseResult` dataclass in exercise_model.py.
struct ExerciseResult {
    int score = 0;
    int total = 0;
    double percentage = 0.0;
    double duration = 0.0;  // seconds
    std::chrono::system_clock::time_point timestamp;
    std::string scale;  // legacy field, always "trumpet"
    std::vector<std::string> sequence;
    std::vector<std::optional<bool>> answers;
    std::vector<std::optional<double>> reaction_times;
};

/// Aggregated reaction-time stats for a single note.
struct ReactionStats {
    int count = 0;
    double total = 0.0;
    double average = 0.0;
};

/// Aggregated stats for the whole session.
struct SessionStats {
    int total_exercises = 0;
    int total_score = 0;
    int total_attempts = 0;
    double average_percentage = 0.0;
    double total_duration = 0.0;
};

/// Port of `src/models/exercise_model.py`.
///
/// Manages the lifecycle of an exercise: generation, scoring, reaction-time
/// tracking, and history aggregation.
class ExerciseModel {
public:
    /// Construct with a reference to the trumpet model.
    /// `seed` is optional — if 0, uses std::random_device.
    explicit ExerciseModel(const TrumpetModel& trumpet_model,
                           std::vector<ExerciseResult> initial_history = std::vector<ExerciseResult>{},
                           unsigned int seed = 0);

    /// Generate a random sequence of notes without consecutive repetitions.
    /// Returns the generated sequence.
    std::vector<std::string> generate_exercise(
        int length = 10,
        const std::vector<std::string>& allowed_notes = std::vector<std::string>{});

    /// Save the current result (if any) and generate a new sequence.
    std::vector<std::string> continue_exercise(
        int length = 10,
        const std::vector<std::string>& allowed_notes = std::vector<std::string>{});

    /// Current note to answer, or std::nullopt if exercise is complete.
    std::optional<std::string> get_current_note() const;

    /// Primary fingering for the current note, or std::nullopt.
    std::optional<Fingering> get_current_fingering() const;

    /// Check an answer. Returns (is_correct, correct_note).
    /// Advances the position and records the reaction time.
    std::pair<bool, std::optional<std::string>> check_answer(const Fingering& valves);

    /// True if all notes have been answered.
    bool is_complete() const;

    /// Progress in [0, 1].
    double get_progress() const;

    /// Percentage of correct answers so far.
    double get_score_percentage() const;

    /// Finish the exercise and return the result (also appended to history).
    ExerciseResult finish_exercise(const std::string& scale = "trumpet");

    /// Length of the current exercise.
    int get_exercise_length() const;

    /// Copy of the current sequence.
    std::vector<std::string> get_exercise_sequence() const;

    /// Copy of the answers so far.
    std::vector<std::optional<bool>> get_answers() const;

    /// Aggregate reaction times per note across the whole history.
    std::map<std::string, ReactionStats> get_reaction_stats_by_note() const;

    /// Aggregate stats for the whole session.
    SessionStats get_session_stats() const;

    /// Clear the history.
    void clear_history();

    // Public state (mirrors Python attributes for controller access).
    int score = 0;
    int total_attempts = 0;
    int current_position = 0;
    std::vector<ExerciseResult> results_history;

private:
    const TrumpetModel& trumpet_model_;
    std::vector<std::string> current_exercise_;
    std::optional<std::chrono::system_clock::time_point> start_time_;
    std::optional<std::chrono::system_clock::time_point> note_start_time_;
    std::vector<std::optional<bool>> answers_;
    std::vector<std::optional<double>> reaction_times_;
    std::mt19937 rng_;
};

} // namespace trumpet
