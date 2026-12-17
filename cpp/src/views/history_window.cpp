#include "views/history_window.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "views/reaction_chart_widget.hpp"

namespace trumpet {

namespace {

/// Format a time_point as "dd/mm/yyyy HH:MM".
std::string format_timestamp(std::chrono::system_clock::time_point tp)
{
    const std::time_t t = std::chrono::system_clock::to_time_t(tp);
    std::tm tm{};
    localtime_r(&t, &tm);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%d/%m/%Y %H:%M");
    return oss.str();
}

} // namespace

HistoryWindow::HistoryWindow(MainController& controller)
    : controller_(controller)
{
    set_title(tr("ui.history", "History") + " - Trumpet Trainer");
    set_default_size(1000, 600);

    build_ui();
    load_history();
    register_translatable_widgets();
}

void HistoryWindow::build_ui()
{
    auto* main_box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 10);
    main_box->set_margin(20);

    // Title.
    title_label_ = Gtk::make_managed<Gtk::Label>();
    title_label_->set_markup("<span size=\"x-large\" weight=\"bold\">" +
                             tr("ui.history", "History") + "</span>");
    title_label_->set_halign(Gtk::Align::CENTER);
    main_box->append(*title_label_);

    // Scrolled list.
    auto* scrolled = Gtk::make_managed<Gtk::ScrolledWindow>();
    scrolled->set_vexpand(true);
    scrolled->set_hexpand(true);
    scrolled->set_policy(Gtk::PolicyType::AUTOMATIC, Gtk::PolicyType::AUTOMATIC);

    list_box_ = Gtk::make_managed<Gtk::ListBox>();
    list_box_->set_selection_mode(Gtk::SelectionMode::NONE);
    scrolled->set_child(*list_box_);
    main_box->append(*scrolled);

    // Empty-state label (shown when there is no history).
    empty_label_ = Gtk::make_managed<Gtk::Label>(
        tr("ui.no_history", "No exercise history yet."));
    empty_label_->set_halign(Gtk::Align::CENTER);
    empty_label_->set_margin(20);
    main_box->append(*empty_label_);

    // Button row.
    auto* button_row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);

    clear_button_ = Gtk::make_managed<Gtk::Button>(
        tr("ui.clear_history", "Clear History"));
    clear_button_->signal_clicked().connect(
        sigc::mem_fun(*this, &HistoryWindow::on_clear_history));
    button_row->append(*clear_button_);

    chart_button_ = Gtk::make_managed<Gtk::Button>(
        tr("ui.reaction_chart", "Reaction Chart"));
    chart_button_->signal_clicked().connect(
        sigc::mem_fun(*this, &HistoryWindow::on_show_reaction_chart));
    button_row->append(*chart_button_);

    auto* spacer = Gtk::make_managed<Gtk::Box>();
    spacer->set_hexpand(true);
    button_row->append(*spacer);

    close_button_ = Gtk::make_managed<Gtk::Button>(
        tr("ui.close", "Close"));
    close_button_->signal_clicked().connect([this]() { hide(); });
    button_row->append(*close_button_);

    main_box->append(*button_row);

    set_child(*main_box);
}

void HistoryWindow::load_history()
{
    // Clear existing rows.
    while (auto* child = list_box_->get_first_child()) {
        list_box_->remove(*child);
    }

    auto history = controller_.get_exercise_history();
    if (history.empty()) {
        empty_label_->set_visible(true);
        return;
    }
    empty_label_->set_visible(false);

    // Show most recent first.
    for (auto it = history.rbegin(); it != history.rend(); ++it) {
        const ExerciseResult& result = *it;

        auto* row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 12);
        row->set_margin(6);

        // Date.
        auto* date_label = Gtk::make_managed<Gtk::Label>(format_timestamp(result.timestamp));
        date_label->set_size_request(140, -1);
        row->append(*date_label);

        // Sequence (colored markup).
        auto* seq_label = Gtk::make_managed<Gtk::Label>();
        seq_label->set_markup(format_sequence(result.sequence, result.answers));
        seq_label->set_hexpand(true);
        seq_label->set_halign(Gtk::Align::START);
        row->append(*seq_label);

        // Score.
        auto* score_label = Gtk::make_managed<Gtk::Label>(
            std::to_string(result.score) + "/" + std::to_string(result.total));
        score_label->set_size_request(60, -1);
        row->append(*score_label);

        // Percentage (colored).
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f%%", result.percentage);
        auto* perc_label = Gtk::make_managed<Gtk::Label>();
        std::string color = "#FF6B6B";  // red
        if (result.percentage >= 80.0) {
            color = "#51CF66";  // green
        } else if (result.percentage >= 60.0) {
            color = "#FCC419";  // yellow
        }
        perc_label->set_markup("<span foreground=\"" + color + "\" weight=\"bold\">" +
                               std::string(buf) + "</span>");
        perc_label->set_size_request(70, -1);
        row->append(*perc_label);

        // Duration.
        std::snprintf(buf, sizeof(buf), "%.1fs", result.duration);
        auto* time_label = Gtk::make_managed<Gtk::Label>(buf);
        time_label->set_size_request(70, -1);
        row->append(*time_label);

        // Details button.
        auto* details_button = Gtk::make_managed<Gtk::Button>(
            tr("ui.details", "Details"));
        details_button->signal_clicked().connect([this, result]() {
            on_show_details(result);
        });
        row->append(*details_button);

        list_box_->append(*row);
    }
}

void HistoryWindow::on_clear_history()
{
    auto* dialog = new Gtk::MessageDialog(*this,
        tr("ui.confirm_clear", "Confirm"),
        false, Gtk::MessageType::QUESTION, Gtk::ButtonsType::YES_NO, true);
    dialog->set_secondary_text(
        tr("ui.confirm_clear_history", "Do you really want to clear all history?"));
    dialog->signal_response().connect([this, dialog](int response) {
        if (response == Gtk::ResponseType::YES) {
            controller_.clear_exercise_history();
            load_history();
        }
        dialog->hide();
    });
    dialog->show();
}

void HistoryWindow::on_show_reaction_chart()
{
    auto stats = controller_.get_reaction_stats_by_note();
    if (stats.empty()) {
        auto* dialog = new Gtk::MessageDialog(*this,
            tr("ui.reaction_chart", "Reaction Chart"),
            false, Gtk::MessageType::INFO, Gtk::ButtonsType::OK, true);
        dialog->set_secondary_text(
            tr("ui.no_reaction_data",
               "No reaction time data available.\nComplete at least one exercise to see the chart."));
        dialog->signal_response().connect([dialog](int) { dialog->hide(); });
        dialog->show();
        return;
    }

    // Build the note order: all notes from the trumpet model that have data.
    const auto& tm = controller_.trumpet_model();
    std::vector<std::string> note_order;
    for (const auto& note : tm.get_all_notes()) {
        if (stats.count(note) > 0) {
            note_order.push_back(note);
        }
    }

    auto* dialog = new Gtk::Window();
    dialog->set_title(tr("ui.reaction_chart", "Reaction Chart"));
    dialog->set_default_size(700, 500);
    dialog->set_transient_for(*this);
    dialog->set_modal(true);
    dialog->set_hide_on_close(true);

    auto* box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 8);
    box->set_margin(12);

    auto* title = Gtk::make_managed<Gtk::Label>();
    title->set_markup("<span size=\"large\" weight=\"bold\">" +
                      tr("ui.reaction_chart_title",
                         "Reaction times per note (average and total)") + "</span>");
    title->set_halign(Gtk::Align::CENTER);
    box->append(*title);

    auto* scrolled = Gtk::make_managed<Gtk::ScrolledWindow>();
    scrolled->set_vexpand(true);
    scrolled->set_hexpand(true);

    auto* chart = Gtk::make_managed<ReactionChartWidget>();
    chart->set_data(stats, note_order, tm, controller_.use_english_notation);
    scrolled->set_child(*chart);
    box->append(*scrolled);

    auto* close_button = Gtk::make_managed<Gtk::Button>(tr("ui.close", "Close"));
    close_button->signal_clicked().connect([dialog]() { dialog->hide(); });
    box->append(*close_button);

    dialog->set_child(*box);
    dialog->show();
}

void HistoryWindow::on_show_details(const ExerciseResult& result)
{
    // Build the reaction times table as Pango markup.
    std::string reaction_html;
    if (!result.reaction_times.empty()) {
        reaction_html = "<b>Reaction times per note:</b>\n";
        for (std::size_t i = 0; i < result.sequence.size(); ++i) {
            const std::string& note = result.sequence[i];
            const std::string note_display = controller_.trumpet_model().note_to_display(
                note, controller_.use_english_notation);

            std::string mark = "—";
            std::string color = "#868E96";
            if (i < result.answers.size() && result.answers[i].has_value()) {
                if (*result.answers[i]) {
                    mark = "✓";
                    color = "#51CF66";
                } else {
                    mark = "✗";
                    color = "#FF6B6B";
                }
            }

            std::string rt_str = "—";
            if (i < result.reaction_times.size() && result.reaction_times[i].has_value()) {
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%.2fs", *result.reaction_times[i]);
                rt_str = buf;
            }

            reaction_html += "<span foreground=\"" + color + "\" weight=\"bold\">" +
                             mark + "</span>  " + note_display + "  " + rt_str + "\n";
        }
    }

    std::string details =
        "<b>Date:</b> " + format_timestamp(result.timestamp) + "\n" +
        "<b>Sequence:</b> " + format_sequence(result.sequence, result.answers) + "\n" +
        "<b>Score:</b> " + std::to_string(result.score) + "/" +
        std::to_string(result.total) + " (" +
        std::to_string(static_cast<int>(result.percentage)) + "%)\n" +
        "<b>Duration:</b> " + std::to_string(static_cast<int>(result.duration)) + " s\n";

    if (!reaction_html.empty()) {
        details += "\n" + reaction_html;
    }

    auto* dialog = new Gtk::MessageDialog(*this,
        tr("ui.details", "Details"),
        false, Gtk::MessageType::INFO, Gtk::ButtonsType::OK, true);
    dialog->set_secondary_text(details, true);  // use_markup = true
    dialog->signal_response().connect([dialog](int) { dialog->hide(); });
    dialog->show();
}

std::string HistoryWindow::format_sequence(
    const std::vector<std::string>& sequence,
    const std::vector<std::optional<bool>>& answers) const
{
    std::string result;
    for (std::size_t i = 0; i < sequence.size(); ++i) {
        if (i > 0) result += " ";
        const std::string note_display = controller_.trumpet_model().note_to_display(
            sequence[i], controller_.use_english_notation);

        std::string color = "#868E96";
        if (i < answers.size() && answers[i].has_value()) {
            color = *answers[i] ? "#51CF66" : "#FF6B6B";
        }
        result += "<span foreground=\"" + color + "\" weight=\"bold\">" +
                  note_display + "</span>";
    }
    return result;
}

void HistoryWindow::register_translatable_widgets()
{
    auto& tm = controller_.translation_manager();

    auto reg_button = [&tm](Gtk::Button* button, const std::string& key) {
        tm.register_widget(
            reinterpret_cast<std::uintptr_t>(button),
            key,
            [button](const std::string& s) { button->set_label(s); });
    };
    auto reg_label = [&tm](Gtk::Label* label, const std::string& key) {
        tm.register_widget(
            reinterpret_cast<std::uintptr_t>(label),
            key,
            [label](const std::string& s) { label->set_text(s); });
    };

    reg_button(clear_button_, "ui.clear_history");
    reg_button(chart_button_, "ui.reaction_chart");
    reg_button(close_button_, "ui.close");
    reg_label(empty_label_, "ui.no_history");

    // Connect to the language-changed signal to update the title and
    // reload the table (so note names and colors reflect the new language).
    tm.signal_language_changed().connect(
        sigc::mem_fun(*this, &HistoryWindow::on_language_changed));
}

void HistoryWindow::on_language_changed()
{
    set_title(tr("ui.history", "History") + " - Trumpet Trainer");
    title_label_->set_markup("<span size=\"x-large\" weight=\"bold\">" +
                             tr("ui.history", "History") + "</span>");
    load_history();
}

std::string HistoryWindow::tr(const std::string& key, const std::string& default_value) const
{
    return controller_.tr(key, default_value);
}

} // namespace trumpet
