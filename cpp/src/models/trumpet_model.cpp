#include "models/trumpet_model.hpp"

#include <algorithm>
#include <set>

namespace trumpet {

namespace {

/// Compare two fingerings as sets (order-independent).
bool same_fingering(const Fingering& a, const Fingering& b)
{
    if (a.size() != b.size()) {
        return false;
    }
    std::set<int> sa(a.begin(), a.end());
    std::set<int> sb(b.begin(), b.end());
    return sa == sb;
}

} // namespace

TrumpetModel::TrumpetModel()
{
    // Primary fingerings — port of TRUMPET_FINGERINGS in trumpet_model.py.
    // Order matters: it defines the low → high note ordering.
    const std::vector<std::pair<std::string, Fingering>> primary = {
        // Low octave (C4 - B4)
        {"C4",  {}},
        {"C#4", {1, 2, 3}},
        {"D4",  {1, 3}},
        {"D#4", {2, 3}},
        {"E4",  {1, 2}},
        {"F4",  {1}},
        {"F#4", {2}},
        {"G4",  {}},
        {"G#4", {2, 3}},
        {"A4",  {1, 2}},
        {"A#4", {1}},
        {"B4",  {2}},
        // Middle octave (C5 - B5)
        {"C5",  {}},
        {"C#5", {1, 2, 3}},
        {"D5",  {1, 3}},
        {"D#5", {2, 3}},
        {"E5",  {1, 2}},
        {"F5",  {1}},
        {"F#5", {2}},
        {"G5",  {}},
        {"G#5", {2, 3}},
        {"A5",  {1, 2}},
        {"A#5", {1}},
        {"B5",  {2}},
        // High octave (C6)
        {"C6",  {}},
    };

    for (const auto& [note, fingering] : primary) {
        note_order_.push_back(note);
        fingerings_[note] = fingering;
    }

    // Alternate fingerings — port of TRUMPET_ALTERNATE_FINGERINGS.
    alternates_["E4"] = {{3}};
    alternates_["E5"] = {{3}};
    alternates_["A4"] = {{3}};
    alternates_["A5"] = {{3}};
    alternates_["B4"] = {{1, 2, 3}};
    alternates_["B5"] = {{1, 2, 3}};
}

std::vector<std::string> TrumpetModel::get_all_notes() const
{
    return note_order_;
}

bool TrumpetModel::is_natural(const std::string& note) const
{
    if (note.empty()) {
        return false;
    }
    const char first = note[0];
    const bool is_natural_letter =
        first == 'C' || first == 'D' || first == 'E' ||
        first == 'F' || first == 'G' || first == 'A' || first == 'B';
    return is_natural_letter &&
           note.find('#') == std::string::npos &&
           note.find('b') == std::string::npos;
}

std::vector<std::string> TrumpetModel::get_notes_in_range(
    const std::string& min_note,
    const std::string& max_note,
    bool include_accidentals) const
{
    if (note_order_.empty()) {
        return {};
    }

    // Find indices of min/max; if not found, ignore that bound.
    std::size_t start_idx = 0;
    std::size_t end_idx = note_order_.size() - 1;

    auto find_index = [this](const std::string& n) -> std::optional<std::size_t> {
        for (std::size_t i = 0; i < note_order_.size(); ++i) {
            if (note_order_[i] == n) {
                return i;
            }
        }
        return std::nullopt;
    };

    if (auto idx = find_index(min_note)) {
        start_idx = *idx;
    }
    if (auto idx = find_index(max_note)) {
        end_idx = *idx;
    }

    // If reversed, swap.
    if (start_idx > end_idx) {
        std::swap(start_idx, end_idx);
    }

    std::vector<std::string> result;
    for (std::size_t i = start_idx; i <= end_idx; ++i) {
        const std::string& note = note_order_[i];
        if (!include_accidentals && !is_natural(note)) {
            continue;
        }
        result.push_back(note);
    }
    return result;
}

std::optional<Fingering> TrumpetModel::get_fingering(const std::string& note) const
{
    auto it = fingerings_.find(note);
    if (it == fingerings_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<Fingering> TrumpetModel::get_alternate_fingerings(const std::string& note) const
{
    auto it = alternates_.find(note);
    if (it == alternates_.end()) {
        return {};
    }
    return it->second;
}

bool TrumpetModel::is_correct_fingering(const std::string& note, const Fingering& valves) const
{
    auto primary = get_fingering(note);
    if (!primary) {
        return false;
    }
    if (same_fingering(valves, *primary)) {
        return true;
    }
    for (const auto& alt : get_alternate_fingerings(note)) {
        if (same_fingering(valves, alt)) {
            return true;
        }
    }
    return false;
}

std::string TrumpetModel::fingering_to_string(const Fingering& valves) const
{
    if (valves.empty()) {
        return "aperto";
    }
    Fingering sorted = valves;
    std::sort(sorted.begin(), sorted.end());
    std::string result;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (i > 0) {
            result += "+";
        }
        result += std::to_string(sorted[i]);
    }
    return result;
}

std::string TrumpetModel::note_to_display(const std::string& note, bool use_english) const
{
    if (use_english) {
        return note;
    }
    if (note.empty()) {
        return note;
    }

    // Italian note names for the natural letters.
    const std::map<char, std::string> italian_map = {
        {'C', "Do"}, {'D', "Re"}, {'E', "Mi"}, {'F', "Fa"},
        {'G', "Sol"}, {'A', "La"}, {'B', "Si"},
    };

    auto it = italian_map.find(note[0]);
    if (it == italian_map.end()) {
        return note;
    }
    // Preserve the rest (e.g. "#4" in "C#4" → "Do#4").
    return it->second + note.substr(1);
}

} // namespace trumpet
