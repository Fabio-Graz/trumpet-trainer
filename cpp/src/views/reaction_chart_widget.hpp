#pragma once

#include <map>
#include <string>
#include <vector>

#include <gtkmm.h>

#include "models/exercise_model.hpp"
#include "models/trumpet_model.hpp"

namespace trumpet {

/// Port of `src/views/reaction_chart_widget.py`.
///
/// Draws a horizontal bar chart of reaction times per note: for each note,
/// an "average" bar (blue) and a "total" bar (green). Notes with no data
/// show a dash. The chart height grows with the number of notes.
class ReactionChartWidget : public Gtk::DrawingArea {
public:
    ReactionChartWidget();

    /// Set the data to display.
    /// `stats` maps note → ReactionStats (count, total, average).
    /// `note_order` is the ordered list of notes (low → high).
    /// `trumpet_model` is used to convert note names to display notation.
    void set_data(const std::map<std::string, ReactionStats>& stats,
                  const std::vector<std::string>& note_order,
                  const TrumpetModel& trumpet_model,
                  bool use_english = false);

private:
    void draw(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);

    std::map<std::string, ReactionStats> stats_;
    std::vector<std::string> note_order_;
    const TrumpetModel* trumpet_model_ = nullptr;
    bool use_english_ = false;
};

} // namespace trumpet
