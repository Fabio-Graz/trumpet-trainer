#include <gtkmm.h>
#include <iostream>

#include "models/note.hpp"

namespace {

/// Builds the main window. Called by Gtk::Application when it activates.
Gtk::Window* build_main_window()
{
    auto* window = new Gtk::Window();
    window->set_title("Trumpet Trainer");
    window->set_default_size(950, 650);

    auto* label = Gtk::make_managed<Gtk::Label>(
        "Trumpet Trainer — C++/gtkmm port\n(scaffolding)");
    label->set_margin(20);
    window->set_child(*label);

    return window;
}

} // namespace

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.trumpettrainer.app");

    // Sanity check: exercise the core library so the linker keeps it.
    auto note = trumpet::Note::from_midi(60);
    std::cout << "Trumpet Trainer starting. Middle C = " << note.full_name()
              << " (MIDI " << note.midi_number() << ")\n";

    // gtkmm-4.0: make_window_and_run creates the window on activation and
    // runs the main loop. The window is owned by the application.
    return app->make_window_and_run<Gtk::Window>(argc, argv);
}
