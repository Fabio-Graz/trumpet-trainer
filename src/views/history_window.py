"""
Finestra per visualizzare lo storico degli esercizi
"""
from PyQt6.QtWidgets import (
    QMainWindow, QWidget, QVBoxLayout, QHBoxLayout, 
    QLabel, QPushButton, QTableWidget, QTableWidgetItem,
    QHeaderView, QMessageBox, QScrollArea, QTextEdit
)
from PyQt6.QtCore import Qt, pyqtSlot
from PyQt6.QtGui import QFont, QColor
from src.models.exercise_model import ExerciseResult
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
        
        self.close_button = QPushButton("Chiudi")
        self.close_button.clicked.connect(self.close)
        self.close_button.setFont(QFont('Arial', 12))
        self.close_button.setFixedHeight(40)
        
        self.clear_button = QPushButton("Pulisci Storico")
        self.clear_button.clicked.connect(self.clear_history)
        self.clear_button.setFont(QFont('Arial', 12))
        self.clear_button.setFixedHeight(40)
        
        button_layout.addWidget(self.clear_button)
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
        """Mostra i dettagli di un esercizio"""
        details_text = f"""
        <h3>Dettagli Esercizio</h3>
        <p><b>Data:</b> {result.timestamp.strftime("%d/%m/%Y %H:%M:%S")}</p>
        <p><b>Sequenza:</b> {self._format_sequence(result.sequence, result.answers)}</p>
        <p><b>Punteggio:</b> {result.score}/{result.total} ({result.percentage:.1f}%)</p>
        <p><b>Tempo impiegato:</b> {result.duration:.1f} secondi</p>
        """

        dialog = QMessageBox(self)
        dialog.setWindowTitle("Dettagli Esercizio")
        dialog.setTextFormat(Qt.TextFormat.RichText)
        dialog.setText(details_text)
        dialog.setStandardButtons(QMessageBox.StandardButton.Ok)
        dialog.exec()
