"""
Package per l'internazionalizzazione
"""
from .translator import Translator
from .note_notation import NoteNotation
from .translation_manager import TranslationManager  # AGGIUNTO

# Istanza globale del traduttore
_translator_instance = None
_translation_manager_instance = None

def get_translator():
    """Restituisce l'istanza globale del traduttore"""
    global _translator_instance
    if _translator_instance is None:
        _translator_instance = Translator()
    return _translator_instance

def get_translation_manager(translator=None):
    """Restituisce l'istanza globale del translation manager"""
    global _translation_manager_instance
    if _translation_manager_instance is None:
        if translator is None:
            translator = get_translator()
        _translation_manager_instance = TranslationManager(translator)
    return _translation_manager_instance

def tr(key, default=None):
    """Funzione helper per tradurre"""
    return get_translator().tr(key, default)