"""
Finestra principale dell'applicazione
"""
from PyQt6.QtWidgets import (
    QMainWindow, QWidget, QVBoxLayout, QHBoxLayout,
    QLabel, QPushButton, QProgressBar,
    QGroupBox, QSpinBox, QMessageBox, QMenuBar, QMenu, QToolBar,
    QSizePolicy
)
from PyQt6.QtGui import QAction, QFont, QPalette, QColor
from PyQt6.QtCore import Qt, pyqtSlot, QSize, QTimer
from src.controllers.main_controller import MainController
from src.utils.constants import *
from src.views.history_window import HistoryWindow
from src.views.settings_dialog import SettingsDialog
from src.views.staff_widget import StaffWidget
from src.utils.logger import info, debug, error


# Mappatura tasti -> valvole
KEY_TO_VALVE = {
    Qt.Key.Key_J: 1,
    Qt.Key.Key_K: 2,
    Qt.Key.Key_L: 3,
}
# Tasto per "aperto" (nessuna valvola)
KEY_OPEN = Qt.Key.Key_Space
# Tasto per avviare la prossima sequenza (modalità manuale)
KEY_START_NEXT = Qt.Key.Key_S
# Debounce per invio risposta (ms)
SUBMIT_DEBOUNCE_MS = 80


class MainWindow(QMainWindow):
    """Finestra principale dell'applicazione"""

    def __init__(self):
        super().__init__()
        info("Creazione MainWindow...")
        self.controller = MainController()

        # Stato tastiera: valvole attualmente premute
        self._pressed_valves: set = set()
        self._open_pressed: bool = False
        # Combinazione in attesa di invio (catturata al rilascio dei tasti)
        self._pending_valves: Optional[tuple] = None
        # True quando l'esercizio è completo e si attende 'S' per la nuova sequenza
        self._waiting_for_start: bool = False
        self._submit_timer: QTimer = QTimer(self)
        self._submit_timer.setSingleShot(True)
        self._submit_timer.timeout.connect(self._submit_keyboard_answer)

        self.init_ui()
        info("MainWindow inizializzata")

        # Collega il segnale per aggiornare elementi non registrati
        self.controller.translation_manager.language_changed.connect(
            self.on_language_changed
        )

        # Abilita ricezione eventi tastiera
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self.setFocus()

    def init_ui(self):
        """Inizializza l'interfaccia"""
        # Usa il nome tradotto se disponibile
        app_title = self.get_translated_title()
        self.setWindowTitle(app_title)

        self.setGeometry(100, 100, 950, 650)  # Larghezza aumentata da 900 a 950

        # Widget centrale
        central_widget = QWidget()
        self.setCentralWidget(central_widget)

        # Layout principale
        main_layout = QVBoxLayout(central_widget)
        main_layout.setSpacing(10)
        main_layout.setContentsMargins(20, 20, 20, 20)

        # Configura menu bar e toolbar
        self.setup_menu_bar()
        self.setup_toolbar()  # AGGIUNTA

        # 2. Sezione controllo esercizio - MODIFICATA
        control_group = QGroupBox()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            control_group, "ui.exercise_control", "title"
        )
        control_layout = QHBoxLayout()

        self.start_button = QPushButton()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.start_button, "ui.new_exercise", "text"
        )
        self.start_button.clicked.connect(self.on_start_exercise)
        self.start_button.setFont(QFont('Arial', 12))
        self.start_button.setFixedHeight(40)

        self.stop_button = QPushButton()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.stop_button, "ui.stop", "text"
        )
        self.stop_button.clicked.connect(self.on_stop_exercise)
        self.stop_button.setFont(QFont('Arial', 12))
        self.stop_button.setFixedHeight(40)
        self.stop_button.setEnabled(False)

        self.history_button = QPushButton()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.history_button, "ui.history", "text"
        )
        self.history_button.clicked.connect(self.on_show_history)
        self.history_button.setFont(QFont('Arial', 12))
        self.history_button.setFixedHeight(40)

        length_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            length_label, "ui.length", "text"
        )
        length_label.setFont(QFont('Arial', 12))

        self.length_spin = QSpinBox()
        self.length_spin.setRange(MIN_EXERCISE_LENGTH, MAX_EXERCISE_LENGTH)
        self.length_spin.setValue(DEFAULT_EXERCISE_LENGTH)
        self.length_spin.setFont(QFont('Arial', 12))
        self.length_spin.setFixedWidth(80)

        control_layout.addWidget(self.start_button)
        control_layout.addWidget(self.stop_button)
        control_layout.addWidget(self.history_button)
        control_layout.addStretch()
        control_layout.addWidget(length_label)
        control_layout.addWidget(self.length_spin)
        control_group.setLayout(control_layout)

        # 3. Sezione esercizio corrente - MODIFICATA
        exercise_group = QGroupBox()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            exercise_group, "ui.current_exercise", "title"
        )
        exercise_layout = QVBoxLayout()

        # Nota corrente (testo)
        self.note_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.note_label, "ui.note", "text"
        )
        self.note_label.setFont(QFont('Arial', 24, QFont.Weight.Bold))
        self.note_label.setAlignment(Qt.AlignmentFlag.AlignCenter)

        # Pentagramma
        self.staff_widget = StaffWidget()
        self.staff_widget.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Fixed)

        # Progress bar
        self.progress_bar = QProgressBar()
        self.progress_bar.setRange(0, 100)
        self.progress_bar.setValue(0)
        self.progress_bar.setTextVisible(True)
        self.progress_bar.setFont(QFont('Arial', 10))

        # Sequenza
        self.sequence_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.sequence_label, "ui.sequence", "text"
        )
        self.sequence_label.setFont(QFont('Arial', 12))
        self.sequence_label.setAlignment(Qt.AlignmentFlag.AlignCenter)

        exercise_layout.addWidget(self.note_label)
        exercise_layout.addWidget(self.staff_widget, alignment=Qt.AlignmentFlag.AlignCenter)
        exercise_layout.addWidget(self.progress_bar)
        exercise_layout.addWidget(self.sequence_label)
        exercise_group.setLayout(exercise_layout)

        # 4. Sezione punteggio - MODIFICATA
        score_group = QGroupBox()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            score_group, "ui.score", "title"
        )
        score_layout = QHBoxLayout()

        self.score_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.score_label, "ui.correct", "text"
        )
        self.score_label.setFont(QFont('Arial', 14))

        score_layout.addWidget(self.score_label)
        score_layout.addStretch()
        score_group.setLayout(score_layout)

        # 5. Controlli valvole (mouse + tastiera)
        valve_group = QGroupBox()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            valve_group, "ui.valve_keyboard", "title"
        )
        valve_layout = QVBoxLayout()

        # Riga pulsanti valvole (mouse)
        buttons_row = QHBoxLayout()
        buttons_row.addStretch()

        self.valve_buttons = {}
        for v in (1, 2, 3):
            btn = QPushButton(f"{v}")
            btn.setFixedSize(70, 70)
            btn.setFont(QFont('Arial', 18, QFont.Weight.Bold))
            btn.setCheckable(True)
            btn.clicked.connect(lambda checked, valve=v: self._on_valve_button_clicked(valve, checked))
            self.valve_buttons[v] = btn
            buttons_row.addWidget(btn)

        # Pulsante "aperto"
        self.open_button = QPushButton("0")
        self.open_button.setFixedSize(70, 70)
        self.open_button.setFont(QFont('Arial', 18, QFont.Weight.Bold))
        self.open_button.setCheckable(True)
        self.open_button.clicked.connect(self._on_open_button_clicked)
        buttons_row.addWidget(self.open_button)

        buttons_row.addStretch()
        valve_layout.addLayout(buttons_row)

        # Riga stato valvole correnti
        self.valve_state_label = QLabel()
        self.valve_state_label.setFont(QFont('Arial', 12))
        self.valve_state_label.setAlignment(Qt.AlignmentFlag.AlignCenter)
        valve_layout.addWidget(self.valve_state_label)

        # Riga hint tastiera
        self.keyboard_hint_label = QLabel()
        self.keyboard_hint_label.setFont(QFont('Arial', 10))
        self.keyboard_hint_label.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.keyboard_hint_label.setStyleSheet("color: #868E96;")
        valve_layout.addWidget(self.keyboard_hint_label)

        valve_group.setLayout(valve_layout)

        # 6. Feedback
        self.feedback_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.feedback_label, "ui.select_scale_hint", "text"
        )
        self.feedback_label.setFont(QFont('Arial', 12))
        self.feedback_label.setAlignment(Qt.AlignmentFlag.AlignCenter)

        # Aggiungi tutti i gruppi al layout principale
        main_layout.addWidget(control_group)
        main_layout.addWidget(exercise_group)
        main_layout.addWidget(score_group)
        main_layout.addWidget(valve_group)
        main_layout.addWidget(self.feedback_label)

        # Aggiorna display iniziale
        self.update_display()

    def setup_menu_bar(self):
        """Configura la barra dei menu"""
        menubar = self.menuBar()

        # Menu File
        file_menu = QMenu()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            file_menu, "ui.file_menu", "title"
        )
        menubar.addMenu(file_menu)

        # Menu Impostazioni
        settings_menu = QMenu()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            settings_menu, "ui.settings_menu", "title"
        )

        settings_action = QAction()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            settings_action, "ui.settings_action", "text"
        )
        settings_action.triggered.connect(self.open_settings)
        settings_menu.addAction(settings_action)
        menubar.addMenu(settings_menu)

        # Menu Aiuto
        help_menu = QMenu()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            help_menu, "ui.help_menu", "title"
        )

        about_action = QAction()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            about_action, "ui.about_action", "text"
        )
        about_action.triggered.connect(self.show_about)
        help_menu.addAction(about_action)
        menubar.addMenu(help_menu)

    def setup_toolbar(self):
        """Configura la toolbar con l'icona settings"""
        # Crea toolbar
        toolbar = QToolBar(self.tr("Strumenti"))
        toolbar.setMovable(False)
        toolbar.setIconSize(QSize(20, 20))

        # Stile CSS minimalista ma con bordo definito
        toolbar.setStyleSheet("""
                   QToolBar {
                       background: transparent;
                       border: none;
                       padding: 4px;
                   }
                   QToolButton {
                       border: 1px solid rgba(245, 245, 245, 0.08);  /* Nero molto trasparente */
                       border-radius: 6px;
                       padding: 4px 8px;
                       min-width: 28px;
                       min-height: 28px;
                       color: #495057;
                   }
                   QToolButton:hover {
                       background: rgba(255, 255, 255, 0.4);
                       border: 1px solid rgba(0, 0, 0, 0.12);
                   }
                   QToolButton:pressed {
                       background: rgba(240, 240, 240, 0.9);
                       border: 1px solid rgba(0, 0, 0, 0.15);
                   }
               """)

        # Aggiungi toolbar in alto
        self.addToolBar(toolbar)

        # Aggiungi spazio a sinistra per allineare a destra
        spacer = QWidget()
        spacer.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Preferred)
        toolbar.addWidget(spacer)

        # Icona settings (cacciavite e martello)
        self.settings_action = QAction("🛠", self)
        self.settings_action.setToolTip(self.tr("Impostazioni"))
        self.settings_action.triggered.connect(self.open_settings)

        # Font per l'icona
        icon_font = QFont('Arial', 14)
        self.settings_action.setFont(icon_font)

        toolbar.addAction(self.settings_action)

        # Memorizza la toolbar per riferimento futuro
        self.toolbar = toolbar

    def open_settings(self):
        """Apre il dialogo delle impostazioni"""
        dialog = SettingsDialog(self.controller.config, self)
        if dialog.exec():
            # Le impostazioni sono già state salvate dal dialog
            # Il TranslationManager ha già aggiornato tutti i widget
            # Aggiorna solo elementi speciali
            self.setWindowTitle(self.get_translated_title())

            # Aggiorna nomi delle scale se la notazione è cambiata
            self.refresh_ui()

    def show_about(self):
        """Mostra la finestra 'Informazioni'"""
        QMessageBox.about(self,
                          self.tr("ui.about_action"),
                          self.tr("Trumpet Trainer v1.0\n\n"
                                  "Applicazione per esercitarsi con le diteggiature della tromba.\n"
                                  "Sviluppato con PyQt6."))

    def refresh_ui(self):
        """Ricarica l'interfaccia senza ricrearla"""
        # Aggiorna titolo finestra
        self.setWindowTitle(self.get_translated_title())

        # Il TranslationManager si occupa già di aggiornare tutti i widget registrati
        # Aggiorna display
        self.update_display()

    def on_language_changed(self):
        """Chiamato quando cambia la lingua"""
        # Aggiorna titolo finestra
        self.setWindowTitle(self.get_translated_title())

        # Aggiorna tooltip dell'azione settings
        if hasattr(self, 'settings_action'):
            self.settings_action.setToolTip(self.tr("Impostazioni"))

        # Il TranslationManager ha già aggiornato tutti i widget registrati

    def get_translated_title(self):
        """Restituisce il titolo tradotto"""
        # Usa il sistema di traduzione
        base_title = self.controller.tr("app.title", "Scale Trainer")
        if self.controller.language == 'en':
            return f"{base_title} - Musical Mnemonic Exercises"
        elif self.controller.language == 'ru':
            return f"{base_title} - Музыкальные мнемонические упражнения"
        else:  # it
            return f"{base_title} - Esercizi Mnemonici Musicali"

    def tr(self, text):
        """Funzione di traduzione semplificata"""
        # Se è una chiave di traduzione (inizia con ui., app., etc.)
        if text.startswith(('ui.', 'app.', 'trumpet.', 'settings.')):
            return self.controller.tr(text, text)

        # Altrimenti passa direttamente al controller
        return self.controller.tr(text, text)

    @pyqtSlot()
    def on_start_exercise(self):
        """Avvia una nuova sessione di esercizi continui"""
        info("Avvio nuovo esercizio")
        length = self.length_spin.value()
        sequence = self.controller.start_exercise(length)
        debug(f"Sequenza generata: {sequence}")

        self.stop_button.setEnabled(True)
        self._waiting_for_start = False
        if self.controller.auto_start:
            self.feedback_label.setText(self.tr("ui.session_started_auto"))
        else:
            self.feedback_label.setText(self.tr("ui.session_started_manual"))
        self.feedback_label.setStyleSheet("color: blue;")

        self.setFocus()
        self.update_display()

    @pyqtSlot()
    def on_stop_exercise(self):
        """Ferma la sessione corrente e mostra le statistiche"""
        if not self.controller.get_current_note():
            self.feedback_label.setText(self.tr("ui.no_active_session"))
            self.feedback_label.setStyleSheet("color: red;")
            return

        # Termina la sessione e ottieni i risultati
        result = self.controller.finish_exercise()

        # Ottieni statistiche della sessione completa
        session_stats = self.controller.get_session_stats()

        # Mostra statistiche finali della sessione
        QMessageBox.information(
            self,
            self.controller.tr("ui.session_completed", "Sessione Completata!"),  # TRADUZIONE
            self.controller.tr("ui.session_ended", "Sessione terminata!") + "\n\n" +  # TRADUZIONE
            f"Esercizi completati: {session_stats['total_exercises']}\n"
            f"Risposte totali: {session_stats['total_attempts']}\n"
            f"Punteggio totale: {session_stats['total_score']}/{session_stats['total_attempts']} "
            f"({session_stats['average_percentage']:.1f}%)\n"
            f"Tempo totale: {session_stats['total_duration']:.1f} secondi"
        )

        # Disabilita il pulsante Stop
        self.stop_button.setEnabled(False)

        # AGGIUNTO: Resetta completamente la UI
        self._reset_ui_after_stop()

    def _reset_ui_after_stop(self):
        """Resetta l'interfaccia dopo aver stoppato l'esercizio"""
        # Resetta nota a "Nota:"
        self.note_label.setText(self.controller.tr('ui.note', 'Nota:'))
        self.staff_widget.clear()

        # Resetta sequenza a "Sequenza: --"
        self.sequence_label.setText(self.controller.tr('ui.sequence', 'Sequenza: --'))
        self.sequence_label.setTextFormat(Qt.TextFormat.PlainText)

        # Resetta progress bar
        self.progress_bar.setValue(0)

        # Resetta punteggio
        self.score_label.setText(self.controller.tr('ui.correct', 'Corrette: 0/0 (0%)'))

        # Resetta feedback
        self.feedback_label.setText(self.tr("ui.session_ended"))
        self.feedback_label.setStyleSheet("color: blue;")

        # Resetta stato valvole
        self._pressed_valves.clear()
        self._open_pressed = False
        self._pending_valves = None
        self._waiting_for_start = False
        self._update_valve_state_display()

    # ------------------------------------------------------------------
    # Input valvole (mouse + tastiera)
    # ------------------------------------------------------------------

    def _on_valve_button_clicked(self, valve: int, checked: bool):
        """Gestisce il click su un pulsante valvola (mouse)"""
        if checked:
            self._pressed_valves.add(valve)
            self._open_pressed = False
            self.open_button.setChecked(False)
        else:
            self._pressed_valves.discard(valve)
        self._update_valve_state_display()
        # Cattura la combinazione corrente per l'invio
        if self._pressed_valves:
            self._pending_valves = tuple(sorted(self._pressed_valves))
        self._schedule_submit()

    def _on_open_button_clicked(self, checked: bool):
        """Gestisce il click sul pulsante 'aperto' (mouse)"""
        if checked:
            self._open_pressed = True
            self._pressed_valves.clear()
            for btn in self.valve_buttons.values():
                btn.setChecked(False)
            self._pending_valves = ()
        else:
            self._open_pressed = False
        self._update_valve_state_display()
        self._schedule_submit()

    def _schedule_submit(self):
        """Programma l'invio della risposta dopo il debounce"""
        self._submit_timer.start(SUBMIT_DEBOUNCE_MS)

    def _submit_keyboard_answer(self):
        """Invia la combinazione di valvole catturata al rilascio dei tasti"""
        if not self.controller.get_current_note():
            self._pending_valves = None
            return

        valves = self._pending_valves
        self._pending_valves = None

        if valves is None:
            return

        self._submit_valves(valves)

        # Reset stato dopo invio
        self._pressed_valves.clear()
        self._open_pressed = False
        for btn in self.valve_buttons.values():
            btn.setChecked(False)
        self.open_button.setChecked(False)
        self._update_valve_state_display()

    def _submit_valves(self, valves: tuple[int, ...]):
        """Verifica la risposta con la combinazione di valvole data"""
        if not self.controller.get_current_note():
            self.feedback_label.setText(self.tr("ui.start_exercise_first"))
            self.feedback_label.setStyleSheet("color: red;")
            return

        current_note = self.controller.get_current_note()
        current_note_display = self.controller.get_current_note_display()
        correct_fingering = self.controller.get_current_fingering_display()

        is_correct, _ = self.controller.check_answer(valves)

        self.update_display()

        if is_correct:
            base_msg = self.controller.tr('ui.correct_answer', 'Corretto! La diteggiatura di {note} è {fingering}')
            message = base_msg.replace('{note}', current_note_display or '').replace('{fingering}', correct_fingering or '')
            self.feedback_label.setText(message)
            self.feedback_label.setStyleSheet("color: green;")
        else:
            base_msg = self.controller.tr('ui.wrong_answer', 'Sbagliato! La diteggiatura di {note} è {fingering}')
            message = base_msg.replace('{note}', current_note_display or '').replace('{fingering}', correct_fingering or '')
            self.feedback_label.setText(message)
            self.feedback_label.setStyleSheet("color: red;")

        if self.controller.is_exercise_complete():
            # In modalità 'staff', rivela la sequenza con i nomi al termine
            if self.controller.note_display_mode == 'staff':
                self._reveal_sequence_with_names()

            if self.controller.auto_start:
                info("Esercizio completato, attesa 2 secondi prima di nuova sequenza")
                QTimer.singleShot(2000, self._generate_new_sequence)
            else:
                info("Esercizio completato, in attesa del tasto S per nuova sequenza")
                self._waiting_for_start = True
                self.feedback_label.setText(
                    self.controller.tr('ui.press_s_to_continue', 'Premi S per continuare')
                )
                self.feedback_label.setStyleSheet("color: blue;")

    def _update_valve_state_display(self):
        """Aggiorna la label che mostra lo stato corrente delle valvole"""
        if self._open_pressed:
            state = self.controller.tr("trumpet.open", "Aperto")
        elif self._pressed_valves:
            state = "+".join(str(v) for v in sorted(self._pressed_valves))
        else:
            state = "—"
        self.valve_state_label.setText(state)

    def _reveal_sequence_with_names(self):
        """Rivela la sequenza con i nomi delle note (usato in modalità 'staff' al termine)"""
        sequence = self.controller.get_exercise_sequence()
        answers = self.controller.get_answers()
        if not sequence:
            return

        seq_parts = []
        for i, note in enumerate(sequence):
            note_display = self.controller.trumpet_model.note_to_display(
                note, self.controller.use_english_notation
            )
            if i < len(answers) and answers[i] is True:
                seq_parts.append(f'<span style="color: #51CF66;">{note_display}</span>')
            elif i < len(answers) and answers[i] is False:
                seq_parts.append(f'<span style="color: #FF6B6B;">{note_display}</span>')
            else:
                seq_parts.append(f'<span style="color: #868E96;">{note_display}</span>')

        base_msg = self.controller.tr('ui.sequence', 'Sequenza: {sequence}')
        joined = " ".join(seq_parts)
        if '{sequence}' in base_msg:
            seq_text = base_msg.replace('{sequence}', joined)
        elif '--' in base_msg:
            seq_text = base_msg.replace('--', '').strip()
            if seq_text.endswith(':'):
                seq_text = seq_text + " " + joined
            else:
                seq_text = seq_text + ": " + joined
        else:
            seq_text = base_msg + " " + joined

        self.sequence_label.setText(seq_text)
        self.sequence_label.setTextFormat(Qt.TextFormat.RichText)

    # ------------------------------------------------------------------
    # Eventi tastiera
    # ------------------------------------------------------------------

    def keyPressEvent(self, event):
        """Gestisce la pressione dei tasti per le valvole"""
        if event.isAutoRepeat():
            return

        key = event.key()

        # Tasto S: avvia la prossima sequenza in modalità manuale
        if key == KEY_START_NEXT and self._waiting_for_start:
            self._waiting_for_start = False
            self._generate_new_sequence()
            event.accept()
            return

        if key in KEY_TO_VALVE:
            self._pressed_valves.add(KEY_TO_VALVE[key])
            self._open_pressed = False
            self.open_button.setChecked(False)
            self._update_valve_state_display()
            event.accept()
            return

        if key == KEY_OPEN:
            self._open_pressed = True
            self._pressed_valves.clear()
            for btn in self.valve_buttons.values():
                btn.setChecked(False)
            self._update_valve_state_display()
            event.accept()
            return

        super().keyPressEvent(event)

    def keyReleaseEvent(self, event):
        """Gestisce il rilascio dei tasti: invia la risposta dopo il debounce"""
        if event.isAutoRepeat():
            return

        key = event.key()
        if key in KEY_TO_VALVE:
            # Cattura la combinazione PRIMA di rimuovere il tasto rilasciato,
            # ma solo se non c'è già un invio in attesa (per gestire i chord)
            if not self._submit_timer.isActive():
                if self._open_pressed:
                    self._pending_valves = ()
                elif self._pressed_valves:
                    self._pending_valves = tuple(sorted(self._pressed_valves))
            self._pressed_valves.discard(KEY_TO_VALVE[key])
            self._update_valve_state_display()
            self._schedule_submit()
            event.accept()
            return

        if key == KEY_OPEN:
            # Cattura "aperto" prima di azzerare lo stato
            if not self._submit_timer.isActive():
                self._pending_valves = ()
            self._open_pressed = False
            self._update_valve_state_display()
            self._schedule_submit()
            event.accept()
            return

        super().keyReleaseEvent(event)

    def _generate_new_sequence(self):
        """Genera una nuova sequenza dopo l'attesa (chiamato dal timer)"""
        info("Generazione nuova sequenza dopo attesa")
        length = self.length_spin.value()
        new_sequence = self.controller.continue_exercise(length)
        debug(f"Nuova sequenza generata: {new_sequence}")

        self.feedback_label.setText(self.tr("ui.new_sequence_generated"))
        self.feedback_label.setStyleSheet("color: blue;")

        # Aggiorna display con la nuova sequenza
        self.update_display()

    @pyqtSlot()
    def on_show_history(self):
        """Mostra la finestra dello storico"""
        self.history_window = HistoryWindow(self.controller, self)
        self.history_window.show()

    def update_display(self):
        """Aggiorna tutti gli elementi della GUI"""

        # DEBUG
        debug(f"update_display chiamato - nota: {self.controller.get_current_note()}")

        # Aggiorna nota corrente
        current_note = self.controller.get_current_note()
        current_note_display = self.controller.get_current_note_display()

        if current_note_display:
            base_msg = self.controller.tr('ui.note_with_value', 'Nota: {note}')
            self.note_label.setText(base_msg.replace('{note}', current_note_display))
        else:
            self.note_label.setText(self.controller.tr('ui.note', 'Nota:'))

        # Aggiorna pentagramma
        self.staff_widget.set_note(current_note)

        # Mostra/nascondi in base alla modalità di visualizzazione
        mode = self.controller.note_display_mode
        show_text = mode in ('text', 'both')
        show_staff = mode in ('staff', 'both')
        self.note_label.setVisible(show_text)
        self.staff_widget.setVisible(show_staff)

        # Aggiorna hint tastiera
        self.keyboard_hint_label.setText(
            self.controller.tr('ui.keyboard_hint', 'J=1  K=2  L=3  Spazio=Aperto')
        )

        # Aggiorna progress bar
        progress = int(self.controller.get_progress() * 100)
        self.progress_bar.setValue(progress)

        # Aggiorna sequenza con colori e grassetto
        sequence = self.controller.get_exercise_sequence()
        answers = self.controller.get_answers() if hasattr(self.controller, 'get_answers') else []

        # AGGIUNGI: Aggiorna punteggio
        score_tuple = self.controller.get_score()  # Restituisce (score, total_attempts)
        score = score_tuple[0] if isinstance(score_tuple, tuple) else score_tuple
        total = len(sequence) if sequence else 0

        if total > 0:
            percentage = (score / total * 100) if total > 0 else 0
            # Usa la chiave di traduzione con placeholder
            base_msg = self.controller.tr('ui.correct', 'Corrette: {score}/{total} ({percentage:.1f}%)')
            score_text = base_msg.replace('{score}', str(score)).replace('{total}', str(total)).replace('{percentage}',
                                                                                                        f"{percentage:.1f}")
            self.score_label.setText(score_text)
        else:
            self.score_label.setText(self.tr("ui.correct"))

        if sequence:
            # In modalità 'staff' (senza nomi), mostra pallini colorati invece dei nomi
            hide_names = (mode == 'staff')
            seq_parts = []
            for i, note in enumerate(sequence):
                if hide_names:
                    symbol = "●"
                else:
                    symbol = self.controller.trumpet_model.note_to_display(
                        note, self.controller.use_english_notation
                    )

                # Applica stili in base allo stato
                if i < len(answers) and answers[i] is not None:
                    # Nota già risposta
                    if answers[i] is True:  # Corretto
                        seq_parts.append(f'<span style="color: #51CF66;">{symbol}</span>')
                    elif answers[i] is False:  # Sbagliato
                        seq_parts.append(f'<span style="color: #FF6B6B;">{symbol}</span>')
                    else:
                        seq_parts.append(f'<span style="color: #868E96;">{symbol}</span>')
                elif i == self.controller.get_current_position():
                    # Nota corrente (da indovinare)
                    seq_parts.append(f'<span style="font-weight: bold; color: #339AF0;">{symbol}</span>')
                else:
                    # Nota futura (non ancora raggiunta)
                    seq_parts.append(f'<span style="color: #868E96;">{symbol}</span>')

            # Soluzione robusta: gestisci sia il placeholder che il caso "--"
            base_msg = self.controller.tr('ui.sequence', 'Sequenza: {sequence}')
            joined = " ".join(seq_parts)

            # Gestisci diversi formati di traduzione
            if '{sequence}' in base_msg:
                seq_text = base_msg.replace('{sequence}', joined)
            elif '--' in base_msg:
                # Rimuovi "--" e aggiungi la sequenza
                seq_text = base_msg.replace('--', '').strip()
                if seq_text.endswith(':'):
                    seq_text = seq_text + " " + joined
                else:
                    seq_text = seq_text + ": " + joined
            else:
                # Aggiungi semplicemente la sequenza
                seq_text = base_msg + " " + joined

            self.sequence_label.setText(seq_text)
            self.sequence_label.setTextFormat(Qt.TextFormat.RichText)
