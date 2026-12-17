#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>

#include <sigc++/sigc++.h>

#include "utils/i18n/translator.hpp"

namespace trumpet {

/// Port of `src/utils/i18n/translation_manager.py`.
///
/// Registers widgets with a translation key and a callback that applies the
/// translated string. When the language changes, all registered widgets are
/// updated by re-invoking their callbacks with the new translation.
///
/// Unlike the Python version (which is a QObject and calls setProperty()),
/// this class is UI-agnostic: each registration stores a
/// `std::function<void(const std::string&)>` that the view layer provides.
/// This keeps the class in `trumpet_core` (no gtkmm dependency) and makes it
/// unit-testable without a display.
class TranslationManager {
public:
    /// Construct with a reference to the translator.
    explicit TranslationManager(Translator& translator);

    /// Register a widget with a translation key.
    /// `widget_id` is an opaque identifier (e.g. a pointer cast to uintptr_t)
    /// used to deduplicate / unregister.
    /// `callback` is invoked with the translated string whenever the
    /// language changes (and immediately on registration).
    void register_widget(std::uintptr_t widget_id,
                         const std::string& translation_key,
                         std::function<void(const std::string&)> callback);

    /// Unregister a widget.
    void unregister_widget(std::uintptr_t widget_id);

    /// Re-apply translations to all registered widgets.
    void update_all_widgets();

    /// Switch the language and update all registered widgets.
    /// Returns true if the language is available.
    bool change_language(const std::string& language_code);

    /// Clear all registrations.
    void clear();

    /// Number of registered widgets (useful for tests).
    std::size_t get_registered_count() const;

    /// Signal emitted after the language changes (and all widgets are updated).
    sigc::signal<void()>& signal_language_changed() { return signal_language_changed_; }

private:
    struct Registration {
        std::string key;
        std::function<void(const std::string&)> callback;
    };

    Translator& translator_;
    std::map<std::uintptr_t, Registration> registrations_;
    sigc::signal<void()> signal_language_changed_;
};

} // namespace trumpet
