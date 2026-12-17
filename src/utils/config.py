"""
Configurazioni dell'applicazione
"""
import json
import os
from pathlib import Path
from src.models.exercise_model import ExerciseResult
from datetime import datetime

class Config:
    def __init__(self):
        self.config_dir = Path.home() / '.trumpet-trainer'
        self.config_file = self.config_dir / 'config.json'
        self.default_config = {
            'exercise_length': 10,
            'show_hints': True,
            'sound_enabled': True,
            'theme': 'light',
            'recent_exercises': [],
            'language': 'it',  # 'it', 'en', 'ru'
            'use_english_notation': False,  # True = C,D,E; False = Do,Re,Mi
            'allow_alternate_fingerings': True,  # Accetta diteggiature alternative
            'input_mode': 'keyboard',  # 'keyboard', 'mouse', 'both'
            'note_range_min': 'C4',  # Nota minima negli esercizi
            'note_range_max': 'C6',  # Nota massima negli esercizi
            'include_accidentals': False,  # Includi note alterate (diesis/bemolle)
            'note_display_mode': 'both',  # 'text', 'staff', 'both'
            'auto_start': True,  # True = nuova sequenza automatica, False = premi S
        }
        self.config = self.load_config()
    
    def load_config(self):
        """Carica la configurazione dal file"""
        if not self.config_file.exists():
            self.config_dir.mkdir(exist_ok=True)
            self.save_config(self.default_config)
            return self.default_config.copy()
        
        try:
            with open(self.config_file, 'r', encoding='utf-8') as f:
                loaded = json.load(f)
                for key in ['language', 'use_english_notation', 'allow_alternate_fingerings', 'input_mode', 'note_range_min', 'note_range_max', 'include_accidentals', 'note_display_mode', 'auto_start']:
                    if key not in loaded:
                        loaded[key] = self.default_config[key]
                return loaded
        except:
            return self.default_config.copy()
    
    def save_config(self, config=None):
        """Salva la configurazione"""
        if config is None:
            config = self.config
        
        try:
            with open(self.config_file, 'w', encoding='utf-8') as f:
                json.dump(config, f, indent=2, ensure_ascii=False)
        except:
            pass
    
    def get(self, key, default=None):
        """Ottiene un valore di configurazione"""
        return self.config.get(key, default)
    
    def set(self, key, value):
        """Imposta un valore di configurazione"""
        self.config[key] = value
        self.save_config()
    
    def update_settings(self, new_settings):
        """Aggiorna multiple impostazioni"""
        self.config.update(new_settings)
        self.save_config()
    
    def update_recent_exercise(self, scale, score):
        """Aggiorna gli esercizi recenti"""
        recent = self.config.get('recent_exercises', [])
        recent.insert(0, {
            'scale': scale,
            'score': score,
            'timestamp': os.path.getctime(self.config_file)
        })
        # Mantieni solo gli ultimi 10
        self.config['recent_exercises'] = recent[:10]
        self.save_config()

    def save_exercise_history(self, history):
        """Salva lo storico degli esercizi"""
        # Converti gli ExerciseResult in dizionari
        history_data = []
        for result in history:
            history_data.append({
                'score': result.score,
                'total': result.total,
                'percentage': result.percentage,
                'duration': result.duration,
                'timestamp': result.timestamp.isoformat(),
                'scale': result.scale,
                'sequence': result.sequence,
                'answers': result.answers,
                'reaction_times': result.reaction_times
            })
        
        self.config['exercise_history'] = history_data
        self.save_config(self.config)

    def load_exercise_history(self):
        """Carica lo storico degli esercizi"""
        history_data = self.config.get('exercise_history', [])
        history = []
        
        for data in history_data:
            # Ricrea gli ExerciseResult dai dizionari
            result = ExerciseResult(
                score=data['score'],
                total=data['total'],
                percentage=data['percentage'],
                duration=data['duration'],
                timestamp=datetime.fromisoformat(data['timestamp']),
                scale=data['scale'],
                sequence=data['sequence'],
                answers=data['answers'],
                reaction_times=data.get('reaction_times')  # backward-compat
            )
            history.append(result)
        
        return history

