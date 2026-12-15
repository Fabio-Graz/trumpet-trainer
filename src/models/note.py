"""
Modello per rappresentare una nota musicale
"""
from dataclasses import dataclass
from typing import Optional


@dataclass
class Note:
    """Rappresenta una nota musicale con ottava"""
    name: str  # "Do", "Re", "Mi", etc.
    octave: int  # 0-8
    is_black: bool = False
    frequency: float = 0.0  # Hz in caso vogliamo aggiungere suoni

    @property
    def full_name(self) -> str:
        """Restituisce il nome completo con ottava"""
        return f"{self.name}{self.octave}"

    @property
    def midi_number(self) -> int:
        """Restituisce il numero MIDI (0-127)"""
        # Do4 = 60, Do#4 = 61, etc.
        note_names = ['Do', 'Do#', 'Re', 'Re#', 'Mi', 'Fa', 'Fa#', 'Sol', 'Sol#', 'La', 'La#', 'Si']
        note_index = note_names.index(self.name)
        return 12 * (self.octave + 1) + note_index

    @classmethod
    def from_midi(cls, midi_number: int) -> 'Note':
        """Crea una Note da un numero MIDI"""
        note_names = ['Do', 'Do#', 'Re', 'Re#', 'Mi', 'Fa', 'Fa#', 'Sol', 'Sol#', 'La', 'La#', 'Si']
        octave = (midi_number // 12) - 1
        note_index = midi_number % 12
        name = note_names[note_index]
        is_black = '#' in name
        return cls(name=name, octave=octave, is_black=is_black)

    @classmethod
    def from_name(cls, name: str, octave: int) -> 'Note':
        """Crea una Note da nome e ottava"""
        is_black = '#' in name
        return cls(name=name, octave=octave, is_black=is_black)

    def __str__(self) -> str:
        return self.full_name