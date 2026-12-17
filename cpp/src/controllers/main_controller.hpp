#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "models/exercise_model.hpp"
#include "models/trumpet_model.hpp"
#include "utils/config.hpp"
#include "utils/i18n/translation_manager.hpp"
#include "utils/i18n/translator.hpp"

namespace trumpet {

/// Port of `src/controllers/main_controller.py`.
///
/// Coordinates the models and (later) the views. Owns the Config, the
/// TrumpetModel, and the ExerciseModel. Exposes high-level methods that
/// the view layer calls.
///
/// Note: i18n (Translator / TranslationManager) is deferred to a later
/// step. `tr()` currently returns the key unchanged; the i18n layer will
/// plug in without changing this API.
class MainController {
public:
    /// Construct with the default config (~/.trumpet-trainer/config.json).
    MainController();

    /// Construct with an explicit Config (used by tests).
    explicit MainController(Config config);

    // ---- Settings ---------------------------------------------------------

    /// Apply a batch of settings (from the settings dialog) and persist.
    /// Recognized keys: language, use_english_notation,
    /// allow_alternate_fingerings, input_mode, note_range_min,
    /// note_range_max, include_accidentals, note_display_mode, auto_start.
    void update_settings(const nlohmann::json& new_settings);

    /// Notes allowed in exercises, based on the configured range and the
    /// include_accidentals flag.
    std::vector<std::string> get_allowed_notes() const;

    // ---- Exercise lifecycle ----------------------------------------------

    /// Start a new exercise (replaces any current one).
    std::vector<std::string> start_exercise(int length = 10);

    /// Save the current result and generate a new sequence.
    std::vector<std::string> continue_exercise(int length = 10);

    /// Finish the current exercise, persist history, return the result.
    ExerciseResult finish_exercise();

    /// Reset the exercise model (clears current exercise, keeps history).
    void reset_exercise();

    // ---- Current exercise state ------------------------------------------

    std::optional<std::string> get_current_note() const;
    std::optional<std::string> get_current_note_display() const;
    std::optional<Fingering> get_current_fingering() const;
    std::optional<std::string> get_current_fingering_display() const;

    /// Check an answer. Returns (is_correct, correct_note).
    std::pair<bool, std::optional<std::string>> check_answer(const Fingering& valves);

    bool is_exercise_complete() const;
    double get_progress() const;
    double get_score_percentage() const;
    std::pair<int, int> get_score() const;  // (score, total_attempts)

    std::vector<std::string> get_exercise_sequence() const;
    int get_exercise_length() const;
    std::vector<std::optional<bool>> get_answers() const;
    int get_current_position() const;

    // ---- History / stats --------------------------------------------------

    std::vector<ExerciseResult> get_exercise_history() const;
    void clear_exercise_history();
    SessionStats get_session_stats() const;
    std::map<std::string, ReactionStats> get_reaction_stats_by_note() const;

    // ---- i18n -------------------------------------------------------------

    /// Translate a key using the Translator.
    std::string tr(const std::string& key, const std::string& default_value = "") const;

    /// Access the translation manager (for registering widgets).
    TranslationManager& translation_manager() { return translation_manager_; }
    const TranslationManager& translation_manager() const { return translation_manager_; }

    /// Access the translator (for direct lookups).
    Translator& translator() { return translator_; }
    const Translator& translator() const { return translator_; }

    // ---- Accessors for the view layer ------------------------------------

    const Config& config() const { return config_; }
    Config& config() { return config_; }
    const TrumpetModel& trumpet_model() const { return trumpet_model_; }
    const ExerciseModel& exercise_model() const { return *exercise_model_; }
    ExerciseModel& exercise_model() { return *exercise_model_; }

    // Cached settings (mirror the Python attributes).
    std::string language;
    bool use_english_notation = false;
    bool allow_alternate_fingerings = true;
    std::string input_mode = "keyboard";
    std::string note_range_min = "C4";
    std::string note_range_max = "C6";
    bool include_accidentals = false;
    std::string note_display_mode = "both";
    bool auto_start = true;

private:
    void load_settings_from_config();

    Config config_;
    TrumpetModel trumpet_model_;
    std::unique_ptr<ExerciseModel> exercise_model_;
    Translator translator_;
    TranslationManager translation_manager_;
};

} // namespace trumpet
