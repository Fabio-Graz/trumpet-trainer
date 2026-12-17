#include <gtkmm.h>
#include <iostream>

#include "models/note.hpp"

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.trumpettrainer.app");

    // Sanity check: exercise the core library so the linker keeps it.
    auto note = trumpet::Note::from_midi(60);
    std::cout << "Trumpet Trainer starting. Middle C = " << note.full_name()
              << " (MIDI " << note.midi_number() << ")\n";

    Gtk::Window window;
    window.set_title("Trumpet Trainer");
    window.set_default_size(950, 650);

    Gtk::Label label("Trumpet Trainer — C++/gtkmm port\n(scaffolding)");
    label.set_margin(20);
    window.set_child(label);

    return app->run(window, argc, argv);
}
