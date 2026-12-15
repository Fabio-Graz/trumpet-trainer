import json
import os
from pathlib import Path
from typing import Dict, Any

class Translator:
    """Gestore delle traduzioni per Scale Trainer"""
    
    def __init__(self, config=None):
        # Percorso delle traduzioni
        self.locales_dir = Path(__file__).parent / "locales"
        self.locales_dir.mkdir(exist_ok=True)
        
        self.current_lang = "it"  # Default
        self.translations: Dict[str, Dict[str, Any]] = {}
        self.config = config
        
        self.load_all()
        
        # Carica lingua da config se disponibile
        if config and hasattr(config, 'get'):
            lang = config.get('language', 'it')
            self.set_language(lang)
    
    def load_all(self):
        """Carica tutte le traduzioni disponibili"""
        for file in self.locales_dir.glob("*.json"):
            lang = file.stem
            try:
                with open(file, 'r', encoding='utf-8') as f:
                    self.translations[lang] = json.load(f)
            except Exception as e:
                print(f"Errore caricamento traduzione {lang}: {e}")
    
    def set_language(self, language: str) -> bool:
        """Imposta la lingua corrente"""
        if language in self.translations:
            self.current_lang = language
            # Salva in config se disponibile
            if self.config and hasattr(self.config, 'set'):
                self.config.set('language', language)
            return True
        return False
    
    def get_available_languages(self) -> Dict[str, str]:
        """Restituisce le lingue disponibili con nomi nativi"""
        return {
            "it": "Italiano",
            "en": "English",
            "ru": "Русский"
        }
    
    def tr(self, key: str, default: str = None) -> str:
        """Traduce una chiave (es: 'app.title' -> 'Scale Trainer')"""
        try:
            keys = key.split('.')
            value = self.translations.get(self.current_lang, {})
            
            for k in keys:
                if isinstance(value, dict):
                    value = value.get(k, {})
                else:
                    break
            
            if isinstance(value, dict) or value == {}:
                return default or f"[{key}]"
            return str(value)
        except:
            return default or f"[{key}]"
    
    def get_scale_display_name(self, scale_id: str, use_english_notation: bool = False) -> str:
        """Ottiene il nome della scala tradotto"""
        # Prima cerca nella traduzione
        translated = self.tr(f"scales.{scale_id}", None)
        if translated and translated != f"[scales.{scale_id}]":
            return translated
        
        # Fallback: usa la logica esistente da music_model
        from src.models.music_model import MusicModel
        model = MusicModel()
        scale_info = model.get_scale_info(scale_id)
        
        if scale_info:
            name = scale_info.get('name', scale_id)
            if use_english_notation:
                # Converti in notazione inglese se necessario
                from .note_notation import NoteNotation
                return NoteNotation.convert_scale_name(name, to_english=True)
            return name
        
        return scale_id