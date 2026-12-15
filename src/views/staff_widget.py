"""
Widget per la visualizzazione di una nota sul pentagramma
"""
from typing import Optional
from PyQt6.QtWidgets import QWidget, QSizePolicy
from PyQt6.QtGui import QPainter, QPen, QColor, QFont, QBrush, QPainterPath
from PyQt6.QtCore import Qt, QRectF, QPointF


# Posizione verticale delle note sul pentagramma (in unità di "spazio")
# 0 = linea più bassa (E4), ogni +1 = una posizione in su (linea o spazio)
# Il pentagramma ha 5 linee: E4, G4, B4, D5, F5 (posizioni 0, 2, 4, 6, 8)
# Gli spazi sono: F4, A4, C5, E5 (posizioni 1, 3, 5, 7)
# Le note fuori dal pentagramma usano linee aggiuntive (ledger lines)
NOTE_TO_STAFF_POSITION = {
    # Ottava bassa
    "C4": -2,   # Do centrale: 2 posizioni sotto il pentagramma (2 ledger lines)
    "C#4": -2,
    "D4": -1,   # 1 posizione sotto (1 ledger line)
    "D#4": -1,
    "E4": 0,    # linea più bassa
    "F4": 1,    # primo spazio
    "F#4": 1,
    "G4": 2,    # seconda linea
    "G#4": 2,
    "A4": 3,    # secondo spazio
    "A#4": 3,
    "B4": 4,    # terza linea (centrale)
    # Ottava media
    "C5": 5,    # terzo spazio
    "C#5": 5,
    "D5": 6,    # quarta linea
    "D#5": 6,
    "E5": 7,    # quarto spazio
    "F5": 8,    # quinta linea (più alta)
    "F#5": 8,
    "G5": 9,    # sopra il pentagramma (1 posizione)
    "G#5": 9,
    "A5": 10,   # 1 ledger line sopra
    "A#5": 10,
    "B5": 11,   # sopra la prima ledger line
    # Ottava alta
    "C6": 12,   # 2 ledger lines sopra
}


class StaffWidget(QWidget):
    """Widget che disegna una nota sul pentagramma (chiave di violino)"""

    def __init__(self, parent=None):
        super().__init__(parent)
        self._note: Optional[str] = None
        self.setMinimumSize(220, 160)
        self.setSizePolicy(QSizePolicy.Policy.Fixed, QSizePolicy.Policy.Fixed)

    def set_note(self, note: Optional[str]):
        """Imposta la nota da visualizzare (formato interno, es. 'C4', 'C#4')"""
        self._note = note
        self.update()

    def clear(self):
        """Rimuove la nota visualizzata"""
        self._note = None
        self.update()

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.setRenderHint(QPainter.RenderHint.Antialiasing)

        w = self.width()
        h = self.height()

        # Colore di sfondo trasparente (usa il tema)
        painter.fillRect(self.rect(), Qt.GlobalColor.transparent)

        # Geometria del pentagramma
        # 5 linee, spaziatura = line_gap
        line_gap = 12  # pixel tra due linee adiacenti
        staff_height = line_gap * 4  # 4 spazi tra 5 linee
        staff_top = (h - staff_height) // 2
        staff_left = 50
        staff_right = w - 20

        # Colore del tratto (adattivo al tema)
        pen_color = self.palette().color(self.foregroundRole())
        if not pen_color.isValid() or pen_color.alpha() == 0:
            pen_color = QColor("#212529")

        pen = QPen(pen_color)
        pen.setWidth(1)
        painter.setPen(pen)

        # Disegna le 5 linee del pentagramma
        for i in range(5):
            y = staff_top + i * line_gap
            painter.drawLine(staff_left, y, staff_right, y)

        # Disegna la chiave di violino (semplificata: una "G" stilizzata)
        self._draw_treble_clef(painter, staff_left - 30, staff_top, line_gap, pen_color)

        # Disegna la nota se presente
        if self._note and self._note in NOTE_TO_STAFF_POSITION:
            self._draw_note(painter, self._note, staff_left, staff_right,
                            staff_top, line_gap, pen_color)

        painter.end()

    def _draw_treble_clef(self, painter: QPainter, x: int, staff_top: int,
                          line_gap: int, color: QColor):
        """Disegna una chiave di violino semplificata"""
        # Usa il carattere Unicode per la chiave di violino (U+1D11E)
        # Fallback: disegna una "G" stilizzata
        font = QFont("Arial", int(line_gap * 2.2))
        font.setBold(True)
        painter.setFont(font)
        painter.setPen(QPen(color))
        # La chiave di violino si estende dal basso (sotto la prima linea)
        # all'alto (sopra la quinta linea)
        clef_rect = QRectF(x, staff_top - line_gap * 1.5,
                           line_gap * 3, line_gap * 7)
        painter.drawText(clef_rect, Qt.AlignmentFlag.AlignCenter, "𝄞")

    def _draw_note(self, painter: QPainter, note: str, staff_left: int,
                   staff_right: int, staff_top: int, line_gap: int,
                   color: QColor):
        """Disegna la nota sul pentagramma"""
        position = NOTE_TO_STAFF_POSITION[note]

        # Posizione verticale: position 0 = linea più bassa (staff_top + 4*line_gap)
        # position 8 = linea più alta (staff_top)
        # Quindi y = staff_top + (8 - position) * (line_gap / 2)
        y = staff_top + (8 - position) * (line_gap / 2)

        # Posizione orizzontale: centro del pentagramma
        x = (staff_left + staff_right) / 2 + 20

        # Raggio della testa della nota
        note_radius = line_gap * 0.55

        # Disegna eventuali linee aggiuntive (ledger lines)
        # Ledger lines per posizioni < 0 (sotto) o > 8 (sopra)
        ledger_pen = QPen(color)
        ledger_pen.setWidth(1)
        painter.setPen(ledger_pen)

        if position < 0:
            # Ledger lines sotto il pentagramma: posizioni -2, -4, ...
            # (posizione -1 è uno spazio, non ha ledger line)
            ledger_pos = -2
            while ledger_pos >= position:
                ly = staff_top + (8 - ledger_pos) * (line_gap / 2)
                painter.drawLine(int(x - note_radius * 1.8), int(ly),
                                 int(x + note_radius * 1.8), int(ly))
                ledger_pos -= 2
        elif position > 8:
            # Ledger lines sopra il pentagramma: posizioni 10, 12, ...
            ledger_pos = 10
            while ledger_pos <= position:
                ly = staff_top + (8 - ledger_pos) * (line_gap / 2)
                painter.drawLine(int(x - note_radius * 1.8), int(ly),
                                 int(x + note_radius * 1.8), int(ly))
                ledger_pos += 2

        # Disegna la testa della nota (ellisse inclinata)
        painter.setPen(QPen(color))
        painter.setBrush(QBrush(color))
        painter.save()
        painter.translate(x, y)
        painter.rotate(-20)
        painter.drawEllipse(QPointF(0, 0), note_radius, note_radius * 0.75)
        painter.restore()

        # Disegna il gambo (verso l'alto se la nota è sotto la linea centrale,
        # verso il basso se sopra)
        stem_pen = QPen(color)
        stem_pen.setWidth(2)
        painter.setPen(stem_pen)
        stem_length = line_gap * 3.5
        if position < 4:
            # Gambo verso l'alto (a destra della testa)
            stem_x = x + note_radius * 0.9
            painter.drawLine(int(stem_x), int(y),
                             int(stem_x), int(y - stem_length))
        else:
            # Gambo verso il basso (a sinistra della testa)
            stem_x = x - note_radius * 0.9
            painter.drawLine(int(stem_x), int(y),
                             int(stem_x), int(y + stem_length))

        # Disegna il diesis se presente
        if '#' in note:
            sharp_font = QFont("Arial", int(line_gap * 1.6))
            sharp_font.setBold(True)
            painter.setFont(sharp_font)
            painter.setPen(QPen(color))
            sharp_rect = QRectF(x - note_radius * 3.5, y - line_gap * 1.2,
                                line_gap * 1.5, line_gap * 2.4)
            painter.drawText(sharp_rect, Qt.AlignmentFlag.AlignCenter, "♯")
