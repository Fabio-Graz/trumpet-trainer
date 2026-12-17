#pragma once

#include <optional>
#include <string>

#include <gtkmm.h>

namespace trumpet {

/// Port of `src/views/staff_widget.py`.
///
/// Draws a treble staff and a note using Cairo. The vertical position of
/// each note is defined in `note_to_staff_position()`. Ledger lines are
/// drawn automatically for notes outside the staff.
class StaffWidget : public Gtk::DrawingArea {
public:
    StaffWidget();

    /// Set the note to display (internal format, e.g. "C4", "C#4").
    void set_note(const std::optional<std::string>& note);

    /// Remove the displayed note.
    void clear();

private:
    void draw(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);

    void draw_treble_clef(const Cairo::RefPtr<Cairo::Context>& cr,
                          double x, double staff_top, double line_gap,
                          const Gdk::RGBA& color);

    void draw_note(const Cairo::RefPtr<Cairo::Context>& cr,
                   const std::string& note,
                   double staff_left, double staff_right,
                   double staff_top, double line_gap,
                   const Gdk::RGBA& color);

    std::optional<std::string> note_;
};

} // namespace trumpet
