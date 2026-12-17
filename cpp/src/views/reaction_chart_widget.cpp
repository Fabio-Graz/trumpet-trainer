#include "views/reaction_chart_widget.hpp"

#include <algorithm>
#include <cstdio>

namespace trumpet {

namespace {

// Colors (matching the Python version).
constexpr double kColorAvgR = 0.20, kColorAvgG = 0.60, kColorAvgB = 0.94;   // #339AF0
constexpr double kColorTotalR = 0.32, kColorTotalG = 0.81, kColorTotalB = 0.40;  // #51CF66
constexpr double kColorGridR = 0.87, kColorGridG = 0.89, kColorGridB = 0.90;  // #DEE2E6
constexpr double kColorMutedR = 0.68, kColorMutedG = 0.71, kColorMutedB = 0.73;  // #ADB5BD

// Layout constants.
constexpr int kLabelWidth = 60;
constexpr int kRowHeight = 28;
constexpr int kBarHeight = 9;
constexpr int kTopMargin = 30;

} // namespace

ReactionChartWidget::ReactionChartWidget()
{
    set_hexpand(true);
    set_vexpand(true);
    set_size_request(-1, 200);

    set_draw_func(sigc::mem_fun(*this, &ReactionChartWidget::draw));
}

void ReactionChartWidget::set_data(
    const std::map<std::string, ReactionStats>& stats,
    const std::vector<std::string>& note_order,
    const TrumpetModel& trumpet_model,
    bool use_english)
{
    stats_ = stats;
    note_order_ = note_order;
    trumpet_model_ = &trumpet_model;
    use_english_ = use_english;

    // Dynamic height based on the number of notes.
    const int min_height = std::max(200, 40 + static_cast<int>(note_order.size()) * kRowHeight);
    set_size_request(-1, min_height);

    queue_draw();
}

void ReactionChartWidget::draw(const Cairo::RefPtr<Cairo::Context>& cr,
                               int w, int h)
{
    // Foreground color from the GTK theme.
    Gdk::RGBA color = get_color();
    double text_r = 0.13, text_g = 0.15, text_b = 0.16;  // fallback #212529
    if (!color.is_clear()) {
        text_r = color.get_red();
        text_g = color.get_green();
        text_b = color.get_blue();
    }

    if (note_order_.empty()) {
        // No data — show a centered message.
        cr->set_source_rgb(kColorMutedR, kColorMutedG, kColorMutedB);
        cr->select_font_face("Sans", Cairo::ToyFontFace::Slant::NORMAL,
                             Cairo::ToyFontFace::Weight::NORMAL);
        cr->set_font_size(11);
        const std::string msg = "No reaction time data available";
        Cairo::TextExtents extents;
        cr->get_text_extents(msg, extents);
        cr->move_to((w - extents.width) / 2.0, h / 2.0);
        cr->show_text(msg);
        return;
    }

    const double chart_left = kLabelWidth + 10;
    const double chart_right = w - 20;
    const double chart_width = chart_right - chart_left;

    // Compute max values for scaling.
    double max_total = 0.0;
    double max_avg = 0.0;
    for (const auto& note : note_order_) {
        auto it = stats_.find(note);
        if (it != stats_.end()) {
            max_total = std::max(max_total, it->second.total);
            max_avg = std::max(max_avg, it->second.average);
        }
    }
    if (max_total <= 0.0) max_total = 1.0;
    if (max_avg <= 0.0) max_avg = 1.0;

    // ---- Legend ----
    cr->select_font_face("Sans", Cairo::ToyFontFace::Slant::NORMAL,
                         Cairo::ToyFontFace::Weight::NORMAL);
    cr->set_font_size(9);
    cr->set_source_rgb(text_r, text_g, text_b);

    const double legend_y = 8;
    cr->set_source_rgb(kColorAvgR, kColorAvgG, kColorAvgB);
    cr->rectangle(chart_left, legend_y, 12, 10);
    cr->fill();
    cr->set_source_rgb(text_r, text_g, text_b);
    cr->move_to(chart_left + 16, legend_y + 9);
    cr->show_text("Average (s)");

    cr->set_source_rgb(kColorTotalR, kColorTotalG, kColorTotalB);
    cr->rectangle(chart_left + 100, legend_y, 12, 10);
    cr->fill();
    cr->set_source_rgb(text_r, text_g, text_b);
    cr->move_to(chart_left + 116, legend_y + 9);
    cr->show_text("Total (s)");

    // ---- Rows ----
    for (std::size_t i = 0; i < note_order_.size(); ++i) {
        const std::string& note = note_order_[i];
        const double y = kTopMargin + static_cast<double>(i) * kRowHeight;

        // Note label (right-aligned).
        std::string note_display = note;
        if (trumpet_model_) {
            note_display = trumpet_model_->note_to_display(note, use_english_);
        }
        cr->select_font_face("Sans", Cairo::ToyFontFace::Slant::NORMAL,
                             Cairo::ToyFontFace::Weight::BOLD);
        cr->set_font_size(10);
        cr->set_source_rgb(text_r, text_g, text_b);
        Cairo::TextExtents extents;
        cr->get_text_extents(note_display, extents);
        cr->move_to(kLabelWidth - extents.width, y + kRowHeight / 2.0 + extents.height / 2.0);
        cr->show_text(note_display);

        // Baseline.
        cr->set_source_rgb(kColorGridR, kColorGridG, kColorGridB);
        cr->set_line_width(1.0);
        cr->move_to(chart_left, y + kRowHeight - 2);
        cr->line_to(chart_right, y + kRowHeight - 2);
        cr->stroke();

        auto it = stats_.find(note);
        if (it == stats_.end() || it->second.count == 0) {
            // No data — show a dash.
            cr->set_source_rgb(kColorMutedR, kColorMutedG, kColorMutedB);
            cr->select_font_face("Sans", Cairo::ToyFontFace::Slant::NORMAL,
                                 Cairo::ToyFontFace::Weight::NORMAL);
            cr->set_font_size(9);
            cr->move_to(chart_left, y + kRowHeight / 2.0 + 3);
            cr->show_text("—");
            continue;
        }

        const ReactionStats& s = it->second;

        // Average bar (top of the row).
        const double avg_w = (s.average / max_avg) * chart_width;
        cr->set_source_rgb(kColorAvgR, kColorAvgG, kColorAvgB);
        cr->rectangle(chart_left, y + 3, avg_w, kBarHeight);
        cr->fill();

        // Total bar (bottom of the row).
        const double total_w = (s.total / max_total) * chart_width;
        cr->set_source_rgb(kColorTotalR, kColorTotalG, kColorTotalB);
        cr->rectangle(chart_left, y + 3 + kBarHeight + 2, total_w, kBarHeight);
        cr->fill();

        // Text values to the right of the bars.
        cr->select_font_face("Sans", Cairo::ToyFontFace::Slant::NORMAL,
                             Cairo::ToyFontFace::Weight::NORMAL);
        cr->set_font_size(8);
        cr->set_source_rgb(text_r, text_g, text_b);

        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.2fs", s.average);
        cr->move_to(chart_left + avg_w + 4, y + 3 + kBarHeight - 1);
        cr->show_text(buf);

        std::snprintf(buf, sizeof(buf), "%.1fs", s.total);
        cr->move_to(chart_left + total_w + 4, y + 3 + kBarHeight + 2 + kBarHeight - 1);
        cr->show_text(buf);
    }
}

} // namespace trumpet
