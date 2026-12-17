#include "utils/i18n/translation_manager.hpp"

namespace trumpet {

TranslationManager::TranslationManager(Translator& translator)
    : translator_(translator)
{
}

void TranslationManager::register_widget(
    std::uintptr_t widget_id,
    const std::string& translation_key,
    std::function<void(const std::string&)> callback)
{
    registrations_[widget_id] = Registration{translation_key, std::move(callback)};
    // Apply the translation immediately so the widget starts in the right
    // language.
    if (registrations_[widget_id].callback) {
        registrations_[widget_id].callback(translator_.tr(translation_key));
    }
}

void TranslationManager::unregister_widget(std::uintptr_t widget_id)
{
    registrations_.erase(widget_id);
}

void TranslationManager::update_all_widgets()
{
    for (auto& [id, reg] : registrations_) {
        if (reg.callback) {
            reg.callback(translator_.tr(reg.key));
        }
    }
}

bool TranslationManager::change_language(const std::string& language_code)
{
    if (!translator_.set_language(language_code)) {
        return false;
    }
    update_all_widgets();
    signal_language_changed_.emit();
    return true;
}

void TranslationManager::clear()
{
    registrations_.clear();
}

std::size_t TranslationManager::get_registered_count() const
{
    return registrations_.size();
}

} // namespace trumpet
