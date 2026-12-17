#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "models/exercise_model.hpp"

namespace trumpet {

/// Port of `src/utils/config.py`.
///
/// Persists application configuration to `~/.trumpet-trainer/config.json`.
/// The JSON schema is kept identical to the Python version so users can
/// migrate their existing config file.
class Config {
public:
    /// Construct with the default path (~/.trumpet-trainer/config.json).
    Config();

    /// Construct with an explicit config file path (used by tests).
    explicit Config(std::filesystem::path config_file);

    /// Typed getters. Return the default if the key is missing or has the
    /// wrong type.
    int get_int(const std::string& key, int default_value) const;
    bool get_bool(const std::string& key, bool default_value) const;
    double get_double(const std::string& key, double default_value) const;
    std::string get_string(const std::string& key, const std::string& default_value) const;

    /// Generic getter — returns the raw JSON value, or the default if missing.
    nlohmann::json get(const std::string& key, const nlohmann::json& default_value) const;

    /// Set a value and persist to disk.
    void set(const std::string& key, const nlohmann::json& value);

    /// Update multiple settings at once and persist.
    void update_settings(const nlohmann::json& new_settings);

    /// Append a recent exercise entry (kept for compatibility with Python).
    void update_recent_exercise(const std::string& scale, double score);

    /// Serialize the exercise history to JSON and persist.
    void save_exercise_history(const std::vector<ExerciseResult>& history);

    /// Load the exercise history from JSON.
    std::vector<ExerciseResult> load_exercise_history() const;

    /// Path to the config file (useful for tests and diagnostics).
    const std::filesystem::path& config_file() const { return config_file_; }

    /// The default configuration (same keys/values as Python).
    static nlohmann::json default_config();

private:
    void load_config();
    void save_config() const;

    std::filesystem::path config_file_;
    nlohmann::json config_;
};

} // namespace trumpet
