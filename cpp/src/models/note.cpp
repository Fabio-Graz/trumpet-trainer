#include "models/note.hpp"

#include <array>
#include <stdexcept>

namespace trumpet {

namespace {

// Italian note names in chromatic order, matching the Python version.
constexpr std::array<const char*, 12> kNoteNames = {
    "Do", "Do#", "Re", "Re#", "Mi", "Fa",
    "Fa#", "Sol", "Sol#", "La", "La#", "Si"
};

int name_to_index(const std::string& name)
{
    for (std::size_t i = 0; i < kNoteNames.size(); ++i) {
        if (name == kNoteNames[i]) {
            return static_cast<int>(i);
        }
    }
    throw std::invalid_argument("Unknown note name: " + name);
}

} // namespace

Note::Note(std::string name, int octave, bool is_black)
    : name_(std::move(name))
    , octave_(octave)
    , is_black_(is_black)
{
}

std::string Note::full_name() const
{
    return name_ + std::to_string(octave_);
}

int Note::midi_number() const
{
    // Do4 = 60, Do#4 = 61, etc.
    return 12 * (octave_ + 1) + name_to_index(name_);
}

Note Note::from_midi(int midi_number)
{
    if (midi_number < 0 || midi_number > 127) {
        throw std::out_of_range("MIDI number out of range: " + std::to_string(midi_number));
    }
    const int octave = (midi_number / 12) - 1;
    const int index = midi_number % 12;
    const std::string name = kNoteNames[index];
    const bool is_black = name.find('#') != std::string::npos;
    return Note(name, octave, is_black);
}

Note Note::from_name(const std::string& name, int octave)
{
    const bool is_black = name.find('#') != std::string::npos;
    return Note(name, octave, is_black);
}

} // namespace trumpet
