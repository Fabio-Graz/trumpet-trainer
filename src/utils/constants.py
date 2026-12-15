# Notazione italiana
ITALIAN_NOTES = ['Do', 'Re', 'Mi', 'Fa', 'Sol', 'La', 'Si']
ITALIAN_SHARPS = ['Do#', 'Re#', 'Fa#', 'Sol#', 'La#']

# Scale in notazione italiana (solo tonica)
SCALES_ITALIAN = {
    'Do': ['Do', 'Re', 'Mi', 'Fa', 'Sol', 'La', 'Si'],
    'Sol': ['Sol', 'La', 'Si', 'Do', 'Re', 'Mi', 'Fa#'],
    'Re': ['Re', 'Mi', 'Fa#', 'Sol', 'La', 'Si', 'Do#'],
    'La': ['La', 'Si', 'Do#', 'Re', 'Mi', 'Fa#', 'Sol#'],
    'Mi': ['Mi', 'Fa#', 'Sol#', 'La', 'Si', 'Do#', 'Re#'],
    'Si': ['Si', 'Do#', 'Re#', 'Mi', 'Fa#', 'Sol#', 'La#'],
    'Fa#': ['Fa#', 'Sol#', 'La#', 'Si', 'Do#', 'Re#', 'Mi#'],  # Manteniamo per compatibilità
    'Solb': ['Solb', 'Lab', 'Sib', 'Dob', 'Reb', 'Mib', 'Fa'],  # AGGIUNTA: Scala di Sol♭
    'Reb': ['Reb', 'Mib', 'Fa', 'Solb', 'Lab', 'Sib', 'Do'],
    'Lab': ['Lab', 'Sib', 'Do', 'Reb', 'Mib', 'Fa', 'Sol'],
    'Mib': ['Mib', 'Fa', 'Sol', 'Lab', 'Sib', 'Do', 'Re'],
    'Sib': ['Sib', 'Do', 'Re', 'Mib', 'Fa', 'Sol', 'La'],
    'Fa': ['Fa', 'Sol', 'La', 'Sib', 'Do', 'Re', 'Mi']
}

# Mappatura per i diesis e bemolle (display)
SHARP_MAP = {
    'Do#': 'Do♯',
    'Re#': 'Re♯', 
    'Fa#': 'Fa♯',
    'Sol#': 'Sol♯',
    'La#': 'La♯',
    'Si#': 'Si♯'
}

FLAT_MAP = {
    'Reb': 'Re♭',
    'Mib': 'Mi♭',
    'Fab': 'Fa♭',
    'Solb': 'Sol♭',
    'Lab': 'La♭',
    'Sib': 'Si♭',
    'Dob': 'Do♭'
}

# Mappatura note italiane -> inglesi
ITALIAN_TO_ENGLISH_NOTES = {
    'Do': 'C', 'Do#': 'C#', 'Reb': 'Db', 'Dob': 'Cb',
    'Re': 'D', 'Re#': 'D#', 'Mib': 'Eb',
    'Mi': 'E', 'Fab': 'Fb',
    'Fa': 'F', 'Fa#': 'F#', 'Solb': 'Gb',
    'Sol': 'G', 'Sol#': 'G#', 'Lab': 'Ab',
    'La': 'A', 'La#': 'A#', 'Sib': 'Bb',
    'Si': 'B', 'Si#': 'B#', 'Dob': 'Cb'
}

# Mappatura inversa inglese -> italiana
ENGLISH_TO_ITALIAN_NOTES = {v: k for k, v in ITALIAN_TO_ENGLISH_NOTES.items()}

# Mappatura scale (tonica) italiana -> inglese
ITALIAN_TO_ENGLISH_SCALES = {
    'Do': 'C',
    'Sol': 'G',
    'Re': 'D',
    'La': 'A',
    'Mi': 'E',
    'Si': 'B',
    'Fa#': 'F#',  # Per compatibilità
    'Solb': 'Gb',  # Scala di Sol♭ (preferita su Fa#)
    'Reb': 'Db',
    'Lab': 'Ab',
    'Mib': 'Eb',
    'Sib': 'Bb',
    'Fa': 'F'
}

# Mappatura inversa
ENGLISH_TO_ITALIAN_SCALES = {v: k for k, v in ITALIAN_TO_ENGLISH_SCALES.items()}

# Colori per la tastiera
WHITE_KEY_COLOR = '#FFFFFF'
BLACK_KEY_COLOR = '#000000'
ACTIVE_KEY_COLOR = '#FF6B6B'
CORRECT_KEY_COLOR = '#51CF66'
WRONG_KEY_COLOR = '#FF922B'
HOVER_WHITE_COLOR = '#F1F3F5'
HOVER_BLACK_COLOR = '#343A40'

# Configurazione esercizio
DEFAULT_EXERCISE_LENGTH = 10
MAX_EXERCISE_LENGTH = 20
MIN_EXERCISE_LENGTH = 2

# Lingue supportate
SUPPORTED_LANGUAGES = {
    'it': 'Italiano',
    'en': 'English',
    'ru': 'Русский'
}