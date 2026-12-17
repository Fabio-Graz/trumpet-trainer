#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace trumpet {

/// A valve combination, e.g. {1, 3} for valves 1 and 3 pressed.
/// Empty vector means "open" (no valves pressed).
using Fingering = std::vector<int>;

/// Port of `src/models/trumpet_model.py`.
///
/// Authoritative source of note-to-fingering mappings for the trumpet.
/// Notes are identified by strings like "C4", "C#4", "G5" (English notation
/// with octave). The internal range is C4 (middle C) to C6.
class TrumpetModel {
public:
    TrumpetModel();

    /// All available notes, ordered from lowest to highest.
    std::vector<std::string> get_all_notes() const;

    /// True if the note is natural (no sharp/flat).
    bool is_natural(const std::string& note) const;

    /// Notes within [min_note, max_note] (inclusive), optionally excluding
    /// accidentals. If min_note or max_note is empty or not found, that
    /// bound is ignored. Order is low → high.
    std::vector<std::string> get_notes_in_range(
        const std::string& min_note,
        const std::string& max_note,
        bool include_accidentals = true) const;

    /// Primary fingering for a note, or std::nullopt if unknown.
    std::optional<Fingering> get_fingering(const std::string& note) const;

    /// Alternate fingerings for a note (may be empty).
    std::vector<Fingering> get_alternate_fingerings(const std::string& note) const;

    /// True if `valves` matches the primary or any alternate fingering.
    /// Order of valves does not matter.
    bool is_correct_fingering(const std::string& note, const Fingering& valves) const;

    /// Format a fingering for display: "1+3", "2", or "aperto" (open).
    std::string fingering_to_string(const Fingering& valves) const;

    /// Convert a note to display notation. If use_english is false, converts
    /// "C4" → "Do4", "C#4" → "Do#4", etc.
    std::string note_to_display(const std::string& note, bool use_english = false) const;

private:
    /// Ordered list of all notes (low → high). Preserves the Python dict order.
    std::vector<std::string> note_order_;

    /// Primary fingering per note.
    std::map<std::string, Fingering> fingerings_;

    /// Alternate fingerings per note.
    std::map<std::string, std::vector<Fingering>> alternates_;
};

} // namespace trumpet
