#include "views/staff_widget.hpp"

#include <cmath>
#include <map>

namespace trumpet {

namespace {

/// Vertical position of each note on the staff, in "space" units.
/// 0 = bottom line (E4), 8 = top line (F5). Negative = below staff,
/// >8 = above staff. Port of NOTE_TO_STAFF_POSITION in staff_widget.py.
const std::map<std::string, int>& note_to_staff_position()
{
    static const std::map<std::string, int> positions = {
        // Low octave
        {"C4", -2}, {"C#4", -2},
        {"D4", -1}, {"D#4", -1},
        {"E4", 0},
        {"F4", 1}, {"F#4", 1},
        {"G4", 2}, {"G#4", 2},
        {"A4", 3}, {"A#4", 3},
        {"B4", 4},
        // Middle octave
        {"C5", 5}, {"C#5", 5},
        {"D5", 6}, {"D#5", 6},
        {"E5", 7},
        {"F5", 8}, {"F#5", 8},
        {"G5", 9}, {"G#5", 9},
        {"A5", 10}, {"A#5", 10},
        {"B5", 11},
        // High octave
        {"C6", 12},
    };
    return positions;
}

} // namespace

StaffWidget::StaffWidget()
{
    set_size_request(220, 160);
    set_hexpand(false);
    set_vexpand(false);
    set_halign(Gtk::Align::CENTER);

    // gtkmm-4.0: Gtk::DrawingArea uses set_draw_func() instead of the
    // on_draw() virtual (which was removed in gtkmm-4.0).
    set_draw_func(sigc::mem_fun(*this, &StaffWidget::draw));
}

void StaffWidget::set_note(const std::optional<std::string>& note)
{
    note_ = note;
    queue_draw();
}

void StaffWidget::clear()
{
    note_.reset();
    queue_draw();
}

void StaffWidget::draw(const Cairo::RefPtr<Cairo::Context>& cr, int w, int h)
{

    // Foreground color from the GTK theme.
    Gdk::RGBA color = get_color();
    if (!color.is_clear()) {
        cr->set_source_rgba(color.get_red(), color.get_green(),
                            color.get_blue(), color.get_alpha());
    } else {
        cr->set_source_rgb(0.13, 0.15, 0.16);  // fallback #212529
    }

    // Staff geometry.
    const double line_gap = 12.0;
    const double staff_height = line_gap * 4.0;
    const double staff_top = (h - staff_height) / 2.0;
    const double staff_left = 50.0;
    const double staff_right = w - 20.0;

    // Draw the 5 staff lines.
    cr->set_line_width(1.0);
    for (int i = 0; i < 5; ++i) {
        const double y = staff_top + i * line_gap;
        cr->move_to(staff_left, y);
        cr->line_to(staff_right, y);
        cr->stroke();
    }

    // Draw the treble clef.
    draw_treble_clef(cr, staff_left - 30.0, staff_top, line_gap, color);

    // Draw the note if present.
    if (note_) {
        const auto& positions = note_to_staff_position();
        if (positions.count(*note_)) {
            draw_note(cr, *note_, staff_left, staff_right,
                      staff_top, line_gap, color);
        }
    }
}

void StaffWidget::draw_treble_clef(const Cairo::RefPtr<Cairo::Context>& cr,
                                   double x, double staff_top, double line_gap,
                                   const Gdk::RGBA& color)
{
    // Use the Unicode treble clef (U+1D11E). Fall back to a stylized "G"
    // if the font doesn't have the glyph.
    cr->save();
    cr->set_source_rgba(color.get_red(), color.get_green(),
                        color.get_blue(), color.get_alpha());

    const double font_size = line_gap * 2.2;
    cr->select_font_face("Arial", Cairo::ToyFontFace::Slant::NORMAL,
                         Cairo::ToyFontFace::Weight::BOLD);
    cr->set_font_size(font_size);

    // The clef extends from below the bottom line to above the top line.
    const double clef_x = x;
    const double clef_y = staff_top + line_gap * 3.5;

    // Try the Unicode treble clef first.
    const std::string clef = "\U0001D11E";
    Cairo::TextExtents extents;
    cr->get_text_extents(clef, extents);
    if (extents.width > 0) {
        cr->move_to(clef_x, clef_y);
        cr->show_text(clef);
    } else {
        // Fallback: stylized "G".
        cr->move_to(clef_x, clef_y);
        cr->show_text("G");
    }

    cr->restore();
}

void StaffWidget::draw_note(const Cairo::RefPtr<Cairo::Context>& cr,
                            const std::string& note,
                            double staff_left, double staff_right,
                            double staff_top, double line_gap,
                            const Gdk::RGBA& color)
{
    const auto& positions = note_to_staff_position();
    const int position = positions.at(note);

    // Vertical position: position 0 = bottom line (staff_top + 4*line_gap),
    // position 8 = top line (staff_top).
    const double y = staff_top + (8 - position) * (line_gap / 2.0);

    // Horizontal position: center of the staff, slightly right.
    const double x = (staff_left + staff_right) / 2.0 + 20.0;

    // Note head radius.
    const double note_radius = line_gap * 0.55;

    cr->save();
    cr->set_source_rgba(color.get_red(), color.get_green(),
                        color.get_blue(), color.get_alpha());

    // Ledger lines for notes outside the staff.
    cr->set_line_width(1.0);
    if (position < 0) {
        // Ledger lines below: positions -2, -4, ...
        for (int ledger_pos = -2; ledger_pos >= position; ledger_pos -= 2) {
            const double ly = staff_top + (8 - ledger_pos) * (line_gap / 2.0);
            cr->move_to(x - note_radius * 1.8, ly);
            cr->line_to(x + note_radius * 1.8, ly);
            cr->stroke();
        }
    } else if (position > 8) {
        // Ledger lines above: positions 10, 12, ...
        for (int ledger_pos = 10; ledger_pos <= position; ledger_pos += 2) {
            const double ly = staff_top + (8 - ledger_pos) * (line_gap / 2.0);
            cr->move_to(x - note_radius * 1.8, ly);
            cr->line_to(x + note_radius * 1.8, ly);
            cr->stroke();
        }
    }

    // Note head (tilted ellipse).
    cr->save();
    cr->translate(x, y);
    cr->rotate(-20.0 * M_PI / 180.0);
    cr->scale(note_radius, note_radius * 0.75);
    cr->arc(0, 0, 1.0, 0, 2 * M_PI);
    cr->restore();
    cr->fill();

    // Stem: up if the note is below the middle line, down if above.
    cr->set_line_width(2.0);
    const double stem_length = line_gap * 3.5;
    if (position < 4) {
        // Stem up (right of the head).
        const double stem_x = x + note_radius * 0.9;
        cr->move_to(stem_x, y);
        cr->line_to(stem_x, y - stem_length);
    } else {
        // Stem down (left of the head).
        const double stem_x = x - note_radius * 0.9;
        cr->move_to(stem_x, y);
        cr->line_to(stem_x, y + stem_length);
    }
    cr->stroke();

    // Sharp sign if present.
    if (note.find('#') != std::string::npos) {
        cr->select_font_face("Arial", Cairo::ToyFontFace::Slant::NORMAL,
                             Cairo::ToyFontFace::Weight::BOLD);
        cr->set_font_size(line_gap * 1.6);
        cr->move_to(x - note_radius * 3.5, y + line_gap * 0.5);
        cr->show_text("\u266F");  // ♯
    }

    cr->restore();
}

} // namespace trumpet
