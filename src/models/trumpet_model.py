"""
Modello per la gestione delle diteggiature della tromba
"""
from typing import Dict, List, Optional, Tuple


# Nota -> diteggiatura (insieme di valvole premute, 1-3)
# 0 = nessuna valvola, (1,2,3) = valvole premute
# Range: C4 (Do centrale) a C6 (Do acuto) — range tipico di una tromba in Sib
# Le note alterate usano la notazione con diesis (C#, D#, F#, G#, A#).
TRUMPET_FINGERINGS: Dict[str, Tuple[int, ...]] = {
    # Ottava bassa (C4 - B4)
    "C4": (),
    "C#4": (1, 2, 3),
    "D4": (1, 3),
    "D#4": (2, 3),
    "E4": (1, 2),
    "F4": (1,),
    "F#4": (2,),
    "G4": (),
    "G#4": (2, 3),
    "A4": (1, 2),
    "A#4": (1,),
    "B4": (2,),
    # Ottava media (C5 - B5)
    "C5": (),
    "C#5": (1, 2, 3),
    "D5": (1, 3),
    "D#5": (2, 3),
    "E5": (1, 2),
    "F5": (1,),
    "F#5": (2,),
    "G5": (),
    "G#5": (2, 3),
    "A5": (1, 2),
    "A#5": (1,),
    "B5": (2,),
    # Ottava alta (C6)
    "C6": (),
}

# Note naturali (senza alterazioni)
NATURAL_NOTES = {"C", "D", "E", "F", "G", "A", "B"}

# Diteggiature alternative (opzionali, per note che ne hanno più di una)
TRUMPET_ALTERNATE_FINGERINGS: Dict[str, List[Tuple[int, ...]]] = {
    "E4": [(3,)],
    "E5": [(3,)],
    "A4": [(3,)],
    "A5": [(3,)],
    "B4": [(1, 2, 3)],
    "B5": [(1, 2, 3)],
}


class TrumpetModel:
    """Modello per la logica delle diteggiature della tromba"""

    def __init__(self):
        self.fingerings = TRUMPET_FINGERINGS
        self.alternates = TRUMPET_ALTERNATE_FINGERINGS

    def get_all_notes(self) -> List[str]:
        """Restituisce tutte le note disponibili"""
        return list(self.fingerings.keys())

    def is_natural(self, note: str) -> bool:
        """Restituisce True se la nota è naturale (senza diesis/bemolle)"""
        if not note:
            return False
        return note[0] in NATURAL_NOTES and '#' not in note and 'b' not in note

    def get_notes_in_range(self, min_note: Optional[str] = None, max_note: Optional[str] = None,
                           include_accidentals: bool = True) -> List[str]:
        """Restituisce le note comprese tra min_note e max_note (incluse).

        Se min_note o max_note sono None o non validi, il limite corrispondente
        viene ignorato. L'ordine è quello di TRUMPET_FINGERINGS (dal grave all'acuto).

        Args:
            min_note: Nota minima (es. 'C4')
            max_note: Nota massima (es. 'C6')
            include_accidentals: Se False, esclude le note alterate (diesis/bemolle)
        """
        all_notes = self.get_all_notes()
        if not all_notes:
            return []

        # Trova gli indici di min e max; se non trovati, ignora il limite
        start_idx = 0
        end_idx = len(all_notes) - 1

        if min_note in all_notes:
            start_idx = all_notes.index(min_note)
        if max_note in all_notes:
            end_idx = all_notes.index(max_note)

        # Se l'ordine è invertito, inverti i limiti
        if start_idx > end_idx:
            start_idx, end_idx = end_idx, start_idx

        notes = all_notes[start_idx:end_idx + 1]

        if not include_accidentals:
            notes = [n for n in notes if self.is_natural(n)]

        return notes

    def get_fingering(self, note: str) -> Optional[Tuple[int, ...]]:
        """Restituisce la diteggiatura primaria per una nota"""
        return self.fingerings.get(note)

    def get_alternate_fingerings(self, note: str) -> List[Tuple[int, ...]]:
        """Restituisce le diteggiature alternative per una nota"""
        return self.alternates.get(note, [])

    def is_correct_fingering(self, note: str, valves: Tuple[int, ...]) -> bool:
        """Verifica se la combinazione di valvole è corretta per la nota"""
        primary = self.get_fingering(note)
        if primary is None:
            return False
        if set(valves) == set(primary):
            return True
        for alt in self.get_alternate_fingerings(note):
            if set(valves) == set(alt):
                return True
        return False

    def fingering_to_string(self, valves: Tuple[int, ...]) -> str:
        """Converte una diteggiatura in stringa leggibile (es. '1+3' o 'aperto')"""
        if not valves:
            return "aperto"
        return "+".join(str(v) for v in sorted(valves))

    def note_to_display(self, note: str, use_english: bool = False) -> str:
        """Converte una nota (es. 'C4', 'C#4') in formato di visualizzazione"""
        if use_english:
            return note
        # Conversione a notazione italiana
        italian_map = {
            "C": "Do", "D": "Re", "E": "Mi", "F": "Fa",
            "G": "Sol", "A": "La", "B": "Si",
        }
        if len(note) >= 2 and note[0] in italian_map:
            # Gestisci eventuale diesis: 'C#4' -> 'Do#4'
            rest = note[1:]
            return italian_map[note[0]] + rest
        return note
