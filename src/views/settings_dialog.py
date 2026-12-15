"""
Dialogo delle impostazioni
"""
from PyQt6.QtWidgets import (
    QDialog, QVBoxLayout, QHBoxLayout, QLabel,
    QComboBox, QPushButton, QGroupBox, QRadioButton,
    QButtonGroup, QTabWidget, QWidget, QCheckBox
)
from PyQt6.QtCore import Qt
from PyQt6.QtGui import QAction


class SettingsDialog(QDialog):
    """Dialogo per le impostazioni dell'app"""

    def __init__(self, config, parent=None):
        super().__init__(parent)
        self.config = config
        self.parent = parent  # Salva riferimento al parent per le traduzioni
        self.new_settings = {}  # Per memorizzare le impostazioni cambiate
        self.init_ui()
        self.load_settings()

        # Se il parent ha un controller con translation_manager, registra i widget
        if parent and hasattr(parent, 'controller') and hasattr(parent.controller, 'translation_manager'):
            self.register_widgets_with_translation_manager()

    def init_ui(self):
        """Inizializza l'interfaccia"""
        self.setWindowTitle("")  # Il titolo sarà impostato dal translation manager
        self.setMinimumWidth(400)

        layout = QVBoxLayout(self)

        # Tab widget per organizzare le impostazioni
        self.tabs = QTabWidget()

        # Tab: Lingua e notazione
        general_tab = QWidget()
        general_layout = QVBoxLayout(general_tab)

        # Lingua
        self.lang_group = QGroupBox()  # Senza testo iniziale
        lang_layout = QVBoxLayout()

        self.lang_combo = QComboBox()
        self.lang_combo.addItem("Italiano", "it")  # Testi hardcoded, ma sono valori, non UI
        self.lang_combo.addItem("English", "en")
        self.lang_combo.addItem("Русский", "ru")

        self.lang_label = QLabel()  # Senza testo iniziale
        lang_layout.addWidget(self.lang_label)
        lang_layout.addWidget(self.lang_combo)
        self.lang_group.setLayout(lang_layout)
        general_layout.addWidget(self.lang_group)

        # Notazione musicale
        self.notation_group = QGroupBox()  # Senza testo iniziale
        notation_layout = QVBoxLayout()

        self.notation_group_btn = QButtonGroup(self)
        self.italian_notation_radio = QRadioButton()  # Senza testo iniziale
        self.english_notation_radio = QRadioButton()  # Senza testo iniziale

        self.notation_group_btn.addButton(self.italian_notation_radio)
        self.notation_group_btn.addButton(self.english_notation_radio)

        notation_layout.addWidget(self.italian_notation_radio)
        notation_layout.addWidget(self.english_notation_radio)
        self.notation_group.setLayout(notation_layout)
        general_layout.addWidget(self.notation_group)

        # Diteggiature alternative
        self.alternate_group = QGroupBox()
        alternate_layout = QVBoxLayout()
        self.allow_alternate_check = QCheckBox()
        alternate_layout.addWidget(self.allow_alternate_check)
        self.alternate_group.setLayout(alternate_layout)
        general_layout.addWidget(self.alternate_group)

        # Modalità di input
        self.input_mode_group = QGroupBox()
        input_mode_layout = QVBoxLayout()
        self.input_mode_btn_group = QButtonGroup(self)
        self.input_keyboard_radio = QRadioButton()
        self.input_mouse_radio = QRadioButton()
        self.input_both_radio = QRadioButton()
        self.input_mode_btn_group.addButton(self.input_keyboard_radio)
        self.input_mode_btn_group.addButton(self.input_mouse_radio)
        self.input_mode_btn_group.addButton(self.input_both_radio)
        input_mode_layout.addWidget(self.input_keyboard_radio)
        input_mode_layout.addWidget(self.input_mouse_radio)
        input_mode_layout.addWidget(self.input_both_radio)
        self.input_mode_group.setLayout(input_mode_layout)
        general_layout.addWidget(self.input_mode_group)

        general_layout.addStretch()
        self.tabs.addTab(general_tab, "")  # Il titolo sarà impostato dal translation manager

        # Tab: Esercizio
        exercise_tab = QWidget()
        exercise_layout = QVBoxLayout(exercise_tab)

        # Lunghezza esercizio
        self.length_group = QGroupBox()  # Senza testo iniziale
        length_layout = QVBoxLayout()

        self.length_label = QLabel()  # Senza testo iniziale
        length_layout.addWidget(self.length_label)
        # Questo può essere un QSpinBox se vuoi modificarlo qui
        default_length = self.config.get('exercise_length', 10)
        self.length_value_label = QLabel(f"{default_length} note")
        self.length_value_label.setStyleSheet("font-weight: bold;")
        length_layout.addWidget(self.length_value_label)

        self.length_group.setLayout(length_layout)
        exercise_layout.addWidget(self.length_group)

        # Suggerimenti
        self.hints_group = QGroupBox()  # Senza testo iniziale
        hints_layout = QVBoxLayout()

        self.show_hints_check = QCheckBox()  # Senza testo iniziale
        hints_layout.addWidget(self.show_hints_check)

        self.hints_group.setLayout(hints_layout)
        exercise_layout.addWidget(self.hints_group)

        exercise_layout.addStretch()
        self.tabs.addTab(exercise_tab, "")  # Il titolo sarà impostato dal translation manager

        # Tab: Audio
        audio_tab = QWidget()
        audio_layout = QVBoxLayout(audio_tab)

        self.sound_group = QGroupBox()  # Senza testo iniziale
        sound_layout = QVBoxLayout()

        self.sound_enabled_check = QCheckBox()  # Senza testo iniziale
        sound_layout.addWidget(self.sound_enabled_check)

        self.sound_group.setLayout(sound_layout)
        audio_layout.addWidget(self.sound_group)

        audio_layout.addStretch()
        self.tabs.addTab(audio_tab, "")  # Il titolo sarà impostato dal translation manager

        layout.addWidget(self.tabs)

        # Pulsanti
        button_layout = QHBoxLayout()
        self.save_button = QPushButton()  # Senza testo iniziale
        self.cancel_button = QPushButton()  # Senza testo iniziale

        self.save_button.clicked.connect(self.save_settings)
        self.cancel_button.clicked.connect(self.reject)

        button_layout.addStretch()
        button_layout.addWidget(self.save_button)
        button_layout.addWidget(self.cancel_button)

        layout.addLayout(button_layout)

    def register_widgets_with_translation_manager(self):
        """Registra tutti i widget del dialog con il translation manager"""
        if not self.parent or not hasattr(self.parent, 'controller'):
            return

        tm = self.parent.controller.translation_manager

        # Titolo finestra
        tm.register_widget(self, "settings.title", "windowTitle")

        # Gruppi
        tm.register_widget(self.lang_group, "settings.language_settings", "title")
        tm.register_widget(self.notation_group, "settings.notation_settings", "title")
        tm.register_widget(self.length_group, "settings.title", "title")  # "Esercizio"
        tm.register_widget(self.hints_group, "settings.title", "title")  # "Suggerimenti"
        tm.register_widget(self.sound_group, "settings.audio_settings", "title")

        # Label
        tm.register_widget(self.lang_label, "app.language", "text")
        tm.register_widget(self.length_label, "settings.title", "text")  # "Lunghezza predefinita esercizio:"

        # Radio button
        tm.register_widget(self.italian_notation_radio, "app.italian_notation", "text")
        tm.register_widget(self.english_notation_radio, "app.english_notation", "text")

        # Checkbox
        tm.register_widget(self.show_hints_check, "settings.title", "text")  # "Mostra suggerimenti..."
        tm.register_widget(self.sound_enabled_check, "settings.audio_settings", "text")  # "Abilita suoni"
        tm.register_widget(self.allow_alternate_check, "trumpet.alternate_fingering", "text")
        tm.register_widget(self.alternate_group, "trumpet.alternate_fingering", "title")

        # Input mode
        tm.register_widget(self.input_mode_group, "settings.input_mode", "title")
        tm.register_widget(self.input_keyboard_radio, "settings.input_keyboard", "text")
        tm.register_widget(self.input_mouse_radio, "settings.input_mouse", "text")
        tm.register_widget(self.input_both_radio, "settings.input_both", "text")

        # Pulsanti
        tm.register_widget(self.save_button, "app.save", "text")
        tm.register_widget(self.cancel_button, "app.cancel", "text")

        # Tab titles
        # Nota: QTabWidget non supporta direttamente la traduzione dinamica dei titoli
        # Dobbiamo gestirlo manualmente
        self.tabs.setTabText(0, self.parent.controller.tr("settings.title", "Generale"))
        self.tabs.setTabText(1, self.parent.controller.tr("settings.title", "Esercizio"))
        self.tabs.setTabText(2, self.parent.controller.tr("settings.audio_settings", "Audio"))

    def tr(self, text):
        """Funzione di traduzione che usa il sistema i18n"""
        # Usa il controller del parent se disponibile
        if self.parent and hasattr(self.parent, 'controller'):
            return self.parent.controller.tr(text, text)
        return text

    def load_settings(self):
        """Carica le impostazioni correnti"""
        # Lingua
        current_lang = self.config.get('language', 'it')
        index = self.lang_combo.findData(current_lang)
        if index >= 0:
            self.lang_combo.setCurrentIndex(index)

        # Notazione
        use_english = self.config.get('use_english_notation', False)
        if use_english:
            self.english_notation_radio.setChecked(True)
        else:
            self.italian_notation_radio.setChecked(True)

        # Suggerimenti
        show_hints = self.config.get('show_hints', True)
        self.show_hints_check.setChecked(show_hints)

        # Audio
        sound_enabled = self.config.get('sound_enabled', True)
        self.sound_enabled_check.setChecked(sound_enabled)

        # Diteggiature alternative
        allow_alternate = self.config.get('allow_alternate_fingerings', True)
        self.allow_alternate_check.setChecked(allow_alternate)

        # Modalità di input
        input_mode = self.config.get('input_mode', 'keyboard')
        if input_mode == 'mouse':
            self.input_mouse_radio.setChecked(True)
        elif input_mode == 'both':
            self.input_both_radio.setChecked(True)
        else:
            self.input_keyboard_radio.setChecked(True)

    def save_settings(self):
        """Salva le impostazioni"""
        if self.input_mouse_radio.isChecked():
            input_mode = 'mouse'
        elif self.input_both_radio.isChecked():
            input_mode = 'both'
        else:
            input_mode = 'keyboard'

        self.new_settings = {
            'language': self.lang_combo.currentData(),
            'use_english_notation': self.english_notation_radio.isChecked(),
            'show_hints': self.show_hints_check.isChecked(),
            'sound_enabled': self.sound_enabled_check.isChecked(),
            'allow_alternate_fingerings': self.allow_alternate_check.isChecked(),
            'input_mode': input_mode,
        }

        # Aggiorna la configurazione
        for key, value in self.new_settings.items():
            self.config.set(key, value)

        # Notifica il parent che le impostazioni sono cambiate
        if self.parent and hasattr(self.parent, 'controller'):
            self.parent.controller.update_settings(self.new_settings)

        self.accept()
