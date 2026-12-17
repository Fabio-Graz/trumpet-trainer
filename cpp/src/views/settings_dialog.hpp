#pragma once

#include <map>
#include <string>
#include <vector>

#include <gtkmm.h>

#include "controllers/main_controller.hpp"

namespace trumpet {

/// Port of `src/views/settings_dialog.py`.
///
/// A modal dialog with three tabs (General, Exercise, Audio) that lets the
/// user configure the application. On Save, it emits `signal_save` with the
/// new settings as a JSON object; the parent (MainWindow) applies them via
/// `MainController::update_settings()`.
class SettingsDialog : public Gtk::Window {
public:
    /// Construct the dialog. `controller` is used to read the current
    /// settings and to populate the note-range combos.
    explicit SettingsDialog(MainController& controller);

    /// Signal emitted when the user clicks Save. The argument is the new
    /// settings as a JSON object (same keys as Config).
    sigc::signal<void(const nlohmann::json&)> signal_save;

private:
    // ---- UI construction --------------------------------------------------
    void build_ui();
    Gtk::Box* build_general_tab();
    Gtk::Box* build_exercise_tab();
    Gtk::Box* build_audio_tab();
    Gtk::Box* build_button_row();

    // ---- Load / save ------------------------------------------------------
    void load_settings();
    void save_settings();
    void populate_note_range_combos();

    // ---- i18n -------------------------------------------------------------
    void register_translatable_widgets();

    // ---- Helpers ----------------------------------------------------------
    std::string tr(const std::string& key, const std::string& default_value = "") const;

    MainController& controller_;

    // ---- Widgets ----------------------------------------------------------
    Gtk::Notebook* notebook_ = nullptr;

    // General tab.
    Gtk::Frame* lang_frame_ = nullptr;
    Gtk::DropDown* lang_dropdown_ = nullptr;
    Glib::RefPtr<Gtk::StringList> lang_model_;
    Gtk::Frame* notation_frame_ = nullptr;
    Gtk::CheckButton* italian_notation_radio_ = nullptr;
    Gtk::CheckButton* english_notation_radio_ = nullptr;
    Gtk::Frame* alternate_frame_ = nullptr;
    Gtk::CheckButton* allow_alternate_check_ = nullptr;
    Gtk::Frame* input_frame_ = nullptr;
    Gtk::CheckButton* input_keyboard_radio_ = nullptr;
    Gtk::CheckButton* input_mouse_radio_ = nullptr;
    Gtk::CheckButton* input_both_radio_ = nullptr;

    // Exercise tab.
    Gtk::Frame* range_frame_ = nullptr;
    Gtk::DropDown* note_range_min_dropdown_ = nullptr;
    Gtk::DropDown* note_range_max_dropdown_ = nullptr;
    Glib::RefPtr<Gtk::StringList> note_range_min_model_;
    Glib::RefPtr<Gtk::StringList> note_range_max_model_;
    std::vector<std::string> note_range_min_values_;  // internal note names
    std::vector<std::string> note_range_max_values_;
    Gtk::Label* note_range_min_label_ = nullptr;
    Gtk::Label* note_range_max_label_ = nullptr;
    Gtk::Frame* accidentals_frame_ = nullptr;
    Gtk::CheckButton* include_accidentals_check_ = nullptr;
    Gtk::Frame* display_frame_ = nullptr;
    Gtk::CheckButton* display_text_radio_ = nullptr;
    Gtk::CheckButton* display_staff_radio_ = nullptr;
    Gtk::CheckButton* display_both_radio_ = nullptr;
    Gtk::Frame* auto_start_frame_ = nullptr;
    Gtk::CheckButton* auto_start_radio_ = nullptr;
    Gtk::CheckButton* manual_start_radio_ = nullptr;
    Gtk::Frame* hints_frame_ = nullptr;
    Gtk::CheckButton* show_hints_check_ = nullptr;

    // Audio tab.
    Gtk::Frame* sound_frame_ = nullptr;
    Gtk::CheckButton* sound_enabled_check_ = nullptr;

    // Buttons.
    Gtk::Button* save_button_ = nullptr;
    Gtk::Button* cancel_button_ = nullptr;
};

} // namespace trumpet
