"""
Finestra per visualizzare lo storico degli esercizi
"""
from PyQt6.QtWidgets import (
    QMainWindow, QWidget, QVBoxLayout, QHBoxLayout,
    QLabel, QPushButton, QTableWidget, QTableWidgetItem,
    QHeaderView, QMessageBox, QScrollArea, QTextEdit, QDialog
)
from PyQt6.QtCore import Qt, pyqtSlot
from PyQt6.QtGui import QFont, QColor
from src.models.exercise_model import ExerciseResult
from src.views.reaction_chart_widget import ReactionChartWidget
from src.utils.constants import *

class HistoryWindow(QMainWindow):
    """Finestra che mostra lo storico degli esercizi"""
    
    def __init__(self, controller, parent=None):
        super().__init__(parent)
        self.controller = controller
        self.init_ui()
        self.load_history()
        
    def init_ui(self):
        """Inizializza l'interfaccia"""
        self.setWindowTitle("Storico Esercizi - Trumpet Trainer")
        self.setGeometry(150, 150, 1000, 600)
        
        # Widget centrale
        central_widget = QWidget()
        self.setCentralWidget(central_widget)
        
        # Layout principale
        main_layout = QVBoxLayout(central_widget)
        main_layout.setSpacing(10)
        main_layout.setContentsMargins(20, 20, 20, 20)
        
        # Titolo
        title_label = QLabel("Storico Esercizi")
        title_label.setFont(QFont('Arial', 18, QFont.Weight.Bold))
        title_label.setAlignment(Qt.AlignmentFlag.AlignCenter)
        main_layout.addWidget(title_label)
        
        # Tabella risultati
        self.table = QTableWidget()
        self.table.setColumnCount(7)
        self.table.setHorizontalHeaderLabels([
            "Data/Ora",
            "Tipo",
            "Sequenza",
            "Punteggio",
            "Percentuale",
            "Tempo (s)",
            "Dettagli"
        ])
        
        # Configura header
        header = self.table.horizontalHeader()
        header.setSectionResizeMode(0, QHeaderView.ResizeMode.ResizeToContents)  # Data
        header.setSectionResizeMode(1, QHeaderView.ResizeMode.ResizeToContents)  # Scala
        header.setSectionResizeMode(2, QHeaderView.ResizeMode.Stretch)          # Sequenza
        header.setSectionResizeMode(3, QHeaderView.ResizeMode.ResizeToContents)  # Punteggio
        header.setSectionResizeMode(4, QHeaderView.ResizeMode.ResizeToContents)  # Percentuale
        header.setSectionResizeMode(5, QHeaderView.ResizeMode.ResizeToContents)  # Tempo
        header.setSectionResizeMode(6, QHeaderView.ResizeMode.ResizeToContents)  # Dettagli
        
        self.table.setAlternatingRowColors(True)
        self.table.setFont(QFont('Arial', 10))
        
        main_layout.addWidget(self.table)
        
        # Pulsanti
        button_layout = QHBoxLayout()

        self.chart_button = QPushButton("Grafico tempi di reazione")
        self.chart_button.clicked.connect(self.show_reaction_chart)
        self.chart_button.setFont(QFont('Arial', 12))
        self.chart_button.setFixedHeight(40)

        self.close_button = QPushButton("Chiudi")
        self.close_button.clicked.connect(self.close)
        self.close_button.setFont(QFont('Arial', 12))
        self.close_button.setFixedHeight(40)

        self.clear_button = QPushButton("Pulisci Storico")
        self.clear_button.clicked.connect(self.clear_history)
        self.clear_button.setFont(QFont('Arial', 12))
        self.clear_button.setFixedHeight(40)

        button_layout.addWidget(self.clear_button)
        button_layout.addWidget(self.chart_button)
        button_layout.addStretch()
        button_layout.addWidget(self.close_button)

        main_layout.addLayout(button_layout)
        
    def load_history(self):
        """Carica lo storico degli esercizi"""
        history = self.controller.get_exercise_history()
        self.table.setRowCount(len(history))
        
        for row, result in enumerate(reversed(history)):  # Mostra i più recenti prima
            # Data/Ora
            date_item = QTableWidgetItem(result.timestamp.strftime("%d/%m/%Y %H:%M"))
            date_item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
            self.table.setItem(row, 0, date_item)
            
            # Tipo (legacy field 'scale' — ora contiene 'trumpet')
            scale_item = QTableWidgetItem(result.scale)
            scale_item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
            self.table.setItem(row, 1, scale_item)
            
            # Sequenza (colorata)
            seq_text = self._format_sequence(result.sequence, result.answers)
            seq_item = QTableWidgetItem()
            seq_item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
            self.table.setItem(row, 2, seq_item)
            # Per il testo formattato HTML, usiamo un widget personalizzato
            seq_label = QLabel(seq_text)
            seq_label.setTextFormat(Qt.TextFormat.RichText)
            seq_label.setAlignment(Qt.AlignmentFlag.AlignCenter)
            self.table.setCellWidget(row, 2, seq_label)
            
            # Punteggio
            score_item = QTableWidgetItem(f"{result.score}/{result.total}")
            score_item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
            self.table.setItem(row, 3, score_item)
            
            # Percentuale
            perc_item = QTableWidgetItem(f"{result.percentage:.1f}%")
            perc_item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
            
            # Colora la percentuale in base al risultato
            if result.percentage >= 80:
                perc_item.setForeground(QColor("#51CF66"))  # Verde
            elif result.percentage >= 60:
                perc_item.setForeground(QColor("#FCC419"))  # Giallo
            else:
                perc_item.setForeground(QColor("#FF6B6B"))  # Rosso
                
            self.table.setItem(row, 4, perc_item)
            
            # Tempo
            time_item = QTableWidgetItem(f"{result.duration:.1f}")
            time_item.setTextAlignment(Qt.AlignmentFlag.AlignCenter)
            self.table.setItem(row, 5, time_item)
            
            # Dettagli (pulsante)
            details_button = QPushButton("Visualizza")
            details_button.clicked.connect(lambda checked, r=result: self.show_details(r))
            details_button.setFont(QFont('Arial', 10))
            self.table.setCellWidget(row, 6, details_button)
    
    def _format_sequence(self, sequence: list, answers: list) -> str:
        """Formatta la sequenza con colori HTML"""
        parts = []
        for i, note in enumerate(sequence):
            # Le note sono salvate in formato interno (es. 'C4', 'C#4').
            # Le convertiamo in formato di visualizzazione.
            note_str = self.controller.trumpet_model.note_to_display(
                note, self.controller.use_english_notation
            )

            if i < len(answers) and answers[i] is not None:
                if answers[i]:  # Corretto
                    parts.append(f'<span style="color: #51CF66; font-weight: bold;">{note_str}</span>')
                else:  # Sbagliato
                    parts.append(f'<span style="color: #FF6B6B; font-weight: bold;">{note_str}</span>')
            else:
                parts.append(f'<span style="color: #868E96;">{note_str}</span>')

        return " ".join(parts)
    
    @pyqtSlot()
    def clear_history(self):
        """Pulisce lo storico"""
        reply = QMessageBox.question(
            self, 
            "Conferma",
            "Vuoi davvero cancellare tutto lo storico?",
            QMessageBox.StandardButton.Yes | QMessageBox.StandardButton.No,
            QMessageBox.StandardButton.No
        )
        
        if reply == QMessageBox.StandardButton.Yes:
            # Usa il controller per pulire lo storico
            self.controller.clear_exercise_history()
            
            # Aggiorna la tabella
            self.table.setRowCount(0)
            
            QMessageBox.information(
                self,
                "Storico",
                "Storico degli esercizi cancellato con successo."
            )
    
    @pyqtSlot()
    def show_details(self, result: ExerciseResult):
        """Mostra i dettagli di un esercizio, inclusi i tempi di reazione per nota"""
        # Costruisci la tabella dei tempi di reazione per nota
        reaction_html = ""
        if result.reaction_times:
            rows = []
            for i, note in enumerate(result.sequence):
                note_display = self.controller.trumpet_model.note_to_display(
                    note, self.controller.use_english_notation
                )
                rt = result.reaction_times[i] if i < len(result.reaction_times) else None
                answer = result.answers[i] if i < len(result.answers) else None
                if answer is True:
                    color = "#51CF66"
                    mark = "✓"
                elif answer is False:
                    color = "#FF6B6B"
                    mark = "✗"
                else:
                    color = "#868E96"
                    mark = "—"
                rt_str = f"{rt:.2f}s" if rt is not None else "—"
                rows.append(
                    f'<tr>'
                    f'<td style="padding:2px 8px; color:{color}; font-weight:bold;">{mark}</td>'
                    f'<td style="padding:2px 8px;">{note_display}</td>'
                    f'<td style="padding:2px 8px; text-align:right;">{rt_str}</td>'
                    f'</tr>'
                )
            reaction_html = (
                '<p><b>Tempi di reazione per nota:</b></p>'
                '<table style="border-collapse:collapse;">'
                '<tr><th></th><th style="padding:2px 8px;">Nota</th>'
                '<th style="padding:2px 8px;">Tempo</th></tr>'
                + "".join(rows) +
                '</table>'
            )

        details_text = f"""
        <h3>Dettagli Esercizio</h3>
        <p><b>Data:</b> {result.timestamp.strftime("%d/%m/%Y %H:%M:%S")}</p>
        <p><b>Sequenza:</b> {self._format_sequence(result.sequence, result.answers)}</p>
        <p><b>Punteggio:</b> {result.score}/{result.total} ({result.percentage:.1f}%)</p>
        <p><b>Tempo impiegato:</b> {result.duration:.1f} secondi</p>
        {reaction_html}
        """

        dialog = QMessageBox(self)
        dialog.setWindowTitle("Dettagli Esercizio")
        dialog.setTextFormat(Qt.TextFormat.RichText)
        dialog.setText(details_text)
        dialog.setStandardButtons(QMessageBox.StandardButton.Ok)
        dialog.exec()

    @pyqtSlot()
    def show_reaction_chart(self):
        """Mostra il grafico a barre dei tempi di reazione per nota"""
        stats = self.controller.exercise_model.get_reaction_stats_by_note()
        if not stats:
            QMessageBox.information(
                self, "Grafico tempi di reazione",
                "Nessun dato di tempo di reazione disponibile.\n"
                "Completa almeno un esercizio per vedere il grafico."
            )
            return

        # Ordine delle note: usa l'ordine del trumpet_model filtrato alle note con dati
        all_notes = self.controller.trumpet_model.get_all_notes()
        note_order = [n for n in all_notes if n in stats]

        dialog = QDialog(self)
        dialog.setWindowTitle("Tempi di reazione per nota")
        dialog.resize(700, 500)
        layout = QVBoxLayout(dialog)

        title = QLabel("Tempi di reazione per nota (media e totale)")
        title.setFont(QFont('Arial', 14, QFont.Weight.Bold))
        title.setAlignment(Qt.AlignmentFlag.AlignCenter)
        layout.addWidget(title)

        chart = ReactionChartWidget()
        chart.set_data(
            stats, note_order,
            self.controller.trumpet_model,
            self.controller.use_english_notation
        )

        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        scroll.setWidget(chart)
        layout.addWidget(scroll)

        close_btn = QPushButton("Chiudi")
        close_btn.clicked.connect(dialog.accept)
        close_btn.setFixedHeight(36)
        layout.addWidget(close_btn)

        dialog.exec()
