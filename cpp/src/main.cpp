#include <gtkmm.h>
#include <iostream>

#include "models/note.hpp"
#include "views/staff_widget.hpp"

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.trumpettrainer.app");

    // Sanity check: exercise the core library so the linker keeps it.
    auto note = trumpet::Note::from_midi(60);
    std::cout << "Trumpet Trainer starting. Middle C = " << note.full_name()
              << " (MIDI " << note.midi_number() << ")\n";

    // gtkmm-4.0: the 3-arg run(window, argc, argv) overload was removed.
    // Instead, connect to signal_activate and create the window there.
    // The application takes ownership of the window.
    app->signal_activate().connect([app]() {
        auto* window = app->get_active_window();
        if (window) {
            // Already have a window (e.g. second activation) — just present it.
            window->present();
            return;
        }

        auto* win = new Gtk::Window();
        win->set_title("Trumpet Trainer");
        win->set_default_size(950, 650);

        // Vertical box: title label + staff widget.
        auto* box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
        box->set_margin(20);

        auto* label = Gtk::make_managed<Gtk::Label>(
            "Trumpet Trainer — C++/gtkmm port\n(staff widget demo)");
        box->append(*label);

        // Staff widget showing a sample note (E4 = bottom line).
        auto* staff = Gtk::make_managed<trumpet::StaffWidget>();
        staff->set_note("E4");
        box->append(*staff);

        win->set_child(*box);

        app->add_window(*win);
        win->present();
    });

    return app->run(argc, argv);
}
