#include "utils/config.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace trumpet {

namespace {

/// Format a time_point as ISO-8601 (matching Python's datetime.isoformat()).
std::string to_iso8601(std::chrono::system_clock::time_point tp)
{
    const std::time_t t = std::chrono::system_clock::to_time_t(tp);
    std::tm tm{};
    localtime_r(&t, &tm);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

/// Parse an ISO-8601 timestamp. Returns epoch on failure.
std::chrono::system_clock::time_point from_iso8601(const std::string& s)
{
    std::tm tm{};
    std::istringstream iss(s);
    iss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
    if (iss.fail()) {
        return std::chrono::system_clock::time_point{};
    }
    const std::time_t t = std::mktime(&tm);
    return std::chrono::system_clock::from_time_t(t);
}

/// Default config directory: $HOME/.trumpet-trainer
std::filesystem::path default_config_dir()
{
    const char* home = std::getenv("HOME");
    if (home && *home) {
        return std::filesystem::path(home) / ".trumpet-trainer";
    }
    return std::filesystem::path(".trumpet-trainer");
}

} // namespace

nlohmann::json Config::default_config()
{
    return nlohmann::json{
        {"exercise_length", 10},
        {"show_hints", true},
        {"sound_enabled", true},
        {"theme", "light"},
        {"recent_exercises", nlohmann::json::array()},
        {"language", "it"},
        {"use_english_notation", false},
        {"allow_alternate_fingerings", true},
        {"input_mode", "keyboard"},
        {"note_range_min", "C4"},
        {"note_range_max", "C6"},
        {"include_accidentals", false},
        {"note_display_mode", "both"},
        {"auto_start", true},
    };
}

Config::Config()
    : config_file_(default_config_dir() / "config.json")
{
    load_config();
}

Config::Config(std::filesystem::path config_file)
    : config_file_(std::move(config_file))
{
    load_config();
}

void Config::load_config()
{
    if (!std::filesystem::exists(config_file_)) {
        std::filesystem::create_directories(config_file_.parent_path());
        config_ = default_config();
        save_config();
        return;
    }

    try {
        std::ifstream f(config_file_);
        nlohmann::json loaded;
        f >> loaded;

        // Fill in any missing keys from defaults (migration).
        const auto defaults = default_config();
        for (auto it = defaults.begin(); it != defaults.end(); ++it) {
            if (!loaded.contains(it.key())) {
                loaded[it.key()] = it.value();
            }
        }
        config_ = std::move(loaded);
    } catch (...) {
        config_ = default_config();
    }
}

void Config::save_config() const
{
    try {
        std::filesystem::create_directories(config_file_.parent_path());
        std::ofstream f(config_file_);
        f << std::setw(2) << config_ << std::endl;
    } catch (...) {
        // Silently ignore write errors (matches Python behavior).
    }
}

int Config::get_int(const std::string& key, int default_value) const
{
    if (!config_.contains(key) || !config_[key].is_number_integer()) {
        return default_value;
    }
    return config_[key].get<int>();
}

bool Config::get_bool(const std::string& key, bool default_value) const
{
    if (!config_.contains(key) || !config_[key].is_boolean()) {
        return default_value;
    }
    return config_[key].get<bool>();
}

double Config::get_double(const std::string& key, double default_value) const
{
    if (!config_.contains(key) || !config_[key].is_number()) {
        return default_value;
    }
    return config_[key].get<double>();
}

std::string Config::get_string(const std::string& key, const std::string& default_value) const
{
    if (!config_.contains(key) || !config_[key].is_string()) {
        return default_value;
    }
    return config_[key].get<std::string>();
}

nlohmann::json Config::get(const std::string& key, const nlohmann::json& default_value) const
{
    if (!config_.contains(key)) {
        return default_value;
    }
    return config_[key];
}

void Config::set(const std::string& key, const nlohmann::json& value)
{
    config_[key] = value;
    save_config();
}

void Config::update_settings(const nlohmann::json& new_settings)
{
    for (auto it = new_settings.begin(); it != new_settings.end(); ++it) {
        config_[it.key()] = it.value();
    }
    save_config();
}

void Config::update_recent_exercise(const std::string& scale, double score)
{
    nlohmann::json recent = config_.value("recent_exercises", nlohmann::json::array());
    if (!recent.is_array()) {
        recent = nlohmann::json::array();
    }

    nlohmann::json entry{
        {"scale", scale},
        {"score", score},
        {"timestamp", to_iso8601(std::chrono::system_clock::now())},
    };
    recent.insert(recent.begin(), entry);

    // Keep only the last 10.
    if (recent.size() > 10) {
        recent.erase(recent.begin() + 10, recent.end());
    }
    config_["recent_exercises"] = recent;
    save_config();
}

void Config::save_exercise_history(const std::vector<ExerciseResult>& history)
{
    nlohmann::json history_data = nlohmann::json::array();
    for (const auto& result : history) {
        nlohmann::json answers = nlohmann::json::array();
        for (const auto& a : result.answers) {
            if (a.has_value()) {
                answers.push_back(*a);
            } else {
                answers.push_back(nullptr);
            }
        }
        nlohmann::json reaction_times = nlohmann::json::array();
        for (const auto& rt : result.reaction_times) {
            if (rt.has_value()) {
                reaction_times.push_back(*rt);
            } else {
                reaction_times.push_back(nullptr);
            }
        }
        history_data.push_back(nlohmann::json{
            {"score", result.score},
            {"total", result.total},
            {"percentage", result.percentage},
            {"duration", result.duration},
            {"timestamp", to_iso8601(result.timestamp)},
            {"scale", result.scale},
            {"sequence", result.sequence},
            {"answers", answers},
            {"reaction_times", reaction_times},
        });
    }
    config_["exercise_history"] = history_data;
    save_config();
}

std::vector<ExerciseResult> Config::load_exercise_history() const
{
    std::vector<ExerciseResult> history;
    if (!config_.contains("exercise_history") || !config_["exercise_history"].is_array()) {
        return history;
    }

    for (const auto& data : config_["exercise_history"]) {
        ExerciseResult result;
        result.score = data.value("score", 0);
        result.total = data.value("total", 0);
        result.percentage = data.value("percentage", 0.0);
        result.duration = data.value("duration", 0.0);
        result.timestamp = from_iso8601(data.value("timestamp", std::string{}));
        result.scale = data.value("scale", std::string{"trumpet"});

        if (data.contains("sequence") && data["sequence"].is_array()) {
            for (const auto& n : data["sequence"]) {
                result.sequence.push_back(n.get<std::string>());
            }
        }
        if (data.contains("answers") && data["answers"].is_array()) {
            for (const auto& a : data["answers"]) {
                if (a.is_null()) {
                    result.answers.push_back(std::nullopt);
                } else {
                    result.answers.push_back(a.get<bool>());
                }
            }
        }
        if (data.contains("reaction_times") && data["reaction_times"].is_array()) {
            for (const auto& rt : data["reaction_times"]) {
                if (rt.is_null()) {
                    result.reaction_times.push_back(std::nullopt);
                } else {
                    result.reaction_times.push_back(rt.get<double>());
                }
            }
        }
        history.push_back(std::move(result));
    }
    return history;
}

} // namespace trumpet
