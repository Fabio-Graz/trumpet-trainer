"""
Conversione tra notazioni musicali
"""

class NoteNotation:
    """Gestisce diverse notazioni per le note"""
    
    # Mappatura completa note italiane -> inglesi
    ITALIAN_TO_ENGLISH = {
        "Do": "C", "Do♯": "C♯", "Reb": "Db",
        "Re": "D", "Re♯": "D♯", "Mib": "Eb",
        "Mi": "E", "Fab": "Fb",  # Mi = E, Fab raro
        "Fa": "F", "Fa♯": "F♯", "Solb": "Gb",
        "Sol": "G", "Sol♯": "G♯", "Lab": "Ab",
        "La": "A", "La♯": "A♯", "Sib": "Bb",
        "Si": "B", "Dob": "Cb",  # Si = B, Dob raro
    }
    
    # Mappatura inversa
    ENGLISH_TO_ITALIAN = {v: k for k, v in ITALIAN_TO_ENGLISH.items()}
    
    @classmethod
    def to_english(cls, note: str) -> str:
        """Converte nota italiana in inglese"""
        # Gestisci note con alterazioni (♯, ♭, b, #)
        note_clean = note.replace('#', '♯').replace('b', '♭')
        return cls.ITALIAN_TO_ENGLISH.get(note_clean, note)
    
    @classmethod
    def to_italian(cls, note: str) -> str:
        """Converte nota inglese in italiana"""
        note_clean = note.replace('#', '♯').replace('b', '♭')
        return cls.ENGLISH_TO_ITALIAN.get(note_clean, note)
    
    @classmethod
    def convert_scale_name(cls, scale_name: str, to_english: bool) -> str:
        """Converte il nome di una scala tra notazioni"""
        if to_english:
            # Italiana -> Inglese: "Do maggiore" -> "C major"
            for it_note, en_note in cls.ITALIAN_TO_ENGLISH.items():
                if scale_name.startswith(it_note):
                    # Mantieni il tipo di scala (maggiore/minore)
                    scale_type = scale_name[len(it_note):].strip()
                    # Traduci il tipo se necessario
                    scale_type_en = scale_type.replace("maggiore", "major").replace("minore", "minor")
                    return f"{en_note} {scale_type_en}"
        else:
            # Inglese -> Italiana: "C major" -> "Do maggiore"
            for en_note, it_note in cls.ENGLISH_TO_ITALIAN.items():
                if scale_name.startswith(en_note):
                    scale_type = scale_name[len(en_note):].strip()
                    scale_type_it = scale_type.replace("major", "maggiore").replace("minor", "minore")
                    return f"{it_note} {scale_type_it}"
        
        return scale_name