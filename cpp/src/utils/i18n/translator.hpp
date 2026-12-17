#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace trumpet {

/// Port of `src/utils/i18n/translator.py`.
///
/// Loads JSON locale files from a `locales/` directory and provides
/// dot-separated key lookup (e.g. "ui.note" → translations["ui"]["note"]).
/// Falls back to the default value (or the key itself) when a key is
/// missing.
class Translator {
public:
    /// Construct with the default locales directory.
    /// The default is `<exe_dir>/locales`, falling back to
    /// `cpp/resources/locales` (for running from the build tree).
    Translator();

    /// Construct with an explicit locales directory (used by tests).
    explicit Translator(std::filesystem::path locales_dir);

    /// Load all `*.json` files from the locales directory.
    /// Returns the number of locales loaded.
    int load_all();

    /// Set the active language. Returns true if the language is available.
    bool set_language(const std::string& language);

    /// Current language code (e.g. "it", "en", "ru").
    const std::string& current_language() const { return current_language_; }

    /// Available language codes (sorted).
    std::vector<std::string> available_languages() const;

    /// Translate a key. If the key is missing, returns `default_value` if
    /// non-empty, otherwise the key itself.
    std::string tr(const std::string& key,
                   const std::string& default_value = "") const;

    /// True if the key exists in the current language.
    bool has_key(const std::string& key) const;

private:
    /// Look up a dot-separated key in a JSON object. Returns nullopt if
    /// any segment is missing.
    static std::optional<std::string> lookup(const nlohmann::json& root,
                                             const std::string& key);

    std::filesystem::path locales_dir_;
    std::string current_language_ = "it";
    std::map<std::string, nlohmann::json> translations_;
};

} // namespace trumpet
