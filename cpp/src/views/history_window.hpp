#pragma once

#include <string>

#include <gtkmm.h>

#include "controllers/main_controller.hpp"

namespace trumpet {

/// Port of `src/views/history_window.py`.
///
/// Shows the exercise history in a table: date, sequence (colored), score,
/// percentage, duration, and a "Details" button per row. Also provides
/// "Clear history" and "Reaction chart" buttons.
class HistoryWindow : public Gtk::Window {
public:
    explicit HistoryWindow(MainController& controller);

private:
    void build_ui();
    void load_history();
    void on_clear_history();
    void on_show_reaction_chart();
    void on_show_details(const ExerciseResult& result);

    std::string format_sequence(const std::vector<std::string>& sequence,
                                const std::vector<std::optional<bool>>& answers) const;
    std::string tr(const std::string& key, const std::string& default_value = "") const;

    MainController& controller_;

    Gtk::ListBox* list_box_ = nullptr;
    Gtk::Label* empty_label_ = nullptr;
};

} // namespace trumpet
