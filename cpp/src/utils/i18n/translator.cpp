#include "utils/i18n/translator.hpp"

#include <fstream>
#include <iostream>

namespace trumpet {

namespace {

/// Default locales directory: try <exe_dir>/locales first, then
/// cpp/resources/locales (for running from the build tree).
std::filesystem::path default_locales_dir()
{
    // 1. Next to the executable.
    std::error_code ec;
    const auto exe_path = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (!ec) {
        const auto candidate = exe_path.parent_path() / "locales";
        if (std::filesystem::exists(candidate)) {
            return candidate;
        }
    }

    // 2. Relative to the current working directory (build tree).
    const auto cwd_candidate = std::filesystem::current_path() / "cpp" / "resources" / "locales";
    if (std::filesystem::exists(cwd_candidate)) {
        return cwd_candidate;
    }

    // 3. Fallback: the Python source tree (for development).
    const auto src_candidate = std::filesystem::current_path() / "src" / "utils" / "i18n" / "locales";
    if (std::filesystem::exists(src_candidate)) {
        return src_candidate;
    }

    return std::filesystem::current_path() / "locales";
}

} // namespace

Translator::Translator()
    : locales_dir_(default_locales_dir())
{
    load_all();
}

Translator::Translator(std::filesystem::path locales_dir)
    : locales_dir_(std::move(locales_dir))
{
    load_all();
}

int Translator::load_all()
{
    translations_.clear();

    if (!std::filesystem::exists(locales_dir_)) {
        return 0;
    }

    int count = 0;
    for (const auto& entry : std::filesystem::directory_iterator(locales_dir_)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        if (entry.path().extension() != ".json") {
            continue;
        }
        const std::string lang = entry.path().stem().string();
        try {
            std::ifstream f(entry.path());
            nlohmann::json data;
            f >> data;
            translations_[lang] = std::move(data);
            ++count;
        } catch (const std::exception& e) {
            std::cerr << "Translator: failed to load " << entry.path()
                      << ": " << e.what() << "\n";
        }
    }
    return count;
}

bool Translator::set_language(const std::string& language)
{
    if (translations_.count(language) == 0) {
        return false;
    }
    current_language_ = language;
    return true;
}

std::vector<std::string> Translator::available_languages() const
{
    std::vector<std::string> result;
    result.reserve(translations_.size());
    for (const auto& [lang, _] : translations_) {
        result.push_back(lang);
    }
    return result;
}

std::optional<std::string> Translator::lookup(const nlohmann::json& root,
                                              const std::string& key)
{
    // Split the key on '.' and walk the JSON tree.
    const nlohmann::json* current = &root;
    std::size_t start = 0;
    while (start <= key.size()) {
        const std::size_t dot = key.find('.', start);
        const std::string segment = (dot == std::string::npos)
            ? key.substr(start)
            : key.substr(start, dot - start);

        if (!current->is_object() || !current->contains(segment)) {
            return std::nullopt;
        }
        current = &(*current)[segment];

        if (dot == std::string::npos) {
            break;
        }
        start = dot + 1;
    }

    if (current->is_string()) {
        return current->get<std::string>();
    }
    return std::nullopt;
}

std::string Translator::tr(const std::string& key,
                           const std::string& default_value) const
{
    auto it = translations_.find(current_language_);
    if (it != translations_.end()) {
        if (auto value = lookup(it->second, key)) {
            return *value;
        }
    }
    return default_value.empty() ? key : default_value;
}

bool Translator::has_key(const std::string& key) const
{
    auto it = translations_.find(current_language_);
    if (it == translations_.end()) {
        return false;
    }
    return lookup(it->second, key).has_value();
}

} // namespace trumpet
