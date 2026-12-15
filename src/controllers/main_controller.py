"""
Controller principale dell'applicazione
"""
from typing import Optional
from src.models.music_model import MusicModel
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

        # Crea music_model con la notazione corretta
        self.music_model = MusicModel(use_english_notation=self.use_english_notation)

        # Carica lo storico salvato
        saved_history = self.config.load_exercise_history()

        self.exercise_model = ExerciseModel(self.music_model, saved_history)

        # Carica configurazioni salvate
        self.load_config()

    def load_config(self):
        """Carica le configurazioni dal file"""
        last_scale = self.config.get('last_scale', 'Do')

        # Gestisci il caso speciale: se il config salvato ha 'Fa#',
        # convertilo in 'Solb' per il display
        if last_scale == 'Fa#':
            last_scale = 'Solb'

        # Converti se necessario
        scale_internal = self.music_model.convert_scale_display_to_internal(last_scale)
        self.music_model.set_scale(scale_internal)

    def save_config(self):
        """Salva le configurazioni correnti"""
        # Salva sempre in notazione italiana internamente
        current_scale = self.music_model.scale  # Nome interno (italiano)

        # Se la scala è Fa#, salviamo Solb per compatibilità futura
        if current_scale == 'Fa#':
            current_scale = 'Solb'

        self.config.set('last_scale', current_scale)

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
            # Aggiorna music_model
            self.music_model.set_english_notation(self.use_english_notation)

    def get_all_scales_display(self) -> list:
        """Restituisce tutte le scale con nomi nella notazione corrente"""
        return self.music_model.get_all_scales()
    
    def get_scale_display_name(self, scale_name: str = None) -> str:
        """Restituisce il nome della scala nella notazione corrente"""
        if scale_name is None:
            return self.music_model.get_scale_display_name()
        
        # Gestisci il caso speciale Fa# -> Solb
        if scale_name == 'Fa#':
            scale_name = 'Solb'
        
        # Se scale_name è in italiano (per chiamate esterne), converti
        if self.use_english_notation:
            return self.music_model._convert_scale_to_english(scale_name)
        return scale_name

    def set_scale(self, scale_display: str) -> bool:
        """Imposta la scala corrente dal nome display"""
        # Gestisci il caso speciale: se l'utente seleziona Solb (display),
        # internamente usiamo Fa# (che è la stessa scala)

        # Converti dal nome display al nome interno
        scale_internal = self.music_model.convert_scale_display_to_internal(scale_display)

        success = self.music_model.set_scale(scale_internal)
        if success:
            info(f"Scala impostata: {scale_display}")
            self.save_config()
        else:
            error(f"Impossibile impostare scala: {scale_display}")
        return success
    
    def get_current_scale(self) -> str:
        """Restituisce la scala corrente in notazione display"""
        return self.music_model.get_scale_display_name()
    
    def get_scale_notes(self) -> list:
        """Restituisce le note della scala corrente"""
        return self.music_model.get_scale_notes()

    def start_exercise(self, length: int = 10) -> list:
        sequence = self.exercise_model.generate_exercise(length)
        debug(f"Esercizio avviato - Lunghezza: {length}, Sequenza: {sequence}")
        return sequence

    def continue_exercise(self, length: int = 10) -> list:
        """Continua con una nuova sequenza mantenendo le statistiche della sessione"""
        sequence = self.exercise_model.continue_exercise(length)
        debug(f"Esercizio continuato - Nuova sequenza: {sequence}")
        return sequence

    def get_session_stats(self):
        """Ottiene le statistiche della sessione corrente"""
        return self.exercise_model.get_session_stats()

    def get_current_degree(self) -> Optional[int]:
        """Ottiene il grado corrente"""
        return self.exercise_model.get_current_degree()
    
    def get_current_note(self) -> Optional[str]:
        """Ottiene la nota corretta per il grado corrente"""
        return self.exercise_model.get_current_note()
    
    def check_answer(self, note: str) -> tuple:
        """Verifica se la risposta è corretta"""
        # Se stiamo usando notazione inglese, converti la nota del piano widget
        # Il piano widget emette sempre note italiane ("Do", "Re", "Mi")
        if self.use_english_notation:
            # Converti la nota italiana in inglese per il confronto
            note_english = self.music_model._convert_note_to_english(note)
            return self.exercise_model.check_answer(note_english)
        else:
            return self.exercise_model.check_answer(note)
    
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
        result = self.exercise_model.finish_exercise(self.music_model.scale)
        info(f"Esercizio completato - Punteggio: {result.score}/{result.total} ({result.percentage:.1f}%)")
        self.config.update_recent_exercise(
            self.music_model.scale,
            result.percentage
        )
        # Salva tutto lo storico aggiornato
        self.config.save_exercise_history(self.exercise_model.results_history)
        return result
    
    def reset_exercise(self):
        """Resetta l'esercizio corrente"""
        self.exercise_model = ExerciseModel(self.music_model)
    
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

