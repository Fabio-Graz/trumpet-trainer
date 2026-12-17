#include "controllers/main_controller.hpp"

namespace trumpet {

MainController::MainController()
    : config_()
    , translator_()
    , translation_manager_(translator_)
{
    load_settings_from_config();
    translator_.set_language(language);
    exercise_model_ = std::make_unique<ExerciseModel>(
        trumpet_model_, config_.load_exercise_history());
}

MainController::MainController(Config config)
    : config_(std::move(config))
    , translator_()
    , translation_manager_(translator_)
{
    load_settings_from_config();
    translator_.set_language(language);
    exercise_model_ = std::make_unique<ExerciseModel>(
        trumpet_model_, config_.load_exercise_history());
}

void MainController::load_settings_from_config()
{
    language = config_.get_string("language", "it");
    use_english_notation = config_.get_bool("use_english_notation", false);
    allow_alternate_fingerings = config_.get_bool("allow_alternate_fingerings", true);
    input_mode = config_.get_string("input_mode", "keyboard");
    note_range_min = config_.get_string("note_range_min", "C4");
    note_range_max = config_.get_string("note_range_max", "C6");
    include_accidentals = config_.get_bool("include_accidentals", false);
    note_display_mode = config_.get_string("note_display_mode", "both");
    auto_start = config_.get_bool("auto_start", true);
}

void MainController::update_settings(const nlohmann::json& new_settings)
{
    if (new_settings.contains("language") && new_settings["language"].is_string()) {
        language = new_settings["language"].get<std::string>();
        // Switch the translator and update all registered widgets.
        translation_manager_.change_language(language);
    }
    if (new_settings.contains("use_english_notation") && new_settings["use_english_notation"].is_boolean()) {
        use_english_notation = new_settings["use_english_notation"].get<bool>();
    }
    if (new_settings.contains("allow_alternate_fingerings") && new_settings["allow_alternate_fingerings"].is_boolean()) {
        allow_alternate_fingerings = new_settings["allow_alternate_fingerings"].get<bool>();
    }
    if (new_settings.contains("input_mode") && new_settings["input_mode"].is_string()) {
        input_mode = new_settings["input_mode"].get<std::string>();
    }
    if (new_settings.contains("note_range_min") && new_settings["note_range_min"].is_string()) {
        note_range_min = new_settings["note_range_min"].get<std::string>();
    }
    if (new_settings.contains("note_range_max") && new_settings["note_range_max"].is_string()) {
        note_range_max = new_settings["note_range_max"].get<std::string>();
    }
    if (new_settings.contains("include_accidentals") && new_settings["include_accidentals"].is_boolean()) {
        include_accidentals = new_settings["include_accidentals"].get<bool>();
    }
    if (new_settings.contains("note_display_mode") && new_settings["note_display_mode"].is_string()) {
        note_display_mode = new_settings["note_display_mode"].get<std::string>();
    }
    if (new_settings.contains("auto_start") && new_settings["auto_start"].is_boolean()) {
        auto_start = new_settings["auto_start"].get<bool>();
    }

    config_.update_settings(new_settings);
}

std::vector<std::string> MainController::get_allowed_notes() const
{
    return trumpet_model_.get_notes_in_range(
        note_range_min, note_range_max, include_accidentals);
}

std::vector<std::string> MainController::start_exercise(int length)
{
    return exercise_model_->generate_exercise(length, get_allowed_notes());
}

std::vector<std::string> MainController::continue_exercise(int length)
{
    return exercise_model_->continue_exercise(length, get_allowed_notes());
}

ExerciseResult MainController::finish_exercise()
{
    ExerciseResult result = exercise_model_->finish_exercise("trumpet");
    config_.update_recent_exercise("trumpet", result.percentage);
    config_.save_exercise_history(exercise_model_->results_history);
    return result;
}

void MainController::reset_exercise()
{
    exercise_model_ = std::make_unique<ExerciseModel>(trumpet_model_);
}

std::optional<std::string> MainController::get_current_note() const
{
    return exercise_model_->get_current_note();
}

std::optional<std::string> MainController::get_current_note_display() const
{
    auto note = exercise_model_->get_current_note();
    if (!note) {
        return std::nullopt;
    }
    return trumpet_model_.note_to_display(*note, use_english_notation);
}

std::optional<Fingering> MainController::get_current_fingering() const
{
    return exercise_model_->get_current_fingering();
}

std::optional<std::string> MainController::get_current_fingering_display() const
{
    auto fingering = exercise_model_->get_current_fingering();
    if (!fingering) {
        return std::nullopt;
    }
    return trumpet_model_.fingering_to_string(*fingering);
}

std::pair<bool, std::optional<std::string>> MainController::check_answer(
    const Fingering& valves)
{
    return exercise_model_->check_answer(valves);
}

bool MainController::is_exercise_complete() const
{
    return exercise_model_->is_complete();
}

double MainController::get_progress() const
{
    return exercise_model_->get_progress();
}

double MainController::get_score_percentage() const
{
    return exercise_model_->get_score_percentage();
}

std::pair<int, int> MainController::get_score() const
{
    return {exercise_model_->score, exercise_model_->total_attempts};
}

std::vector<std::string> MainController::get_exercise_sequence() const
{
    return exercise_model_->get_exercise_sequence();
}

int MainController::get_exercise_length() const
{
    return exercise_model_->get_exercise_length();
}

std::vector<std::optional<bool>> MainController::get_answers() const
{
    return exercise_model_->get_answers();
}

int MainController::get_current_position() const
{
    return exercise_model_->current_position;
}

std::vector<ExerciseResult> MainController::get_exercise_history() const
{
    return exercise_model_->results_history;
}

void MainController::clear_exercise_history()
{
    exercise_model_->clear_history();
    config_.save_exercise_history({});
}

SessionStats MainController::get_session_stats() const
{
    return exercise_model_->get_session_stats();
}

std::map<std::string, ReactionStats> MainController::get_reaction_stats_by_note() const
{
    return exercise_model_->get_reaction_stats_by_note();
}

std::string MainController::tr(const std::string& key, const std::string& default_value) const
{
    return translator_.tr(key, default_value);
}

} // namespace trumpet
