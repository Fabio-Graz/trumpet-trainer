"""
Controller principale dell'applicazione
"""
from typing import Optional, Tuple
from src.models.trumpet_model import TrumpetModel
from src.models.exercise_model import ExerciseModel
from src.utils.config import Config
from src.utils.i18n.translator import Translator
from src.utils.i18n.translation_manager import TranslationManager
from src.utils.logger import info, debug, error # AGGIUNTO


class MainController:
    """Controller che coordina modelli e viste"""

    def __init__(self):
        self.config = Config()  # PRIMA crea config

        # Carica impostazioni i18n
        self.language = self.config.get('language', 'it')
        self.use_english_notation = self.config.get('use_english_notation', False)
        info(f"Controller inizializzato - Lingua: {self.language}, Notazione inglese: {self.use_english_notation}")

        # Crea il traduttore
        self.translator = Translator(self.config)

        # Crea il translation manager
        self.translation_manager = TranslationManager(self.translator)

        # Crea trumpet_model
        self.trumpet_model = TrumpetModel()

        # Carica lo storico salvato
        saved_history = self.config.load_exercise_history()

        self.exercise_model = ExerciseModel(self.trumpet_model, saved_history)

        # Range note configurato
        self.note_range_min = self.config.get('note_range_min', 'C4')
        self.note_range_max = self.config.get('note_range_max', 'C6')
        self.include_accidentals = self.config.get('include_accidentals', False)
        self.note_display_mode = self.config.get('note_display_mode', 'both')
        self.auto_start = self.config.get('auto_start', True)

    def update_settings(self, new_settings):
        """Aggiorna le impostazioni (per i18n)"""
        if 'language' in new_settings:
            new_language = new_settings['language']
            self.language = new_language

            # Usa il translation manager per cambiare lingua
            self.translation_manager.change_language(new_language)

            # Aggiorna anche il traduttore direttamente (per compatibilità)
            self.translator.set_language(new_language)

        if 'use_english_notation' in new_settings:
            self.use_english_notation = new_settings['use_english_notation']

        if 'allow_alternate_fingerings' in new_settings:
            self.allow_alternate_fingerings = new_settings['allow_alternate_fingerings']

        if 'input_mode' in new_settings:
            self.input_mode = new_settings['input_mode']

        if 'note_range_min' in new_settings:
            self.note_range_min = new_settings['note_range_min']

        if 'note_range_max' in new_settings:
            self.note_range_max = new_settings['note_range_max']

        if 'include_accidentals' in new_settings:
            self.include_accidentals = new_settings['include_accidentals']

        if 'note_display_mode' in new_settings:
            self.note_display_mode = new_settings['note_display_mode']

        if 'auto_start' in new_settings:
            self.auto_start = new_settings['auto_start']

    def get_allowed_notes(self) -> list:
        """Restituisce le note consentite in base al range configurato"""
        return self.trumpet_model.get_notes_in_range(
            self.note_range_min, self.note_range_max,
            include_accidentals=self.include_accidentals
        )

    def start_exercise(self, length: int = 10) -> list:
        allowed = self.get_allowed_notes()
        sequence = self.exercise_model.generate_exercise(length, allowed)
        debug(f"Esercizio avviato - Lunghezza: {length}, Sequenza: {sequence}")
        return sequence

    def continue_exercise(self, length: int = 10) -> list:
        """Continua con una nuova sequenza mantenendo le statistiche della sessione"""
        allowed = self.get_allowed_notes()
        sequence = self.exercise_model.continue_exercise(length, allowed)
        debug(f"Esercizio continuato - Nuova sequenza: {sequence}")
        return sequence

    def get_session_stats(self):
        """Ottiene le statistiche della sessione corrente"""
        return self.exercise_model.get_session_stats()

    def get_current_note(self) -> Optional[str]:
        """Ottiene la nota corrente (formato interno, es. 'C4')"""
        return self.exercise_model.get_current_note()

    def get_current_note_display(self) -> Optional[str]:
        """Ottiene la nota corrente in formato di visualizzazione"""
        note = self.exercise_model.get_current_note()
        if note is None:
            return None
        return self.trumpet_model.note_to_display(note, self.use_english_notation)

    def get_current_fingering(self) -> Optional[Tuple[int, ...]]:
        """Ottiene la diteggiatura corretta per la nota corrente"""
        return self.exercise_model.get_current_fingering()

    def get_current_fingering_display(self) -> Optional[str]:
        """Ottiene la diteggiatura corrente in formato stringa"""
        fingering = self.exercise_model.get_current_fingering()
        if fingering is None:
            return None
        return self.trumpet_model.fingering_to_string(fingering)

    def check_answer(self, valves: Tuple[int, ...]) -> tuple:
        """Verifica se la diteggiatura è corretta per la nota corrente"""
        return self.exercise_model.check_answer(valves)
    
    def is_exercise_complete(self) -> bool:
        """Verifica se l'esercizio è completo"""
        return self.exercise_model.is_complete()
    
    def get_progress(self) -> float:
        """Ottiene il progresso (0-1)"""
        return self.exercise_model.get_progress()
    
    def get_score_percentage(self) -> float:
        """Ottiene la percentuale di risposte corrette"""
        return self.exercise_model.get_score_percentage()
    
    def get_score(self) -> tuple:
        """Ottiene il punteggio corrente"""
        return self.exercise_model.score, self.exercise_model.total_attempts
    
    def finish_exercise(self):
        """Termina l'esercizio e salva i risultati"""
        result = self.exercise_model.finish_exercise("trumpet")
        info(f"Esercizio completato - Punteggio: {result.score}/{result.total} ({result.percentage:.1f}%)")
        self.config.update_recent_exercise(
            "trumpet",
            result.percentage
        )
        # Salva tutto lo storico aggiornato
        self.config.save_exercise_history(self.exercise_model.results_history)
        return result
    
    def reset_exercise(self):
        """Resetta l'esercizio corrente"""
        self.exercise_model = ExerciseModel(self.trumpet_model)
    
    def get_exercise_sequence(self) -> list:
        """Ottiene la sequenza completa dell'esercizio"""
        return self.exercise_model.get_exercise_sequence()
    
    def get_exercise_length(self) -> int:
        """Ottiene la lunghezza dell'esercizio corrente"""
        return self.exercise_model.get_exercise_length()
    
    def get_answers(self) -> list:
        """Ottiene la lista delle risposte"""
        return self.exercise_model.get_answers()
    
    def get_current_position(self) -> int:
        """Ottiene la posizione corrente nell'esercizio"""
        return self.exercise_model.current_position
    
    def get_exercise_history(self) -> list:
        """Ottiene la cronologia degli esercizi"""
        return self.exercise_model.results_history
    
    def clear_exercise_history(self):
        self.exercise_model.results_history.clear()
        # Salva lo storico vuoto nella configurazione
        self.config.save_exercise_history([])
        info("Storico degli esercizi cancellato")

    def tr(self, key: str, default: str = None) -> str:
        """Traduce una chiave usando il sistema i18n"""
        return self.translator.tr(key, default)

