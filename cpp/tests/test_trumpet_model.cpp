#include <gtest/gtest.h>

#include "models/trumpet_model.hpp"

using trumpet::Fingering;
using trumpet::TrumpetModel;

TEST(TrumpetModelTest, AllNotesCount)
{
    TrumpetModel m;
    // 12 notes in C4-B4, 12 in C5-B5, 1 in C6 = 25 total.
    EXPECT_EQ(m.get_all_notes().size(), 25u);
}

TEST(TrumpetModelTest, AllNotesOrderedLowToHigh)
{
    TrumpetModel m;
    auto notes = m.get_all_notes();
    EXPECT_EQ(notes.front(), "C4");
    EXPECT_EQ(notes.back(), "C6");
}

TEST(TrumpetModelTest, PrimaryFingeringMiddleC)
{
    TrumpetModel m;
    auto f = m.get_fingering("C4");
    ASSERT_TRUE(f.has_value());
    EXPECT_TRUE(f->empty());  // C4 is open
}

TEST(TrumpetModelTest, PrimaryFingeringD4)
{
    TrumpetModel m;
    auto f = m.get_fingering("D4");
    ASSERT_TRUE(f.has_value());
    EXPECT_EQ(*f, (Fingering{1, 3}));
}

TEST(TrumpetModelTest, UnknownNoteHasNoFingering)
{
    TrumpetModel m;
    EXPECT_FALSE(m.get_fingering("Z9").has_value());
}

TEST(TrumpetModelTest, IsCorrectFingeringPrimary)
{
    TrumpetModel m;
    EXPECT_TRUE(m.is_correct_fingering("D4", {1, 3}));
    EXPECT_TRUE(m.is_correct_fingering("D4", {3, 1}));  // order-independent
    EXPECT_FALSE(m.is_correct_fingering("D4", {1}));
}

TEST(TrumpetModelTest, IsCorrectFingeringAlternate)
{
    TrumpetModel m;
    // E4 primary is {1,2}, alternate is {3}.
    EXPECT_TRUE(m.is_correct_fingering("E4", {1, 2}));
    EXPECT_TRUE(m.is_correct_fingering("E4", {3}));
    EXPECT_FALSE(m.is_correct_fingering("E4", {1}));
}

TEST(TrumpetModelTest, IsCorrectFingeringOpen)
{
    TrumpetModel m;
    EXPECT_TRUE(m.is_correct_fingering("C4", {}));
    EXPECT_TRUE(m.is_correct_fingering("G4", {}));
    EXPECT_FALSE(m.is_correct_fingering("C4", {1}));
}

TEST(TrumpetModelTest, IsCorrectFingeringUnknownNote)
{
    TrumpetModel m;
    EXPECT_FALSE(m.is_correct_fingering("Z9", {}));
}

TEST(TrumpetModelTest, FingeringToString)
{
    TrumpetModel m;
    EXPECT_EQ(m.fingering_to_string({}), "aperto");
    EXPECT_EQ(m.fingering_to_string({1}), "1");
    EXPECT_EQ(m.fingering_to_string({1, 3}), "1+3");
    EXPECT_EQ(m.fingering_to_string({3, 1}), "1+3");  // sorted
    EXPECT_EQ(m.fingering_to_string({1, 2, 3}), "1+2+3");
}

TEST(TrumpetModelTest, NoteToDisplayItalian)
{
    TrumpetModel m;
    EXPECT_EQ(m.note_to_display("C4", false), "Do4");
    EXPECT_EQ(m.note_to_display("C#4", false), "Do#4");
    EXPECT_EQ(m.note_to_display("G5", false), "Sol5");
    EXPECT_EQ(m.note_to_display("B4", false), "Si4");
}

TEST(TrumpetModelTest, NoteToDisplayEnglish)
{
    TrumpetModel m;
    EXPECT_EQ(m.note_to_display("C4", true), "C4");
    EXPECT_EQ(m.note_to_display("C#4", true), "C#4");
}

TEST(TrumpetModelTest, IsNatural)
{
    TrumpetModel m;
    EXPECT_TRUE(m.is_natural("C4"));
    EXPECT_TRUE(m.is_natural("G5"));
    EXPECT_FALSE(m.is_natural("C#4"));
    EXPECT_FALSE(m.is_natural(""));
}

TEST(TrumpetModelTest, NotesInRangeDefault)
{
    TrumpetModel m;
    auto notes = m.get_notes_in_range("C4", "C6", true);
    EXPECT_EQ(notes.size(), 25u);
    EXPECT_EQ(notes.front(), "C4");
    EXPECT_EQ(notes.back(), "C6");
}

TEST(TrumpetModelTest, NotesInRangeNarrow)
{
    TrumpetModel m;
    auto notes = m.get_notes_in_range("C4", "G4", true);
    // C4, C#4, D4, D#4, E4, F4, F#4, G4 = 8 notes
    EXPECT_EQ(notes.size(), 8u);
    EXPECT_EQ(notes.front(), "C4");
    EXPECT_EQ(notes.back(), "G4");
}

TEST(TrumpetModelTest, NotesInRangeNoAccidentals)
{
    TrumpetModel m;
    auto notes = m.get_notes_in_range("C4", "C5", false);
    // C4, D4, E4, F4, G4, A4, B4, C5 = 8 natural notes
    EXPECT_EQ(notes.size(), 8u);
    for (const auto& n : notes) {
        EXPECT_TRUE(m.is_natural(n)) << "Non-natural note in result: " << n;
    }
}

TEST(TrumpetModelTest, NotesInRangeReversedBounds)
{
    TrumpetModel m;
    // Reversed bounds should be swapped.
    auto notes = m.get_notes_in_range("G4", "C4", true);
    EXPECT_EQ(notes.front(), "C4");
    EXPECT_EQ(notes.back(), "G4");
}

TEST(TrumpetModelTest, NotesInRangeUnknownBoundsIgnored)
{
    TrumpetModel m;
    // Unknown min → start from beginning; unknown max → go to end.
    auto notes = m.get_notes_in_range("Z9", "Z9", true);
    EXPECT_EQ(notes.size(), 25u);
}

TEST(TrumpetModelTest, AlternateFingeringsForE4)
{
    TrumpetModel m;
    auto alts = m.get_alternate_fingerings("E4");
    ASSERT_EQ(alts.size(), 1u);
    EXPECT_EQ(alts[0], (Fingering{3}));
}

TEST(TrumpetModelTest, NoAlternatesForC4)
{
    TrumpetModel m;
    EXPECT_TRUE(m.get_alternate_fingerings("C4").empty());
}
