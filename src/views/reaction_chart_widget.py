"""
Widget per il grafico a barre dei tempi di reazione per nota
"""
from typing import Dict, Optional
from PyQt6.QtWidgets import QWidget, QSizePolicy
from PyQt6.QtGui import QPainter, QPen, QColor, QFont, QBrush
from PyQt6.QtCore import Qt, QRectF


class ReactionChartWidget(QWidget):
    """Grafico a barre orizzontali: per ogni nota, barra media + barra totale"""

    def __init__(self, parent=None):
        super().__init__(parent)
        self._stats: Dict[str, dict] = {}
        self._note_order: list = []
        self._use_english: bool = False
        self._trumpet_model = None
        self.setMinimumHeight(200)
        self.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Expanding)

    def set_data(self, stats: Dict[str, dict], note_order: list,
                 trumpet_model, use_english: bool = False):
        """Imposta i dati da visualizzare

        Args:
            stats: {note: {'count', 'total', 'average'}}
            note_order: ordine delle note (dal grave all'acuto)
            trumpet_model: per convertire i nomi in display
            use_english: notazione
        """
        self._stats = stats
        self._note_order = note_order
        self._trumpet_model = trumpet_model
        self._use_english = use_english
        # Altezza dinamica in base al numero di note
        self.setMinimumHeight(max(200, 40 + len(note_order) * 28))
        self.update()

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.setRenderHint(QPainter.RenderHint.Antialiasing)

        w = self.width()
        h = self.height()

        # Sfondo
        painter.fillRect(self.rect(), Qt.GlobalColor.transparent)

        if not self._note_order:
            painter.setPen(QPen(QColor("#868E96")))
            painter.setFont(QFont("Arial", 11))
            painter.drawText(self.rect(), Qt.AlignmentFlag.AlignCenter,
                             "Nessun dato di tempo di reazione disponibile")
            painter.end()
            return

        # Colori
        color_avg = QColor("#339AF0")   # blu per la media
        color_total = QColor("#51CF66")  # verde per il totale
        color_text = self.palette().color(self.foregroundRole())
        if not color_text.isValid() or color_text.alpha() == 0:
            color_text = QColor("#212529")
        color_grid = QColor("#DEE2E6")

        # Layout
        label_width = 60
        chart_left = label_width + 10
        chart_right = w - 20
        chart_width = chart_right - chart_left
        row_height = 28
        bar_height = 9
        top_margin = 30

        # Calcola il massimo per scalare le barre
        max_total = 0.0
        max_avg = 0.0
        for note in self._note_order:
            s = self._stats.get(note)
            if s:
                max_total = max(max_total, s['total'])
                max_avg = max(max_avg, s['average'])
        if max_total <= 0:
            max_total = 1.0
        if max_avg <= 0:
            max_avg = 1.0

        # Legenda in alto
        painter.setFont(QFont("Arial", 9))
        painter.setPen(QPen(color_text))
        legend_y = 8
        painter.fillRect(chart_left, legend_y, 12, 10, color_avg)
        painter.drawText(chart_left + 16, legend_y + 9, "Media (s)")
        painter.fillRect(chart_left + 100, legend_y, 12, 10, color_total)
        painter.drawText(chart_left + 116, legend_y + 9, "Totale (s)")

        # Disegna ogni nota
        for i, note in enumerate(self._note_order):
            y = top_margin + i * row_height
            s = self._stats.get(note)

            # Label nota
            if self._trumpet_model is not None:
                note_display = self._trumpet_model.note_to_display(note, self._use_english)
            else:
                note_display = note
            painter.setFont(QFont("Arial", 10, QFont.Weight.Bold))
            painter.setPen(QPen(color_text))
            painter.drawText(QRectF(0, y, label_width, row_height),
                             Qt.AlignmentFlag.AlignRight | Qt.AlignmentFlag.AlignVCenter,
                             note_display)

            # Linea di base
            painter.setPen(QPen(color_grid))
            painter.drawLine(chart_left, y + row_height - 2,
                             chart_right, y + row_height - 2)

            if not s or s['count'] == 0:
                # Nessun dato: mostra un trattino
                painter.setPen(QPen(QColor("#ADB5BD")))
                painter.setFont(QFont("Arial", 9))
                painter.drawText(QRectF(chart_left, y, chart_width, row_height),
                                 Qt.AlignmentFlag.AlignLeft | Qt.AlignmentFlag.AlignVCenter,
                                 "—")
                continue

            # Barra media (in alto nella riga)
            avg_w = (s['average'] / max_avg) * chart_width
            painter.fillRect(QRectF(chart_left, y + 3, avg_w, bar_height), color_avg)

            # Barra totale (in basso nella riga)
            total_w = (s['total'] / max_total) * chart_width
            painter.fillRect(QRectF(chart_left, y + 3 + bar_height + 2, total_w, bar_height),
                             color_total)

            # Valori testuali a destra della barra
            painter.setFont(QFont("Arial", 8))
            painter.setPen(QPen(color_text))
            painter.drawText(QRectF(chart_left + avg_w + 4, y + 1, 80, bar_height + 4),
                             Qt.AlignmentFlag.AlignLeft | Qt.AlignmentFlag.AlignVCenter,
                             f"{s['average']:.2f}s")
            painter.drawText(QRectF(chart_left + total_w + 4, y + 3 + bar_height + 2, 80, bar_height + 4),
                             Qt.AlignmentFlag.AlignLeft | Qt.AlignmentFlag.AlignVCenter,
                             f"{s['total']:.1f}s")

        painter.end()
