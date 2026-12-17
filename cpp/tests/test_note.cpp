#include <gtest/gtest.h>

#include "models/note.hpp"

using trumpet::Note;

TEST(NoteTest, FullName)
{
    Note n("Do", 4);
    EXPECT_EQ(n.full_name(), "Do4");
}

TEST(NoteTest, MiddleCMidiNumber)
{
    // Middle C (Do4) is MIDI 60.
    Note n("Do", 4);
    EXPECT_EQ(n.midi_number(), 60);
}

TEST(NoteTest, SharpMidiNumber)
{
    Note n("Do#", 4);
    EXPECT_EQ(n.midi_number(), 61);
}

TEST(NoteTest, FromMidiMiddleC)
{
    Note n = Note::from_midi(60);
    EXPECT_EQ(n.name(), "Do");
    EXPECT_EQ(n.octave(), 4);
    EXPECT_FALSE(n.is_black());
    EXPECT_EQ(n.full_name(), "Do4");
}

TEST(NoteTest, FromMidiSharp)
{
    Note n = Note::from_midi(61);
    EXPECT_EQ(n.name(), "Do#");
    EXPECT_EQ(n.octave(), 4);
    EXPECT_TRUE(n.is_black());
}

TEST(NoteTest, FromMidiRoundTrip)
{
    for (int midi = 0; midi <= 127; ++midi) {
        Note n = Note::from_midi(midi);
        EXPECT_EQ(n.midi_number(), midi) << "Round-trip failed for MIDI " << midi;
    }
}

TEST(NoteTest, FromName)
{
    Note n = Note::from_name("Fa#", 5);
    EXPECT_EQ(n.name(), "Fa#");
    EXPECT_EQ(n.octave(), 5);
    EXPECT_TRUE(n.is_black());
}

TEST(NoteTest, Equality)
{
    EXPECT_EQ(Note("Do", 4), Note("Do", 4));
    EXPECT_NE(Note("Do", 4), Note("Do", 5));
    EXPECT_NE(Note("Do", 4), Note("Re", 4));
}

TEST(NoteTest, InvalidMidiThrows)
{
    EXPECT_THROW(Note::from_midi(-1), std::out_of_range);
    EXPECT_THROW(Note::from_midi(128), std::out_of_range);
}

TEST(NoteTest, UnknownNameThrows)
{
    Note n("Xyz", 4);
    EXPECT_THROW(n.midi_number(), std::invalid_argument);
}
