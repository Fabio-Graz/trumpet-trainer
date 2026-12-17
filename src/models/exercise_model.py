"""
Modello per la gestione degli esercizi di diteggiatura della tromba
"""
import random
from typing import List, Tuple, Optional
from dataclasses import dataclass
from datetime import datetime
from src.models.trumpet_model import TrumpetModel


@dataclass
class ExerciseResult:
    score: int
    total: int
    percentage: float
    duration: float  # in secondi
    timestamp: datetime
    scale: str  # (legacy) — per compatibilità con storico salvato
    sequence: List[str]  # Sequenza di note (es. ['C4', 'E4', ...])
    answers: List[Optional[bool]]  # Risposte (True=corretto, False=sbagliato)
    reaction_times: List[Optional[float]] = None  # Tempo di reazione per nota (secondi)


class ExerciseModel:
    def __init__(self, trumpet_model: TrumpetModel, initial_history=None):
        self.trumpet_model = trumpet_model
        self.current_exercise: List[str] = []
        self.current_position: int = 0
        self.score: int = 0
        self.total_attempts: int = 0
        self.start_time: Optional[datetime] = None
        self.results_history: List[ExerciseResult] = initial_history or []
        self.answers: List[Optional[bool]] = []  # True=corretto, False=sbagliato, None=non risposto
        self.reaction_times: List[Optional[float]] = []  # Tempo di reazione per nota (secondi)
        self._note_start_time: Optional[datetime] = None  # Momento in cui la nota corrente è stata mostrata

    def generate_exercise(self, length: int = 10, allowed_notes: Optional[List[str]] = None) -> list:
        """Genera una sequenza casuale di note senza ripetizioni consecutive

        Args:
            length: Lunghezza della sequenza
            allowed_notes: Lista opzionale di note consentite. Se None, usa tutte le note.
        """
        self.exercise_length = length
        self.current_exercise = []

        all_notes = allowed_notes if allowed_notes else self.trumpet_model.get_all_notes()
        if not all_notes:
            return []

        # Genera la prima nota casualmente
        last_note = random.choice(all_notes)
        self.current_exercise.append(last_note)

        # Genera le note successive evitando ripetizioni consecutive
        for _ in range(length - 1):
            possible_notes = [n for n in all_notes if n != last_note]
            next_note = random.choice(possible_notes)
            self.current_exercise.append(next_note)
            last_note = next_note

        # Resetta lo stato dell'esercizio
        self.current_position = 0
        self.score = 0
        self.total_attempts = 0
        self.start_time = datetime.now()
        self.answers = [None] * length
        self.reaction_times = [None] * length
        self._note_start_time = datetime.now()

        return self.current_exercise.copy()

    def continue_exercise(self, length: int = 10, allowed_notes: Optional[List[str]] = None) -> list:
        """
        Genera una nuova sequenza mantenendo le statistiche della sessione

        Args:
            length: Lunghezza della nuova sequenza
            allowed_notes: Lista opzionale di note consentite

        Returns:
            Lista con la nuova sequenza di note
        """
        # Salva il risultato dell'esercizio corrente se c'è
        if self.current_exercise and self.start_time:
            result = ExerciseResult(
                score=self.score,
                total=self.total_attempts,
                percentage=self.get_score_percentage(),
                duration=(datetime.now() - self.start_time).total_seconds(),
                timestamp=datetime.now(),
                scale="trumpet",  # legacy field
                sequence=self.current_exercise.copy(),
                answers=self.answers.copy(),
                reaction_times=self.reaction_times.copy()
            )
            self.results_history.append(result)

        # Genera nuova sequenza
        return self.generate_exercise(length, allowed_notes)

    def get_current_note(self) -> Optional[str]:
        """Ottiene la nota corrente"""
        if self.current_position < len(self.current_exercise):
            return self.current_exercise[self.current_position]
        return None

    def get_current_fingering(self) -> Optional[Tuple[int, ...]]:
        """Ottiene la diteggiatura corretta per la nota corrente"""
        note = self.get_current_note()
        if note:
            return self.trumpet_model.get_fingering(note)
        return None

    def check_answer(self, valves: Tuple[int, ...]) -> Tuple[bool, Optional[str]]:
        """Verifica se la diteggiatura è corretta per la nota corrente"""
        correct_note = self.get_current_note()
        self.total_attempts += 1

        if correct_note is None:
            return False, None

        # Registra il tempo di reazione per questa nota
        if self._note_start_time is not None:
            reaction = (datetime.now() - self._note_start_time).total_seconds()
            if self.current_position < len(self.reaction_times):
                self.reaction_times[self.current_position] = reaction

        if self.trumpet_model.is_correct_fingering(correct_note, valves):
            self.score += 1
            self.answers[self.current_position] = True
            self.current_position += 1
            self._note_start_time = datetime.now()  # Reset per la prossima nota
            return True, correct_note
        else:
            self.answers[self.current_position] = False
            self.current_position += 1
            self._note_start_time = datetime.now()  # Reset per la prossima nota
            return False, correct_note

    def is_complete(self) -> bool:
        """Verifica se l'esercizio è completo"""
        return self.current_position >= len(self.current_exercise)

    def get_progress(self) -> float:
        """Ottiene il progresso (0-1)"""
        if not self.current_exercise:
            return 0.0
        return self.current_position / len(self.current_exercise)

    def get_score_percentage(self) -> float:
        """Ottiene la percentuale di risposte corrette"""
        if self.total_attempts == 0:
            return 0.0
        return (self.score / self.total_attempts) * 100

    def finish_exercise(self, scale: str = "trumpet") -> ExerciseResult:
        """Termina l'esercizio e restituisce il risultato"""
        if self.start_time:
            duration = (datetime.now() - self.start_time).total_seconds()
        else:
            duration = 0.0

        result = ExerciseResult(
            score=self.score,
            total=self.total_attempts,
            percentage=self.get_score_percentage(),
            duration=duration,
            timestamp=datetime.now(),
            scale=scale,
            sequence=self.current_exercise.copy(),
            answers=self.answers.copy(),
            reaction_times=self.reaction_times.copy()
        )

        self.results_history.append(result)
        return result

    def get_exercise_length(self) -> int:
        """Ottiene la lunghezza dell'esercizio corrente"""
        return len(self.current_exercise)

    def get_exercise_sequence(self) -> List[int]:
        """Ottiene la sequenza completa dell'esercizio"""
        return self.current_exercise.copy()

    def get_answers(self) -> List[Optional[bool]]:
        """Ottiene la lista delle risposte"""
        return self.answers.copy()

    def get_reaction_stats_by_note(self) -> dict:
        """Aggrega i tempi di reazione per nota su tutto lo storico.

        Returns:
            Dizionario {note: {'count': int, 'total': float, 'average': float}}
            Solo per le note che hanno almeno una reazione registrata.
        """
        stats: dict = {}
        for result in self.results_history:
            if not result.reaction_times:
                continue
            for i, note in enumerate(result.sequence):
                if i >= len(result.reaction_times):
                    continue
                rt = result.reaction_times[i]
                if rt is None:
                    continue
                if note not in stats:
                    stats[note] = {'count': 0, 'total': 0.0, 'average': 0.0}
                stats[note]['count'] += 1
                stats[note]['total'] += rt
        for note, s in stats.items():
            s['average'] = s['total'] / s['count'] if s['count'] > 0 else 0.0
        return stats

    def get_session_stats(self) -> dict:
        """
        Ottiene le statistiche di tutta la sessione corrente

        Returns:
            Dizionario con le statistiche aggregate
        """
        if not self.results_history:
            return {
                'total_exercises': 0,
                'total_score': 0,
                'total_attempts': 0,
                'average_percentage': 0.0,
                'total_duration': 0.0
            }

        total_score = sum(r.score for r in self.results_history)
        total_attempts = sum(r.total for r in self.results_history)
        total_duration = sum(r.duration for r in self.results_history)

        return {
            'total_exercises': len(self.results_history),
            'total_score': total_score,
            'total_attempts': total_attempts,
            'average_percentage': (total_score / total_attempts * 100) if total_attempts > 0 else 0.0,
            'total_duration': total_duration
        }
