#pragma once

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <gtkmm.h>

#include "controllers/main_controller.hpp"
#include "views/staff_widget.hpp"

namespace trumpet {

/// Port of `src/views/main_window.py`.
///
/// The main application window. Wires the MainController to the UI:
/// exercise controls, note display (text + staff), progress bar, sequence
/// label, valve buttons, keyboard input with debounce, and feedback.
class MainWindow : public Gtk::ApplicationWindow {
public:
    MainWindow();

private:
    // ---- UI construction --------------------------------------------------
    void build_ui();
    Gtk::Box* build_control_group();
    Gtk::Box* build_exercise_group();
    Gtk::Box* build_score_group();
    Gtk::Box* build_valve_group();

    // ---- Event handlers ---------------------------------------------------
    void on_start_exercise();
    void on_stop_exercise();
    void on_show_history();
    void on_show_settings();
    void on_show_about();

    // ---- Menu bar ---------------------------------------------------------
    void build_menu_bar();

    // ---- i18n -------------------------------------------------------------
    void register_translatable_widgets();
    void on_language_changed();

    void on_valve_button_toggled(int valve, bool active);
    void on_open_button_toggled(bool active);

    bool on_key_pressed(guint keyval, guint keycode,
                        Gdk::ModifierType state);
    void on_key_released(guint keyval, guint keycode,
                         Gdk::ModifierType state);

    // ---- Input helpers ----------------------------------------------------
    void schedule_submit();
    void submit_keyboard_answer();
    void submit_valves(const Fingering& valves);
    void update_valve_state_display();
    void clear_valve_buttons();

    // ---- Display ----------------------------------------------------------
    void update_display();
    void reveal_sequence_with_names();
    void generate_new_sequence();
    void reset_ui_after_stop();

    // ---- Helpers ----------------------------------------------------------
    std::string tr(const std::string& key, const std::string& default_value = "") const;
    std::string get_translated_title() const;

    // ---- State ------------------------------------------------------------
    MainController controller_;

    // Keyboard state.
    std::set<guint> pressed_keys_;
    std::set<int> pressed_valves_;
    bool open_pressed_ = false;
    std::optional<Fingering> pending_valves_;
    bool waiting_for_start_ = false;

    // Debounce timer (single-shot, 80 ms).
    sigc::connection submit_timer_;

    // Auto-start timer (single-shot, 2000 ms).
    sigc::connection auto_start_timer_;

    // ---- Widgets ----------------------------------------------------------
    Gtk::Box* main_box_ = nullptr;
    Gtk::PopoverMenu* menu_popover_ = nullptr;

    // Control group.
    Gtk::Button* start_button_ = nullptr;
    Gtk::Button* stop_button_ = nullptr;
    Gtk::Button* history_button_ = nullptr;
    Gtk::SpinButton* length_spin_ = nullptr;

    // Exercise group.
    Gtk::Frame* exercise_frame_ = nullptr;
    Gtk::Label* note_label_ = nullptr;
    StaffWidget* staff_widget_ = nullptr;
    Gtk::ProgressBar* progress_bar_ = nullptr;
    Gtk::Label* sequence_label_ = nullptr;

    // Score group.
    Gtk::Frame* score_frame_ = nullptr;
    Gtk::Label* score_label_ = nullptr;

    // Valve group.
    Gtk::Frame* valve_frame_ = nullptr;
    std::map<int, Gtk::ToggleButton*> valve_buttons_;
    Gtk::ToggleButton* open_button_ = nullptr;
    Gtk::Label* valve_state_label_ = nullptr;
    Gtk::Label* keyboard_hint_label_ = nullptr;

    // Feedback.
    Gtk::Label* feedback_label_ = nullptr;

    // Key controller (for keyboard input).
    Glib::RefPtr<Gtk::EventControllerKey> key_controller_;
};

} // namespace trumpet
