#include "views/main_window.hpp"

#include <algorithm>
#include <iostream>

#include "views/history_window.hpp"
#include "views/settings_dialog.hpp"

namespace trumpet {

namespace {

// Key constants (matching the Python KEY_TO_VALVE / KEY_OPEN / KEY_START_NEXT).
constexpr guint kKeyJ = GDK_KEY_j;
constexpr guint kKeyK = GDK_KEY_k;
constexpr guint kKeyL = GDK_KEY_l;
constexpr guint kKeySpace = GDK_KEY_space;
constexpr guint kKeyS = GDK_KEY_s;

// Debounce for answer submission (ms).
constexpr int kSubmitDebounceMs = 80;

// Auto-start delay after exercise completion (ms).
constexpr int kAutoStartDelayMs = 2000;

// Exercise length bounds.
constexpr int kMinExerciseLength = 5;
constexpr int kMaxExerciseLength = 50;
constexpr int kDefaultExerciseLength = 10;

} // namespace

MainWindow::MainWindow()
    : controller_()
{
    set_title(get_translated_title());
    set_default_size(950, 650);

    // Add CSS so the valve toggle buttons have a clear "pressed" state.
    // We use an explicit CSS class ("valve-pressed") toggled in code rather
    // than relying on the :checked pseudo-class, because the default GTK4
    // theme draws the button background on a child node that overrides
    // our background-color.
    auto css = Gtk::CssProvider::create();
    css->load_from_data(
        "button.valve-pressed {"
        "  background-color: #339AF0;"
        "  background-image: none;"
        "  color: #FFFFFF;"
        "  border-color: #1C7ED6;"
        "}"
        "button.valve-pressed:hover {"
        "  background-color: #228BE6;"
        "}"
    );
    Gtk::StyleContext::add_provider_for_display(
        Gdk::Display::get_default(), css,
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    build_ui();
    build_menu_bar();

    // Register translatable widgets with the TranslationManager so they
    // update dynamically when the language changes.
    register_translatable_widgets();

    // Keyboard input via EventControllerKey.
    key_controller_ = Gtk::EventControllerKey::create();
    key_controller_->set_propagation_phase(Gtk::PropagationPhase::CAPTURE);
    key_controller_->signal_key_pressed().connect(
        sigc::mem_fun(*this, &MainWindow::on_key_pressed), false);
    key_controller_->signal_key_released().connect(
        sigc::mem_fun(*this, &MainWindow::on_key_released), false);
    add_controller(key_controller_);

    update_display();
}

void MainWindow::build_ui()
{
    main_box_ = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 10);
    main_box_->set_margin(20);

    main_box_->append(*build_control_group());
    main_box_->append(*build_exercise_group());
    main_box_->append(*build_score_group());
    main_box_->append(*build_valve_group());

    // Feedback label.
    feedback_label_ = Gtk::make_managed<Gtk::Label>();
    feedback_label_->set_markup(
        "<span foreground=\"#495057\">" +
        tr("ui.select_scale_hint", "Start a new exercise to begin!") +
        "</span>");
    main_box_->append(*feedback_label_);

    set_child(*main_box_);
}

Gtk::Box* MainWindow::build_control_group()
{
    auto* group = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    auto* frame = Gtk::make_managed<Gtk::Frame>(tr("ui.exercise_control", "Exercise Control"));
    frame->set_child(*group);

    auto* row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    row->set_margin(8);

    start_button_ = Gtk::make_managed<Gtk::Button>(tr("ui.new_exercise", "New Exercise"));
    start_button_->signal_clicked().connect(
        sigc::mem_fun(*this, &MainWindow::on_start_exercise));
    row->append(*start_button_);

    stop_button_ = Gtk::make_managed<Gtk::Button>(tr("ui.stop", "Stop"));
    stop_button_->signal_clicked().connect(
        sigc::mem_fun(*this, &MainWindow::on_stop_exercise));
    stop_button_->set_sensitive(false);
    row->append(*stop_button_);

    history_button_ = Gtk::make_managed<Gtk::Button>(tr("ui.history", "History"));
    history_button_->signal_clicked().connect(
        sigc::mem_fun(*this, &MainWindow::on_show_history));
    row->append(*history_button_);

    auto* spacer = Gtk::make_managed<Gtk::Box>();
    spacer->set_hexpand(true);
    row->append(*spacer);

    auto* length_label = Gtk::make_managed<Gtk::Label>(tr("ui.length", "Length:"));
    row->append(*length_label);

    length_spin_ = Gtk::make_managed<Gtk::SpinButton>();
    length_spin_->set_range(kMinExerciseLength, kMaxExerciseLength);
    length_spin_->set_increments(1, 5);
    length_spin_->set_value(kDefaultExerciseLength);
    row->append(*length_spin_);

    group->append(*row);

    // Wrap the frame in a box so we can return a Gtk::Box*.
    auto* wrapper = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
    wrapper->append(*frame);
    return wrapper;
}

Gtk::Box* MainWindow::build_exercise_group()
{
    auto* group = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    auto* frame = Gtk::make_managed<Gtk::Frame>(tr("ui.current_exercise", "Current Exercise"));
    exercise_frame_ = frame;
    frame->set_child(*group);

    auto* inner = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 8);
    inner->set_margin(8);

    note_label_ = Gtk::make_managed<Gtk::Label>(tr("ui.note", "Note:"));
    note_label_->set_markup("<span size=\"xx-large\" weight=\"bold\">" +
                            tr("ui.note", "Note:") + "</span>");
    inner->append(*note_label_);

    staff_widget_ = Gtk::make_managed<StaffWidget>();
    inner->append(*staff_widget_);

    progress_bar_ = Gtk::make_managed<Gtk::ProgressBar>();
    progress_bar_->set_show_text(true);
    inner->append(*progress_bar_);

    sequence_label_ = Gtk::make_managed<Gtk::Label>(tr("ui.sequence", "Sequence: --"));
    sequence_label_->set_use_markup(true);
    inner->append(*sequence_label_);

    group->append(*inner);

    auto* wrapper = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
    wrapper->append(*frame);
    return wrapper;
}

Gtk::Box* MainWindow::build_score_group()
{
    auto* group = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    auto* frame = Gtk::make_managed<Gtk::Frame>(tr("ui.score", "Score"));
    score_frame_ = frame;
    frame->set_child(*group);

    auto* row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    row->set_margin(8);

    score_label_ = Gtk::make_managed<Gtk::Label>(tr("ui.correct", "Correct: 0/0 (0%)"));
    row->append(*score_label_);

    group->append(*row);

    auto* wrapper = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
    wrapper->append(*frame);
    return wrapper;
}

Gtk::Box* MainWindow::build_valve_group()
{
    auto* group = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 6);
    auto* frame = Gtk::make_managed<Gtk::Frame>(tr("ui.valve_keyboard", "Valve Controls"));
    valve_frame_ = frame;
    frame->set_child(*group);

    auto* inner = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 8);
    inner->set_margin(8);

    // Valve buttons row.
    auto* buttons_row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    buttons_row->set_halign(Gtk::Align::CENTER);

    for (int v : {1, 2, 3}) {
        auto* btn = Gtk::make_managed<Gtk::ToggleButton>(std::to_string(v));
        btn->set_size_request(70, 70);
        btn->signal_toggled().connect([this, v, btn]() {
            on_valve_button_toggled(v, btn->get_active());
        });
        valve_buttons_[v] = btn;
        buttons_row->append(*btn);
    }

    open_button_ = Gtk::make_managed<Gtk::ToggleButton>("0");
    open_button_->set_size_request(70, 70);
    open_button_->signal_toggled().connect([this]() {
        on_open_button_toggled(open_button_->get_active());
    });
    buttons_row->append(*open_button_);

    inner->append(*buttons_row);

    // Valve state label.
    valve_state_label_ = Gtk::make_managed<Gtk::Label>("—");
    valve_state_label_->set_halign(Gtk::Align::CENTER);
    inner->append(*valve_state_label_);

    // Keyboard hint.
    keyboard_hint_label_ = Gtk::make_managed<Gtk::Label>(
        tr("ui.keyboard_hint", "J=1  K=2  L=3  Space=Open"));
    keyboard_hint_label_->set_halign(Gtk::Align::CENTER);
    keyboard_hint_label_->set_markup(
        "<span foreground=\"#868E96\" size=\"small\">" +
        tr("ui.keyboard_hint", "J=1  K=2  L=3  Space=Open") + "</span>");
    inner->append(*keyboard_hint_label_);

    group->append(*inner);

    auto* wrapper = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
    wrapper->append(*frame);
    return wrapper;
}

// ---------------------------------------------------------------------------
// Event handlers
// ---------------------------------------------------------------------------

void MainWindow::on_start_exercise()
{
    int length = static_cast<int>(length_spin_->get_value());
    controller_.start_exercise(length);

    stop_button_->set_sensitive(true);
    waiting_for_start_ = false;

    const std::string msg = controller_.auto_start
        ? tr("ui.session_started_auto",
             "Session started! Sequences will continue automatically. Click 'Stop' to end.")
        : tr("ui.session_started_manual",
             "Session started! Press S to generate the next sequence. Click 'Stop' to end.");
    feedback_label_->set_markup("<span foreground=\"#339AF0\">" + msg + "</span>");

    update_display();
}

void MainWindow::on_stop_exercise()
{
    if (!controller_.get_current_note()) {
        feedback_label_->set_markup(
            "<span foreground=\"#FF6B6B\">" +
            tr("ui.no_active_session", "No active session!") + "</span>");
        return;
    }

    controller_.finish_exercise();
    auto stats = controller_.get_session_stats();

    // Show session summary in a dialog.
    auto* dialog = new Gtk::MessageDialog(*this,
        tr("ui.session_completed", "Session Completed!"),
        false, Gtk::MessageType::INFO, Gtk::ButtonsType::OK, true);
    dialog->set_secondary_text(
        tr("ui.session_ended", "Session ended!") + "\n\n" +
        "Exercises: " + std::to_string(stats.total_exercises) + "\n" +
        "Attempts: " + std::to_string(stats.total_attempts) + "\n" +
        "Score: " + std::to_string(stats.total_score) + "/" +
        std::to_string(stats.total_attempts) + " (" +
        std::to_string(static_cast<int>(stats.average_percentage)) + "%)\n" +
        "Total time: " + std::to_string(static_cast<int>(stats.total_duration)) + " s");
    dialog->signal_response().connect([dialog](int) {
        dialog->hide();
    });
    dialog->show();

    stop_button_->set_sensitive(false);
    reset_ui_after_stop();
}

void MainWindow::on_show_history()
{
    auto* window = new HistoryWindow(controller_);
    window->set_transient_for(*this);
    window->signal_close_request().connect([window]() {
        window->hide();
        return true;
    }, false);
    window->show();
}

void MainWindow::on_show_settings()
{
    auto* dialog = new SettingsDialog(controller_);
    dialog->set_transient_for(*this);
    dialog->signal_save.connect([this, dialog](const nlohmann::json& new_settings) {
        controller_.update_settings(new_settings);
        // Refresh the UI to reflect the new settings.
        update_display();
        // Update the window title in case the language changed.
        set_title(get_translated_title());
        dialog->hide();
    });
    dialog->signal_close_request().connect([dialog]() {
        dialog->hide();
        return true;
    }, false);
    dialog->show();
}

void MainWindow::on_show_about()
{
    auto* dialog = new Gtk::MessageDialog(*this,
        tr("ui.about_action", "About"),
        false, Gtk::MessageType::INFO, Gtk::ButtonsType::OK, true);
    dialog->set_secondary_text(
        "Trumpet Trainer v1.0\n\n"
        "Application for practicing trumpet fingerings.\n"
        "C++/gtkmm port of the Python/PyQt6 version.");
    dialog->signal_response().connect([dialog](int) { dialog->hide(); });
    dialog->show();
}

void MainWindow::build_menu_bar()
{
    // GTK4: use a Gtk::PopoverMenu attached to a MenuButton in a HeaderBar.
    // We build the menu model with Gio::Menu and add it to a MenuButton.
    auto menu = Gio::Menu::create();

    // File menu.
    auto file_section = Gio::Menu::create();
    file_section->append(tr("ui.new_exercise", "New Exercise"), "win.new-exercise");
    file_section->append(tr("ui.stop", "Stop"), "win.stop");
    file_section->append(tr("ui.history", "History"), "win.history");
    menu->append_submenu(tr("ui.file_menu", "File"), file_section);

    // Tools menu.
    auto tools_section = Gio::Menu::create();
    tools_section->append(tr("ui.settings_action", "Settings"), "win.settings");
    menu->append_submenu(tr("ui.settings_menu", "Tools"), tools_section);

    // Help menu.
    auto help_section = Gio::Menu::create();
    help_section->append(tr("ui.about_action", "About"), "win.about");
    menu->append_submenu(tr("ui.help_menu", "Help"), help_section);

    // Register actions on the window.
    // MainWindow inherits Gtk::ApplicationWindow, which inherits
    // Gio::ActionMap, so add_action() is available directly.
    auto register_action = [this](const std::string& name, std::function<void()> fn) {
        auto action = Gio::SimpleAction::create(name);
        action->signal_activate().connect([fn](const Glib::VariantBase&) { fn(); });
        add_action(action);
    };
    register_action("new-exercise", [this]() { on_start_exercise(); });
    register_action("stop", [this]() { on_stop_exercise(); });
    register_action("history", [this]() { on_show_history(); });
    register_action("settings", [this]() { on_show_settings(); });
    register_action("about", [this]() { on_show_about(); });

    // Header bar with the menu button.
    auto* header = Gtk::make_managed<Gtk::HeaderBar>();
    auto* menu_button = Gtk::make_managed<Gtk::MenuButton>();
    menu_button->set_icon_name("open-menu-symbolic");
    menu_button->set_menu_model(menu);
    menu_button->set_tooltip_text(tr("ui.menu", "Menu"));
    header->pack_end(*menu_button);

    set_titlebar(*header);
}

void MainWindow::register_translatable_widgets()
{
    auto& tm = controller_.translation_manager();

    // Helper: register a widget with a callback that sets its label.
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
    auto reg_frame = [&tm](Gtk::Frame* frame, const std::string& key) {
        tm.register_widget(
            reinterpret_cast<std::uintptr_t>(frame),
            key,
            [frame](const std::string& s) { frame->set_label(s); });
    };

    // Control group.
    reg_button(start_button_, "ui.new_exercise");
    reg_button(stop_button_, "ui.stop");
    reg_button(history_button_, "ui.history");

    // Exercise group.
    reg_frame(exercise_frame_, "ui.current_exercise");
    reg_frame(score_frame_, "ui.score");
    reg_frame(valve_frame_, "ui.valve_keyboard");

    // Score label is updated dynamically in update_display(), so we don't
    // register it here — it would be overwritten on every language change.

    // Valve group.
    reg_label(keyboard_hint_label_, "ui.keyboard_hint");

    // Feedback label is updated dynamically, so we don't register it.

    // Connect to the language-changed signal to update the window title
    // and menu bar (which can't be registered as simple widgets).
    tm.signal_language_changed().connect(
        sigc::mem_fun(*this, &MainWindow::on_language_changed));
}

void MainWindow::on_language_changed()
{
    set_title(get_translated_title());
    // Rebuild the menu bar with the new translations.
    build_menu_bar();
    // Refresh the display (note label, sequence, etc. use tr()).
    update_display();
}

void MainWindow::on_valve_button_toggled(int valve, bool active)
{
    if (active) {
        pressed_valves_.insert(valve);
        open_pressed_ = false;
        if (open_button_) {
            open_button_->set_active(false);
        }
    } else {
        pressed_valves_.erase(valve);
    }
    // Toggle the CSS class so the pressed state is clearly visible.
    if (auto it = valve_buttons_.find(valve); it != valve_buttons_.end()) {
        if (active) {
            it->second->add_css_class("valve-pressed");
        } else {
            it->second->remove_css_class("valve-pressed");
        }
    }
    update_valve_state_display();

    if (!pressed_valves_.empty()) {
        Fingering f(pressed_valves_.begin(), pressed_valves_.end());
        std::sort(f.begin(), f.end());
        pending_valves_ = f;
    }
    schedule_submit();
}

void MainWindow::on_open_button_toggled(bool active)
{
    if (active) {
        open_pressed_ = true;
        pressed_valves_.clear();
        for (auto& [v, btn] : valve_buttons_) {
            btn->set_active(false);
            btn->remove_css_class("valve-pressed");
        }
        pending_valves_ = Fingering{};
    } else {
        open_pressed_ = false;
    }
    if (open_button_) {
        if (active) {
            open_button_->add_css_class("valve-pressed");
        } else {
            open_button_->remove_css_class("valve-pressed");
        }
    }
    update_valve_state_display();
    schedule_submit();
}

bool MainWindow::on_key_pressed(guint keyval, guint /*keycode*/,
                                Gdk::ModifierType /*state*/)
{
    // Ignore auto-repeat: if the key is already in the set, it's a repeat.
    if (pressed_keys_.count(keyval)) {
        return true;
    }
    pressed_keys_.insert(keyval);

    // S key: start next sequence in manual mode.
    if (keyval == kKeyS && waiting_for_start_) {
        waiting_for_start_ = false;
        generate_new_sequence();
        return true;
    }

    // Valve keys.
    auto press_valve = [this](int v) {
        pressed_valves_.insert(v);
        open_pressed_ = false;
        if (open_button_) {
            open_button_->set_active(false);
            open_button_->remove_css_class("valve-pressed");
        }
        if (auto it = valve_buttons_.find(v); it != valve_buttons_.end()) {
            it->second->set_active(true);
            it->second->add_css_class("valve-pressed");
        }
        update_valve_state_display();
    };

    if (keyval == kKeyJ) {
        press_valve(1);
        return true;
    }
    if (keyval == kKeyK) {
        press_valve(2);
        return true;
    }
    if (keyval == kKeyL) {
        press_valve(3);
        return true;
    }
    if (keyval == kKeySpace) {
        open_pressed_ = true;
        pressed_valves_.clear();
        for (auto& [v, btn] : valve_buttons_) {
            btn->set_active(false);
            btn->remove_css_class("valve-pressed");
        }
        if (open_button_) {
            open_button_->set_active(true);
            open_button_->add_css_class("valve-pressed");
        }
        update_valve_state_display();
        return true;
    }

    return false;
}

void MainWindow::on_key_released(guint keyval, guint /*keycode*/,
                                 Gdk::ModifierType /*state*/)
{
    if (!pressed_keys_.count(keyval)) {
        return;
    }
    pressed_keys_.erase(keyval);

    // Capture the combination BEFORE removing the released key, but only
    // if no submit is already pending (to handle chords correctly).
    if (!submit_timer_.connected()) {
        if (open_pressed_) {
            pending_valves_ = Fingering{};
        } else if (!pressed_valves_.empty()) {
            Fingering f(pressed_valves_.begin(), pressed_valves_.end());
            std::sort(f.begin(), f.end());
            pending_valves_ = f;
        }
    }

    if (keyval == kKeyJ) {
        pressed_valves_.erase(1);
        if (auto it = valve_buttons_.find(1); it != valve_buttons_.end()) {
            it->second->set_active(false);
            it->second->remove_css_class("valve-pressed");
        }
    } else if (keyval == kKeyK) {
        pressed_valves_.erase(2);
        if (auto it = valve_buttons_.find(2); it != valve_buttons_.end()) {
            it->second->set_active(false);
            it->second->remove_css_class("valve-pressed");
        }
    } else if (keyval == kKeyL) {
        pressed_valves_.erase(3);
        if (auto it = valve_buttons_.find(3); it != valve_buttons_.end()) {
            it->second->set_active(false);
            it->second->remove_css_class("valve-pressed");
        }
    } else if (keyval == kKeySpace) {
        open_pressed_ = false;
        if (open_button_) {
            open_button_->set_active(false);
            open_button_->remove_css_class("valve-pressed");
        }
    }

    update_valve_state_display();
    schedule_submit();
}

// ---------------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------------

void MainWindow::schedule_submit()
{
    // Disconnect any pending timer (restart the debounce).
    if (submit_timer_.connected()) {
        submit_timer_.disconnect();
    }
    // glibmm-2.68: connect_once() returns void, so use connect() with a
    // callback that returns false (one-shot). The connection is stored so
    // we can disconnect it if a new key event arrives.
    submit_timer_ = Glib::signal_timeout().connect(
        [this]() -> bool {
            submit_keyboard_answer();
            return false;  // one-shot
        },
        kSubmitDebounceMs);
}

void MainWindow::submit_keyboard_answer()
{
    if (!controller_.get_current_note()) {
        pending_valves_.reset();
        return;
    }

    auto valves = pending_valves_;
    pending_valves_.reset();

    if (!valves) {
        return;
    }

    submit_valves(*valves);

    // Reset state after submission.
    pressed_valves_.clear();
    open_pressed_ = false;
    clear_valve_buttons();
    update_valve_state_display();
}

void MainWindow::submit_valves(const Fingering& valves)
{
    if (!controller_.get_current_note()) {
        feedback_label_->set_markup(
            "<span foreground=\"#FF6B6B\">" +
            tr("ui.start_exercise_first", "First start a new exercise!") + "</span>");
        return;
    }

    auto current_note_display = controller_.get_current_note_display();
    auto correct_fingering = controller_.get_current_fingering_display();

    auto [is_correct, _] = controller_.check_answer(valves);

    update_display();

    if (is_correct) {
        std::string msg = tr("ui.correct_answer",
                             "Correct! {note} fingering is {fingering}");
        // Replace placeholders.
        auto replace_all = [](std::string s, const std::string& from, const std::string& to) {
            std::size_t pos = 0;
            while ((pos = s.find(from, pos)) != std::string::npos) {
                s.replace(pos, from.size(), to);
                pos += to.size();
            }
            return s;
        };
        msg = replace_all(msg, "{note}", current_note_display.value_or(""));
        msg = replace_all(msg, "{fingering}", correct_fingering.value_or(""));
        feedback_label_->set_markup("<span foreground=\"#51CF66\">" + msg + "</span>");
    } else {
        std::string msg = tr("ui.wrong_answer",
                             "Wrong! {note} fingering is {fingering}");
        auto replace_all = [](std::string s, const std::string& from, const std::string& to) {
            std::size_t pos = 0;
            while ((pos = s.find(from, pos)) != std::string::npos) {
                s.replace(pos, from.size(), to);
                pos += to.size();
            }
            return s;
        };
        msg = replace_all(msg, "{note}", current_note_display.value_or(""));
        msg = replace_all(msg, "{fingering}", correct_fingering.value_or(""));
        feedback_label_->set_markup("<span foreground=\"#FF6B6B\">" + msg + "</span>");
    }

    if (controller_.is_exercise_complete()) {
        if (controller_.note_display_mode == "staff") {
            reveal_sequence_with_names();
        }

        if (controller_.auto_start) {
            auto_start_timer_ = Glib::signal_timeout().connect(
                [this]() -> bool {
                    generate_new_sequence();
                    return false;  // one-shot
                },
                kAutoStartDelayMs);
        } else {
            waiting_for_start_ = true;
            feedback_label_->set_markup(
                "<span foreground=\"#339AF0\">" +
                tr("ui.press_s_to_continue", "Exercise completed! Press S to continue") +
                "</span>");
        }
    }
}

void MainWindow::update_valve_state_display()
{
    std::string state;
    if (open_pressed_) {
        state = tr("trumpet.open", "Open");
    } else if (!pressed_valves_.empty()) {
        bool first = true;
        for (int v : pressed_valves_) {
            if (!first) state += "+";
            state += std::to_string(v);
            first = false;
        }
    } else {
        state = "—";
    }
    valve_state_label_->set_text(state);
}

void MainWindow::clear_valve_buttons()
{
    for (auto& [v, btn] : valve_buttons_) {
        btn->set_active(false);
        btn->remove_css_class("valve-pressed");
    }
    if (open_button_) {
        open_button_->set_active(false);
        open_button_->remove_css_class("valve-pressed");
    }
}

// ---------------------------------------------------------------------------
// Display
// ---------------------------------------------------------------------------

void MainWindow::update_display()
{
    auto current_note = controller_.get_current_note();
    auto current_note_display = controller_.get_current_note_display();

    // Note label.
    if (current_note_display) {
        std::string msg = tr("ui.note_with_value", "Note: {note}");
        auto pos = msg.find("{note}");
        if (pos != std::string::npos) {
            msg.replace(pos, 6, *current_note_display);
        }
        note_label_->set_markup(
            "<span size=\"xx-large\" weight=\"bold\">" + msg + "</span>");
    } else {
        note_label_->set_markup(
            "<span size=\"xx-large\" weight=\"bold\">" +
            tr("ui.note", "Note:") + "</span>");
    }

    // Staff widget.
    staff_widget_->set_note(current_note);

    // Show/hide based on display mode.
    const std::string& mode = controller_.note_display_mode;
    const bool show_text = (mode == "text" || mode == "both");
    const bool show_staff = (mode == "staff" || mode == "both");
    note_label_->set_visible(show_text);
    staff_widget_->set_visible(show_staff);

    // Progress bar.
    progress_bar_->set_fraction(controller_.get_progress());

    // Score.
    auto sequence = controller_.get_exercise_sequence();
    auto answers = controller_.get_answers();
    auto [score, total_attempts] = controller_.get_score();
    const int total = static_cast<int>(sequence.size());

    if (total > 0) {
        const double percentage = (static_cast<double>(score) / total) * 100.0;
        std::string msg = tr("ui.correct", "Correct: {score}/{total} ({percentage:.1f}%)");
        auto replace_all = [](std::string s, const std::string& from, const std::string& to) {
            std::size_t pos = 0;
            while ((pos = s.find(from, pos)) != std::string::npos) {
                s.replace(pos, from.size(), to);
                pos += to.size();
            }
            return s;
        };
        msg = replace_all(msg, "{score}", std::to_string(score));
        msg = replace_all(msg, "{total}", std::to_string(total));
        // Format percentage with 1 decimal.
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f", percentage);
        msg = replace_all(msg, "{percentage:.1f}", buf);
        msg = replace_all(msg, "{percentage}", buf);
        score_label_->set_text(msg);
    } else {
        score_label_->set_text(tr("ui.correct", "Correct: 0/0 (0%)"));
    }

    // Sequence label.
    if (!sequence.empty()) {
        const bool hide_names = (mode == "staff");
        std::string joined;
        for (std::size_t i = 0; i < sequence.size(); ++i) {
            if (i > 0) joined += " ";
            std::string symbol = hide_names
                ? "●"
                : controller_.trumpet_model().note_to_display(
                      sequence[i], controller_.use_english_notation);

            std::string color;
            if (i < answers.size() && answers[i].has_value()) {
                color = *answers[i] ? "#51CF66" : "#FF6B6B";
            } else if (static_cast<int>(i) == controller_.get_current_position()) {
                color = "#339AF0";
            } else {
                color = "#868E96";
            }
            joined += "<span foreground=\"" + color + "\">" + symbol + "</span>";
        }

        std::string base_msg = tr("ui.sequence", "Sequence: {sequence}");
        std::string seq_text;
        auto pos = base_msg.find("{sequence}");
        if (pos != std::string::npos) {
            seq_text = base_msg;
            seq_text.replace(pos, 10, joined);
        } else {
            seq_text = base_msg + " " + joined;
        }
        sequence_label_->set_markup(seq_text);
    } else {
        sequence_label_->set_text(tr("ui.sequence", "Sequence: --"));
    }
}

void MainWindow::reveal_sequence_with_names()
{
    auto sequence = controller_.get_exercise_sequence();
    auto answers = controller_.get_answers();
    if (sequence.empty()) {
        return;
    }

    std::string joined;
    for (std::size_t i = 0; i < sequence.size(); ++i) {
        if (i > 0) joined += " ";
        std::string note_display = controller_.trumpet_model().note_to_display(
            sequence[i], controller_.use_english_notation);
        std::string color = "#868E96";
        if (i < answers.size() && answers[i].has_value()) {
            color = *answers[i] ? "#51CF66" : "#FF6B6B";
        }
        joined += "<span foreground=\"" + color + "\">" + note_display + "</span>";
    }

    std::string base_msg = tr("ui.sequence", "Sequence: {sequence}");
    std::string seq_text;
    auto pos = base_msg.find("{sequence}");
    if (pos != std::string::npos) {
        seq_text = base_msg;
        seq_text.replace(pos, 10, joined);
    } else {
        seq_text = base_msg + " " + joined;
    }
    sequence_label_->set_markup(seq_text);
}

void MainWindow::generate_new_sequence()
{
    int length = static_cast<int>(length_spin_->get_value());
    controller_.continue_exercise(length);

    feedback_label_->set_markup(
        "<span foreground=\"#339AF0\">" +
        tr("ui.new_sequence_generated",
           "Exercise completed! New sequence generated. Continue...") +
        "</span>");

    update_display();
}

void MainWindow::reset_ui_after_stop()
{
    note_label_->set_markup(
        "<span size=\"xx-large\" weight=\"bold\">" +
        tr("ui.note", "Note:") + "</span>");
    staff_widget_->clear();
    sequence_label_->set_text(tr("ui.sequence", "Sequence: --"));
    progress_bar_->set_fraction(0.0);
    score_label_->set_text(tr("ui.correct", "Correct: 0/0 (0%)"));
    feedback_label_->set_markup(
        "<span foreground=\"#339AF0\">" +
        tr("ui.session_ended", "Session ended!") + "</span>");

    pressed_valves_.clear();
    open_pressed_ = false;
    pending_valves_.reset();
    waiting_for_start_ = false;
    update_valve_state_display();
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

std::string MainWindow::tr(const std::string& key, const std::string& default_value) const
{
    return controller_.tr(key, default_value);
}

std::string MainWindow::get_translated_title() const
{
    return tr("app.title", "Trumpet Trainer");
}

} // namespace trumpet
