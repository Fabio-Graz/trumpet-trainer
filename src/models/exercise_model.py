"""
Modello per la gestione degli esercizi
"""
import random
import time
from typing import List, Tuple, Optional
from dataclasses import dataclass
from datetime import datetime
from src.models.music_model import MusicModel


@dataclass
class ExerciseResult:
    score: int
    total: int
    percentage: float
    duration: float  # in secondi
    timestamp: datetime
    scale: str  # Scala usata
    sequence: List[int]  # Sequenza di gradi
    answers: List[Optional[bool]]  # Risposte (True=corretto, False=sbagliato)


class ExerciseModel:
    def __init__(self, music_model: MusicModel, initial_history=None):
        self.music_model = music_model
        self.current_exercise: List[int] = []
        self.current_position: int = 0
        self.score: int = 0
        self.total_attempts: int = 0
        self.start_time: Optional[datetime] = None
        self.results_history: List[ExerciseResult] = initial_history or []
        self.answers: List[Optional[bool]] = []  # True=corretto, False=sbagliato, None=non risposto

    def generate_exercise(self, length: int = 10) -> list:
        """Genera una sequenza casuale di gradi (1-7) senza ripetizioni consecutive"""
        self.exercise_length = length
        self.current_exercise = []

        # Genera il primo grado casualmente
        last_degree = random.randint(1, 7)
        self.current_exercise.append(last_degree)

        # Genera i gradi successivi evitando ripetizioni consecutive
        for _ in range(length - 1):
            # Crea una lista di gradi possibili (1-7) escludendo l'ultimo usato
            possible_degrees = [d for d in range(1, 8) if d != last_degree]

            # Scegli un grado casuale tra quelli possibili
            next_degree = random.choice(possible_degrees)
            self.current_exercise.append(next_degree)
            last_degree = next_degree

        # Resetta lo stato dell'esercizio
        self.current_position = 0
        self.score = 0
        self.total_attempts = 0
        self.start_time = datetime.now()  # USA datetime.now() invece di time.time()
        self.answers = [None] * length

        return self.current_exercise.copy()

    def continue_exercise(self, length: int = 10) -> list:
        """
        Genera una nuova sequenza mantenendo le statistiche della sessione

        Args:
            length: Lunghezza della nuova sequenza

        Returns:
            Lista con la nuova sequenza di gradi
        """
        # Salva il risultato dell'esercizio corrente se c'è
        if self.current_exercise and self.start_time:
            result = ExerciseResult(
                score=self.score,
                total=self.total_attempts,
                percentage=self.get_score_percentage(),
                duration=(datetime.now() - self.start_time).total_seconds(),
                timestamp=datetime.now(),
                scale=self.music_model.scale,
                sequence=self.current_exercise.copy(),
                answers=self.answers.copy()
            )
            self.results_history.append(result)

        # Genera nuova sequenza
        return self.generate_exercise(length)

    def get_current_degree(self) -> Optional[int]:
        """Ottiene il grado corrente"""
        if self.current_position < len(self.current_exercise):
            return self.current_exercise[self.current_position]
        return None

    def get_current_note(self) -> Optional[str]:
        """Ottiene la nota corretta per il grado corrente"""
        degree = self.get_current_degree()
        if degree:
            return self.music_model.degree_to_note(degree)
        return None

    def check_answer(self, note: str) -> Tuple[bool, Optional[str]]:
        """Verifica se la risposta è corretta"""
        correct_note = self.get_current_note()
        self.total_attempts += 1

        # Usa note_to_degree per confrontare correttamente le note
        # Questo gestisce automaticamente la conversione tra notazioni
        user_degree = self.music_model.note_to_degree(note)
        correct_degree = self.music_model.note_to_degree(correct_note)

        if user_degree is not None and user_degree == correct_degree:
            self.score += 1
            self.answers[self.current_position] = True  # Salva risposta corretta
            self.current_position += 1
            return True, correct_note
        else:
            self.answers[self.current_position] = False  # Salva risposta sbagliata
            self.current_position += 1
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

    def finish_exercise(self, scale: str) -> ExerciseResult:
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
            answers=self.answers.copy()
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
