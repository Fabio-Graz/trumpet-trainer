#pragma once

#include <string>

namespace trumpet {

/// Represents a musical note with an octave.
///
/// Port of `src/models/note.py`. The internal representation uses the
/// Italian note names ("Do", "Re", "Mi", ...) with an optional '#' suffix
/// for sharps, matching the Python version.
class Note {
public:
    Note(std::string name, int octave, bool is_black = false);

    /// Full name including octave, e.g. "Do4", "Do#4".
    std::string full_name() const;

    /// MIDI note number (0-127). Middle C (Do4) = 60.
    int midi_number() const;

    /// Construct from a MIDI note number.
    static Note from_midi(int midi_number);

    /// Construct from name and octave.
    static Note from_name(const std::string& name, int octave);

    const std::string& name() const { return name_; }
    int octave() const { return octave_; }
    bool is_black() const { return is_black_; }

    bool operator==(const Note& other) const = default;

private:
    std::string name_;
    int octave_;
    bool is_black_;
};

} // namespace trumpet
