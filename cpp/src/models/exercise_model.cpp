#include "models/exercise_model.hpp"

#include <algorithm>
#include <chrono>

namespace trumpet {

namespace {

double seconds_between(std::chrono::system_clock::time_point a,
                       std::chrono::system_clock::time_point b)
{
    return std::chrono::duration<double>(b - a).count();
}

} // namespace

ExerciseModel::ExerciseModel(const TrumpetModel& trumpet_model,
                             std::vector<ExerciseResult> initial_history,
                             unsigned int seed)
    : results_history(std::move(initial_history))
    , trumpet_model_(trumpet_model)
{
    if (seed == 0) {
        std::random_device rd;
        rng_.seed(rd());
    } else {
        rng_.seed(seed);
    }
}

std::vector<std::string> ExerciseModel::generate_exercise(
    int length,
    const std::vector<std::string>& allowed_notes)
{
    current_exercise_.clear();

    const std::vector<std::string> all_notes =
        allowed_notes.empty() ? trumpet_model_.get_all_notes() : allowed_notes;

    if (all_notes.empty() || length <= 0) {
        return {};
    }

    // First note: random choice.
    std::uniform_int_distribution<std::size_t> dist(0, all_notes.size() - 1);
    std::string last_note = all_notes[dist(rng_)];
    current_exercise_.push_back(last_note);

    // Subsequent notes: avoid consecutive repetitions.
    for (int i = 1; i < length; ++i) {
        std::vector<std::string> possible;
        possible.reserve(all_notes.size());
        for (const auto& n : all_notes) {
            if (n != last_note) {
                possible.push_back(n);
            }
        }
        if (possible.empty()) {
            // Only one note available — repeat it.
            current_exercise_.push_back(last_note);
            continue;
        }
        std::uniform_int_distribution<std::size_t> d2(0, possible.size() - 1);
        const std::string& next_note = possible[d2(rng_)];
        current_exercise_.push_back(next_note);
        last_note = next_note;
    }

    // Reset exercise state.
    current_position = 0;
    score = 0;
    total_attempts = 0;
    start_time_ = std::chrono::system_clock::now();
    answers_.assign(static_cast<std::size_t>(length), std::nullopt);
    reaction_times_.assign(static_cast<std::size_t>(length), std::nullopt);
    note_start_time_ = std::chrono::system_clock::now();

    return current_exercise_;
}

std::vector<std::string> ExerciseModel::continue_exercise(
    int length,
    const std::vector<std::string>& allowed_notes)
{
    // Save the current result if there is one.
    if (!current_exercise_.empty() && start_time_) {
        ExerciseResult result;
        result.score = score;
        result.total = total_attempts;
        result.percentage = get_score_percentage();
        result.duration = seconds_between(*start_time_, std::chrono::system_clock::now());
        result.timestamp = std::chrono::system_clock::now();
        result.scale = "trumpet";
        result.sequence = current_exercise_;
        result.answers = answers_;
        result.reaction_times = reaction_times_;
        results_history.push_back(std::move(result));
    }

    return generate_exercise(length, allowed_notes);
}

std::optional<std::string> ExerciseModel::get_current_note() const
{
    if (current_position < static_cast<int>(current_exercise_.size())) {
        return current_exercise_[static_cast<std::size_t>(current_position)];
    }
    return std::nullopt;
}

std::optional<Fingering> ExerciseModel::get_current_fingering() const
{
    auto note = get_current_note();
    if (!note) {
        return std::nullopt;
    }
    return trumpet_model_.get_fingering(*note);
}

std::pair<bool, std::optional<std::string>> ExerciseModel::check_answer(
    const Fingering& valves)
{
    auto correct_note = get_current_note();
    ++total_attempts;

    if (!correct_note) {
        return {false, std::nullopt};
    }

    // Record reaction time for this note.
    if (note_start_time_) {
        const double reaction =
            seconds_between(*note_start_time_, std::chrono::system_clock::now());
        if (current_position < static_cast<int>(reaction_times_.size())) {
            reaction_times_[static_cast<std::size_t>(current_position)] = reaction;
        }
    }

    const bool is_correct =
        trumpet_model_.is_correct_fingering(*correct_note, valves);

    if (is_correct) {
        ++score;
        if (current_position < static_cast<int>(answers_.size())) {
            answers_[static_cast<std::size_t>(current_position)] = true;
        }
    } else {
        if (current_position < static_cast<int>(answers_.size())) {
            answers_[static_cast<std::size_t>(current_position)] = false;
        }
    }

    ++current_position;
    note_start_time_ = std::chrono::system_clock::now();

    return {is_correct, correct_note};
}

bool ExerciseModel::is_complete() const
{
    return current_position >= static_cast<int>(current_exercise_.size());
}

double ExerciseModel::get_progress() const
{
    if (current_exercise_.empty()) {
        return 0.0;
    }
    return static_cast<double>(current_position) /
           static_cast<double>(current_exercise_.size());
}

double ExerciseModel::get_score_percentage() const
{
    if (total_attempts == 0) {
        return 0.0;
    }
    return (static_cast<double>(score) / static_cast<double>(total_attempts)) * 100.0;
}

ExerciseResult ExerciseModel::finish_exercise(const std::string& scale)
{
    ExerciseResult result;
    result.score = score;
    result.total = total_attempts;
    result.percentage = get_score_percentage();
    result.duration = start_time_
        ? seconds_between(*start_time_, std::chrono::system_clock::now())
        : 0.0;
    result.timestamp = std::chrono::system_clock::now();
    result.scale = scale;
    result.sequence = current_exercise_;
    result.answers = answers_;
    result.reaction_times = reaction_times_;

    results_history.push_back(result);
    return result;
}

int ExerciseModel::get_exercise_length() const
{
    return static_cast<int>(current_exercise_.size());
}

std::vector<std::string> ExerciseModel::get_exercise_sequence() const
{
    return current_exercise_;
}

std::vector<std::optional<bool>> ExerciseModel::get_answers() const
{
    return answers_;
}

std::map<std::string, ReactionStats> ExerciseModel::get_reaction_stats_by_note() const
{
    std::map<std::string, ReactionStats> stats;

    for (const auto& result : results_history) {
        if (result.reaction_times.empty()) {
            continue;
        }
        for (std::size_t i = 0; i < result.sequence.size(); ++i) {
            if (i >= result.reaction_times.size()) {
                continue;
            }
            const auto& rt = result.reaction_times[i];
            if (!rt) {
                continue;
            }
            const std::string& note = result.sequence[i];
            auto& s = stats[note];
            ++s.count;
            s.total += *rt;
        }
    }

    for (auto& [note, s] : stats) {
        s.average = s.count > 0 ? s.total / static_cast<double>(s.count) : 0.0;
    }

    return stats;
}

SessionStats ExerciseModel::get_session_stats() const
{
    SessionStats stats;
    if (results_history.empty()) {
        return stats;
    }

    stats.total_exercises = static_cast<int>(results_history.size());
    for (const auto& r : results_history) {
        stats.total_score += r.score;
        stats.total_attempts += r.total;
        stats.total_duration += r.duration;
    }
    stats.average_percentage = stats.total_attempts > 0
        ? (static_cast<double>(stats.total_score) /
           static_cast<double>(stats.total_attempts)) * 100.0
        : 0.0;

    return stats;
}

void ExerciseModel::clear_history()
{
    results_history.clear();
}

} // namespace trumpet
