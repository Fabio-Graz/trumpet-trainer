#include "views/settings_dialog.hpp"

namespace trumpet {

namespace {

// Language codes and their display names.
const std::vector<std::pair<std::string, std::string>> kLanguages = {
    {"it", "Italiano"},
    {"en", "English"},
    {"ru", "Русский"},
};

} // namespace

SettingsDialog::SettingsDialog(MainController& controller)
    : controller_(controller)
{
    set_title(tr("settings.title", "Settings"));
    set_default_size(450, 550);
    set_modal(true);
    set_hide_on_close(true);

    build_ui();
    load_settings();
    register_translatable_widgets();
}

void SettingsDialog::build_ui()
{
    auto* main_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 8);
    main_box->set_margin(12);

    notebook_ = Gtk::make_managed<Gtk::Notebook>();
    notebook_->set_vexpand(true);

    notebook_->append_page(*build_general_tab(),
                           tr("settings.general_tab", "General"));
    notebook_->append_page(*build_exercise_tab(),
                           tr("settings.exercise_tab", "Exercise"));
    notebook_->append_page(*build_audio_tab(),
                           tr("settings.audio_tab", "Audio"));

    main_box->append(*notebook_);
    main_box->append(*build_button_row());

    set_child(*main_box);
}

Gtk::Box* SettingsDialog::build_general_tab()
{
    auto* box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 10);
    box->set_margin(12);

    // ---- Language ----
    lang_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.language_settings", "Language"));
    auto* lang_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    lang_box->set_margin(8);

    lang_model_ = Gtk::StringList::create({});
    for (const auto& [code, name] : kLanguages) {
        lang_model_->append(name);
    }
    lang_dropdown_ = Gtk::make_managed<Gtk::DropDown>(lang_model_);
    lang_box->append(*lang_dropdown_);

    lang_frame_->set_child(*lang_box);
    box->append(*lang_frame_);

    // ---- Notation ----
    notation_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.notation_settings", "Musical Notation"));
    auto* notation_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    notation_box->set_margin(8);

    italian_notation_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("app.italian_notation", "Italian (Do, Re, Mi)"));
    english_notation_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("app.english_notation", "English (C, D, E)"));
    english_notation_radio_->set_group(*italian_notation_radio_);

    notation_box->append(*italian_notation_radio_);
    notation_box->append(*english_notation_radio_);

    notation_frame_->set_child(*notation_box);
    box->append(*notation_frame_);

    // ---- Alternate fingerings ----
    alternate_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("trumpet.alternate_fingering", "Alternate Fingerings"));
    auto* alternate_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    alternate_box->set_margin(8);

    allow_alternate_check_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("trumpet.alternate_fingering", "Accept alternate fingerings"));
    alternate_box->append(*allow_alternate_check_);

    alternate_frame_->set_child(*alternate_box);
    box->append(*alternate_frame_);

    // ---- Input mode ----
    input_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.input_mode", "Input Mode"));
    auto* input_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    input_box->set_margin(8);

    input_keyboard_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.input_keyboard", "Keyboard"));
    input_mouse_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.input_mouse", "Mouse"));
    input_both_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.input_both", "Both"));
    input_mouse_radio_->set_group(*input_keyboard_radio_);
    input_both_radio_->set_group(*input_keyboard_radio_);

    input_box->append(*input_keyboard_radio_);
    input_box->append(*input_mouse_radio_);
    input_box->append(*input_both_radio_);

    input_frame_->set_child(*input_box);
    box->append(*input_frame_);

    return box;
}

Gtk::Box* SettingsDialog::build_exercise_tab()
{
    auto* box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 10);
    box->set_margin(12);

    // ---- Note range ----
    range_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.note_range", "Note Range"));
    auto* range_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    range_box->set_margin(8);

    // Min note row.
    auto* min_row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    note_range_min_label_ = Gtk::make_managed<Gtk::Label>(
        tr("settings.note_range_min", "Lowest note:"));
    min_row->append(*note_range_min_label_);
    note_range_min_model_ = Gtk::StringList::create({});
    note_range_min_dropdown_ = Gtk::make_managed<Gtk::DropDown>(note_range_min_model_);
    note_range_min_dropdown_->set_hexpand(true);
    min_row->append(*note_range_min_dropdown_);
    range_box->append(*min_row);

    // Max note row.
    auto* max_row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    note_range_max_label_ = Gtk::make_managed<Gtk::Label>(
        tr("settings.note_range_max", "Highest note:"));
    max_row->append(*note_range_max_label_);
    note_range_max_model_ = Gtk::StringList::create({});
    note_range_max_dropdown_ = Gtk::make_managed<Gtk::DropDown>(note_range_max_model_);
    note_range_max_dropdown_->set_hexpand(true);
    max_row->append(*note_range_max_dropdown_);
    range_box->append(*max_row);

    range_frame_->set_child(*range_box);
    box->append(*range_frame_);

    // ---- Accidentals ----
    accidentals_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.accidentals", "Accidentals"));
    auto* accidentals_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    accidentals_box->set_margin(8);

    include_accidentals_check_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.include_accidentals", "Include sharps/flats"));
    accidentals_box->append(*include_accidentals_check_);

    accidentals_frame_->set_child(*accidentals_box);
    box->append(*accidentals_frame_);

    // ---- Display mode ----
    display_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.note_display_mode", "Note Display Mode"));
    auto* display_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    display_box->set_margin(8);

    display_text_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.display_text", "Text only"));
    display_staff_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.display_staff", "Staff only"));
    display_both_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.display_both", "Both"));
    display_staff_radio_->set_group(*display_text_radio_);
    display_both_radio_->set_group(*display_text_radio_);

    display_box->append(*display_text_radio_);
    display_box->append(*display_staff_radio_);
    display_box->append(*display_both_radio_);

    display_frame_->set_child(*display_box);
    box->append(*display_frame_);

    // ---- Auto-start ----
    auto_start_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.auto_start", "New Sequence"));
    auto* auto_start_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    auto_start_box->set_margin(8);

    auto_start_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.auto_start_auto", "Start automatically after 2 seconds"));
    manual_start_radio_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.auto_start_manual", "Wait for S key"));
    manual_start_radio_->set_group(*auto_start_radio_);

    auto_start_box->append(*auto_start_radio_);
    auto_start_box->append(*manual_start_radio_);

    auto_start_frame_->set_child(*auto_start_box);
    box->append(*auto_start_frame_);

    // ---- Hints ----
    hints_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.hints", "Hints"));
    auto* hints_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    hints_box->set_margin(8);

    show_hints_check_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.show_hints", "Show hints"));
    hints_box->append(*show_hints_check_);

    hints_frame_->set_child(*hints_box);
    box->append(*hints_frame_);

    return box;
}

Gtk::Box* SettingsDialog::build_audio_tab()
{
    auto* box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 10);
    box->set_margin(12);

    sound_frame_ = Gtk::make_managed<Gtk::Frame>(
        tr("settings.audio_settings", "Audio"));
    auto* sound_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    sound_box->set_margin(8);

    sound_enabled_check_ = Gtk::make_managed<Gtk::CheckButton>(
        tr("settings.sound_enabled", "Enable sounds"));
    sound_box->append(*sound_enabled_check_);

    sound_frame_->set_child(*sound_box);
    box->append(*sound_frame_);

    return box;
}

Gtk::Box* SettingsDialog::build_button_row()
{
    auto* row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    row->set_halign(Gtk::Align::END);

    cancel_button_ = Gtk::make_managed<Gtk::Button>(
        tr("app.cancel", "Cancel"));
    cancel_button_->signal_clicked().connect([this]() {
        hide();
    });
    row->append(*cancel_button_);

    save_button_ = Gtk::make_managed<Gtk::Button>(
        tr("app.save", "Save"));
    save_button_->add_css_class("suggested-action");
    save_button_->signal_clicked().connect([this]() {
        save_settings();
    });
    row->append(*save_button_);

    return row;
}

void SettingsDialog::populate_note_range_combos()
{
    const auto& tm = controller_.trumpet_model();
    const bool use_english = controller_.use_english_notation;
    const auto all_notes = tm.get_all_notes();

    note_range_min_values_.clear();
    note_range_max_values_.clear();

    // Clear existing models.
    while (note_range_min_model_->get_n_items() > 0) {
        note_range_min_model_->remove(0);
    }
    while (note_range_max_model_->get_n_items() > 0) {
        note_range_max_model_->remove(0);
    }

    for (const auto& note : all_notes) {
        const std::string display = tm.note_to_display(note, use_english);
        note_range_min_model_->append(display);
        note_range_max_model_->append(display);
        note_range_min_values_.push_back(note);
        note_range_max_values_.push_back(note);
    }
}

void SettingsDialog::load_settings()
{
    // ---- Language ----
    const std::string current_lang = controller_.language;
    for (std::size_t i = 0; i < kLanguages.size(); ++i) {
        if (kLanguages[i].first == current_lang) {
            lang_dropdown_->set_selected(i);
            break;
        }
    }

    // ---- Notation ----
    if (controller_.use_english_notation) {
        english_notation_radio_->set_active(true);
    } else {
        italian_notation_radio_->set_active(true);
    }

    // ---- Alternate fingerings ----
    allow_alternate_check_->set_active(controller_.allow_alternate_fingerings);

    // ---- Input mode ----
    if (controller_.input_mode == "mouse") {
        input_mouse_radio_->set_active(true);
    } else if (controller_.input_mode == "both") {
        input_both_radio_->set_active(true);
    } else {
        input_keyboard_radio_->set_active(true);
    }

    // ---- Note range ----
    populate_note_range_combos();
    for (std::size_t i = 0; i < note_range_min_values_.size(); ++i) {
        if (note_range_min_values_[i] == controller_.note_range_min) {
            note_range_min_dropdown_->set_selected(i);
            break;
        }
    }
    for (std::size_t i = 0; i < note_range_max_values_.size(); ++i) {
        if (note_range_max_values_[i] == controller_.note_range_max) {
            note_range_max_dropdown_->set_selected(i);
            break;
        }
    }

    // ---- Accidentals ----
    include_accidentals_check_->set_active(controller_.include_accidentals);

    // ---- Display mode ----
    if (controller_.note_display_mode == "text") {
        display_text_radio_->set_active(true);
    } else if (controller_.note_display_mode == "staff") {
        display_staff_radio_->set_active(true);
    } else {
        display_both_radio_->set_active(true);
    }

    // ---- Auto-start ----
    if (controller_.auto_start) {
        auto_start_radio_->set_active(true);
    } else {
        manual_start_radio_->set_active(true);
    }

    // ---- Hints ----
    show_hints_check_->set_active(
        controller_.config().get_bool("show_hints", true));

    // ---- Audio ----
    sound_enabled_check_->set_active(
        controller_.config().get_bool("sound_enabled", true));
}

void SettingsDialog::save_settings()
{
    // ---- Language ----
    const guint lang_idx = lang_dropdown_->get_selected();
    std::string language = controller_.language;
    if (lang_idx < kLanguages.size()) {
        language = kLanguages[lang_idx].first;
    }

    // ---- Input mode ----
    std::string input_mode = "keyboard";
    if (input_mouse_radio_->get_active()) {
        input_mode = "mouse";
    } else if (input_both_radio_->get_active()) {
        input_mode = "both";
    }

    // ---- Display mode ----
    std::string display_mode = "both";
    if (display_text_radio_->get_active()) {
        display_mode = "text";
    } else if (display_staff_radio_->get_active()) {
        display_mode = "staff";
    }

    // ---- Note range ----
    std::string note_range_min = controller_.note_range_min;
    std::string note_range_max = controller_.note_range_max;
    const guint min_idx = note_range_min_dropdown_->get_selected();
    const guint max_idx = note_range_max_dropdown_->get_selected();
    if (min_idx < note_range_min_values_.size()) {
        note_range_min = note_range_min_values_[min_idx];
    }
    if (max_idx < note_range_max_values_.size()) {
        note_range_max = note_range_max_values_[max_idx];
    }

    nlohmann::json new_settings = {
        {"language", language},
        {"use_english_notation", english_notation_radio_->get_active()},
        {"show_hints", show_hints_check_->get_active()},
        {"sound_enabled", sound_enabled_check_->get_active()},
        {"allow_alternate_fingerings", allow_alternate_check_->get_active()},
        {"input_mode", input_mode},
        {"note_range_min", note_range_min},
        {"note_range_max", note_range_max},
        {"include_accidentals", include_accidentals_check_->get_active()},
        {"note_display_mode", display_mode},
        {"auto_start", auto_start_radio_->get_active()},
    };

    signal_save.emit(new_settings);
    hide();
}

void SettingsDialog::register_translatable_widgets()
{
    auto& tm = controller_.translation_manager();

    auto reg_frame = [&tm](Gtk::Frame* frame, const std::string& key) {
        tm.register_widget(
            reinterpret_cast<std::uintptr_t>(frame),
            key,
            [frame](const std::string& s) { frame->set_label(s); });
    };
    auto reg_check = [&tm](Gtk::CheckButton* check, const std::string& key) {
        tm.register_widget(
            reinterpret_cast<std::uintptr_t>(check),
            key,
            [check](const std::string& s) { check->set_label(s); });
    };
    auto reg_label = [&tm](Gtk::Label* label, const std::string& key) {
        tm.register_widget(
            reinterpret_cast<std::uintptr_t>(label),
            key,
            [label](const std::string& s) { label->set_text(s); });
    };
    auto reg_button = [&tm](Gtk::Button* button, const std::string& key) {
        tm.register_widget(
            reinterpret_cast<std::uintptr_t>(button),
            key,
            [button](const std::string& s) { button->set_label(s); });
    };

    // General tab.
    reg_frame(lang_frame_, "settings.language_settings");
    reg_frame(notation_frame_, "settings.notation_settings");
    reg_check(italian_notation_radio_, "app.italian_notation");
    reg_check(english_notation_radio_, "app.english_notation");
    reg_frame(alternate_frame_, "trumpet.alternate_fingering");
    reg_check(allow_alternate_check_, "trumpet.alternate_fingering");
    reg_frame(input_frame_, "settings.input_mode");
    reg_check(input_keyboard_radio_, "settings.input_keyboard");
    reg_check(input_mouse_radio_, "settings.input_mouse");
    reg_check(input_both_radio_, "settings.input_both");

    // Exercise tab.
    reg_frame(range_frame_, "settings.note_range");
    reg_label(note_range_min_label_, "settings.note_range_min");
    reg_label(note_range_max_label_, "settings.note_range_max");
    reg_frame(accidentals_frame_, "settings.accidentals");
    reg_check(include_accidentals_check_, "settings.include_accidentals");
    reg_frame(display_frame_, "settings.note_display_mode");
    reg_check(display_text_radio_, "settings.display_text");
    reg_check(display_staff_radio_, "settings.display_staff");
    reg_check(display_both_radio_, "settings.display_both");
    reg_frame(auto_start_frame_, "settings.auto_start");
    reg_check(auto_start_radio_, "settings.auto_start_auto");
    reg_check(manual_start_radio_, "settings.auto_start_manual");
    reg_frame(hints_frame_, "settings.hints");
    reg_check(show_hints_check_, "settings.show_hints");

    // Audio tab.
    reg_frame(sound_frame_, "settings.audio_settings");
    reg_check(sound_enabled_check_, "settings.sound_enabled");

    // Buttons.
    reg_button(save_button_, "app.save");
    reg_button(cancel_button_, "app.cancel");

    // Tab titles (Gtk::Notebook doesn't support dynamic retranslation
    // directly, so we update them via the language-changed signal).
    auto update_tabs = [this]() {
        notebook_->set_tab_label_text(*notebook_->get_nth_page(0),
                                      tr("settings.general_tab", "General"));
        notebook_->set_tab_label_text(*notebook_->get_nth_page(1),
                                      tr("settings.exercise_tab", "Exercise"));
        notebook_->set_tab_label_text(*notebook_->get_nth_page(2),
                                      tr("settings.audio_tab", "Audio"));
    };
    update_tabs();
    tm.signal_language_changed().connect(update_tabs);
}

std::string SettingsDialog::tr(const std::string& key, const std::string& default_value) const
{
    return controller_.tr(key, default_value);
}

} // namespace trumpet
