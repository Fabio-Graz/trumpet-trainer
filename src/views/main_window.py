"""
Finestra principale dell'applicazione
"""
from PyQt6.QtWidgets import (
    QMainWindow, QWidget, QVBoxLayout, QHBoxLayout,
    QLabel, QPushButton, QComboBox, QProgressBar,
    QGroupBox, QSpinBox, QMessageBox, QMenuBar, QMenu, QToolBar,
    QSizePolicy  # AGGIUNTO
)
from PyQt6.QtGui import QAction, QFont, QPalette, QColor  # QAction è in QtGui
from PyQt6.QtCore import Qt, pyqtSlot, QSize, QTimer
from src.views.piano_widget import PianoWidget as ModernPianoWidget
from src.controllers.main_controller import MainController
from src.utils.constants import *
from src.views.history_window import HistoryWindow
# Aggiungi import per il dialogo settings
from src.views.settings_dialog import SettingsDialog
from src.utils.logger import info, debug, error


class MainWindow(QMainWindow):
    """Finestra principale dell'applicazione"""

    def __init__(self):
        super().__init__()
        info("Creazione MainWindow...")
        self.controller = MainController()
        self.init_ui()
        info("MainWindow inizializzata")

        # Collega il segnale per aggiornare elementi non registrati
        self.controller.translation_manager.language_changed.connect(
            self.on_language_changed
        )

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

        # 1. Sezione selezione scala - MODIFICATA
        scale_group = QGroupBox()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            scale_group, "ui.scale_selection", "title"
        )
        scale_layout = QHBoxLayout()

        scale_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            scale_label, "ui.scale_label", "text"
        )
        scale_label.setFont(QFont('Arial', 12))

        self.scale_combo = QComboBox()
        # Usa i nomi tradotti
        scales_display = self.controller.get_all_scales_display()
        self.scale_combo.addItems(scales_display)

        # Trova la scala corrente nella lista display
        current_scale = self.controller.get_current_scale()
        current_display = self.controller.get_scale_display_name(current_scale)
        index = self.scale_combo.findText(current_display)
        if index >= 0:
            self.scale_combo.setCurrentIndex(index)

        self.scale_combo.currentTextChanged.connect(self.on_scale_changed)
        self.scale_combo.setFont(QFont('Arial', 12))
        self.scale_combo.setFixedWidth(150)

        scale_layout.addWidget(scale_label)
        scale_layout.addWidget(self.scale_combo)
        scale_layout.addStretch()
        scale_group.setLayout(scale_layout)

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

        # Grado corrente
        self.degree_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.degree_label, "ui.degree", "text"
        )
        self.degree_label.setFont(QFont('Arial', 24, QFont.Weight.Bold))
        self.degree_label.setAlignment(Qt.AlignmentFlag.AlignCenter)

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

        exercise_layout.addWidget(self.degree_label)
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

        # 5. Tastiera pianoforte - MODIFICATA
        piano_group = QGroupBox()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            piano_group, "ui.piano_keyboard", "title"
        )
        piano_layout = QVBoxLayout()

        self.piano_widget = ModernPianoWidget(start_octave=3, end_octave=5)

        # Collega il segnale per compatibilità
        self.piano_widget.note_clicked.connect(self.on_note_clicked)

        piano_layout.addWidget(self.piano_widget, alignment=Qt.AlignmentFlag.AlignCenter)
        piano_group.setLayout(piano_layout)

        # 6. Feedback
        self.feedback_label = QLabel()  # Senza testo iniziale
        self.controller.translation_manager.register_widget(
            self.feedback_label, "ui.select_scale_hint", "text"
        )
        self.feedback_label.setFont(QFont('Arial', 12))
        self.feedback_label.setAlignment(Qt.AlignmentFlag.AlignCenter)

        # Aggiungi tutti i gruppi al layout principale
        main_layout.addWidget(scale_group)
        main_layout.addWidget(control_group)
        main_layout.addWidget(exercise_group)
        main_layout.addWidget(score_group)
        main_layout.addWidget(piano_group)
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
                          self.tr("Scale Trainer v1.0\n\n"
                                  "Applicazione per esercitarsi con le scale musicali.\n"
                                  "Sviluppato con PyQt6."))

    def refresh_ui(self):
        """Ricarica l'interfaccia senza ricrearla"""
        # Aggiorna titolo finestra
        self.setWindowTitle(self.get_translated_title())

        # Aggiorna nomi delle scale nel combobox
        current_scale = self.controller.get_current_scale()
        current_index = self.scale_combo.currentIndex()

        self.scale_combo.clear()
        scales_display = self.controller.get_all_scales_display()
        self.scale_combo.addItems(scales_display)

        # Ripristina selezione se possibile
        if current_scale:
            current_display = self.controller.get_scale_display_name(current_scale)
            index = self.scale_combo.findText(current_display)
            if index >= 0:
                self.scale_combo.setCurrentIndex(index)
            elif current_index >= 0 and current_index < self.scale_combo.count():
                self.scale_combo.setCurrentIndex(current_index)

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
        if text.startswith(('ui.', 'app.', 'scales.', 'settings.')):
            return self.controller.tr(text, text)

        # Gestione speciale per messaggi con parametri (mantenuta per compatibilità)
        if text.startswith('Corretto!') and 'è il grado' in text:
            # Estrai note e grado dal testo originale
            parts = text.split(' è il grado ')
            if len(parts) == 2:
                note = parts[0].replace('Corretto! ', '').strip()
                degree = parts[1].strip()
                # Ottieni la traduzione base
                base_msg = self.controller.tr('ui.correct_answer', 'Corretto! {note} è il grado {degree}')
                # Sostituisci i placeholder
                return base_msg.replace('{note}', note).replace('{degree}', degree)
            return text

        elif text.startswith('Sbagliato!') and 'è' in text:
            # Estrai grado e nota dal testo originale
            parts = text.replace('Sbagliato! Il grado ', '').split(' è ')
            if len(parts) == 2:
                degree = parts[0].strip()
                note = parts[1].strip()
                # Ottieni la traduzione base
                base_msg = self.controller.tr('ui.wrong_answer', 'Sbagliato! Il grado {degree} è {note}')
                # Sostituisci i placeholder
                return base_msg.replace('{degree}', degree).replace('{note}', note)
            return text

        elif text.startswith('Scala cambiata in'):
            # Estrai il nome della scala
            scale = text.replace('Scala cambiata in ', '').strip()
            # Ottieni la traduzione base
            base_msg = self.controller.tr('ui.scale_changed', 'Scala cambiata in {scale}')
            # Sostituisci i placeholder
            return base_msg.replace('{scale}', scale)

        # Altrimenti passa direttamente al controller
        return self.controller.tr(text, text)

    @pyqtSlot(str)
    def on_scale_changed(self, scale_display: str):
        """Gestisce il cambio di scala"""
        # Converti dal nome display al nome interno se necessario
        scale_internal = self.get_scale_internal_name(scale_display)

        if self.controller.set_scale(scale_internal):
            # Usa la chiave di traduzione con placeholder
            base_msg = self.controller.tr('ui.scale_changed', 'Scala cambiata in {scale}')
            message = base_msg.replace('{scale}', scale_display)
            self.feedback_label.setText(message)
            self.feedback_label.setStyleSheet("color: blue;")
            self.update_display()

    def get_scale_internal_name(self, display_name: str):
        """Converte il nome display nel nome interno della scala"""
        # Usa il metodo del controller per la conversione
        return self.controller.music_model.convert_scale_display_to_internal(display_name)

    @pyqtSlot()
    def on_start_exercise(self):
        """Avvia una nuova sessione di esercizi continui"""
        info("Avvio nuovo esercizio")
        length = self.length_spin.value()
        sequence = self.controller.start_exercise(length)
        debug(f"Sequenza generata: {sequence}")

        self.stop_button.setEnabled(True)
        self.feedback_label.setText(self.tr("ui.session_started"))
        self.feedback_label.setStyleSheet("color: blue;")

        self.update_display()

    @pyqtSlot()
    def on_stop_exercise(self):
        """Ferma la sessione corrente e mostra le statistiche"""
        if not self.controller.get_current_degree():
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
        # Resetta grado a "Grado:" (senza valore)
        self.degree_label.setText(self.controller.tr('ui.degree', 'Grado:'))

        # Resetta sequenza a "Sequenza: --"
        self.sequence_label.setText(self.controller.tr('ui.sequence', 'Sequenza: --'))
        self.sequence_label.setTextFormat(Qt.TextFormat.PlainText)  # Rimuovi rich text

        # Resetta progress bar
        self.progress_bar.setValue(0)

        # Resetta punteggio
        self.score_label.setText(self.controller.tr('ui.correct', 'Corrette: 0/0 (0%)'))

        # Resetta feedback
        self.feedback_label.setText(self.tr("ui.session_ended"))
        self.feedback_label.setStyleSheet("color: blue;")

    @pyqtSlot(str)
    def on_note_clicked(self, note: str):
        """Gestisce il click su una nota"""
        debug(f"Nota cliccata: {note}")

        if not self.controller.get_current_degree():
            self.feedback_label.setText(self.tr("ui.start_exercise_first"))
            self.feedback_label.setStyleSheet("color: red;")
            return

        # if self.controller.is_exercise_complete():
        #     self.feedback_label.setText(self.tr("ui.exercise_completed"))
        #     self.feedback_label.setStyleSheet("color: green;")
        #     return

        # Salva il grado corrente PRIMA di verificare la risposta
        current_degree = self.controller.get_current_degree()
        debug(f"Grado corrente: {current_degree}")
        debug(f"Nota corretta attesa: {self.controller.get_current_note()}")

        # Verifica la risposta
        is_correct, correct_note = self.controller.check_answer(note)

        # Aggiorna display
        self.update_display()

        # Mostra feedback usando il grado salvato
        if is_correct:
            # Usa la chiave di traduzione con placeholder
            base_msg = self.controller.tr('ui.correct_answer', 'Corretto! {note} è il grado {degree}')
            message = base_msg.replace('{note}', note).replace('{degree}', str(current_degree))
            self.feedback_label.setText(message)
            self.feedback_label.setStyleSheet("color: green;")

            # Se l'esercizio è completo, aspetta 2 secondi prima di generare nuova sequenza
            if self.controller.is_exercise_complete():
                info("Esercizio completato, attesa 2 secondi prima di nuova sequenza")
                QTimer.singleShot(2000, self._generate_new_sequence)
                return
        else:
            # Usa la chiave di traduzione con placeholder
            base_msg = self.controller.tr('ui.wrong_answer', 'Sbagliato! Il grado {degree} è {note}')
            message = base_msg.replace('{degree}', str(current_degree)).replace('{note}', correct_note)
            self.feedback_label.setText(message)
            self.feedback_label.setStyleSheet("color: red;")

            # AGGIUNGI: Anche per risposte sbagliate, se l'esercizio è completo
            if self.controller.is_exercise_complete():
                info("Esercizio completato con risposta sbagliata, attesa 2 secondi")
                QTimer.singleShot(2000, self._generate_new_sequence)
                return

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
        debug(f"update_display chiamato - grado: {self.controller.get_current_degree()}")

        # Aggiorna grado corrente
        current_degree = self.controller.get_current_degree()

        if current_degree:
            base_msg = self.controller.tr('ui.degree_with_value', 'Grado: {degree}')
            self.degree_label.setText(base_msg.replace('{degree}', str(current_degree)))
        else:
            self.degree_label.setText(self.controller.tr('ui.degree', 'Grado:'))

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
            seq_parts = []
            for i, degree in enumerate(sequence):
                degree_str = str(degree)

                # Applica stili in base allo stato
                if i < len(answers) and answers[i] is not None:
                    # Grado già risposto
                    if answers[i] is True:  # Corretto
                        seq_parts.append(f'<span style="color: #51CF66;">{degree_str}</span>')
                    elif answers[i] is False:  # Sbagliato
                        seq_parts.append(f'<span style="color: #FF6B6B;">{degree_str}</span>')
                    else:
                        seq_parts.append(f'<span style="color: #868E96;">{degree_str}</span>')
                elif i == self.controller.get_current_position():
                    # Grado corrente (da indovinare)
                    seq_parts.append(f'<span style="font-weight: bold; color: #339AF0;">{degree_str}</span>')
                else:
                    # Grado futuro (non ancora raggiunto)
                    seq_parts.append(f'<span style="color: #868E96;">{degree_str}</span>')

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