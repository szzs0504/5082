# profile_widget.py - Line profile display widget
from PyQt5.QtWidgets import QWidget
from PyQt5.QtCore import Qt, QPointF
from PyQt5.QtGui import QPainter, QPen, QBrush, QColor, QPixmap, QImage


class ProfileWidget(QWidget):
    """Widget for displaying line profile (horizontal projection of image)"""

    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumWidth(150)
        self.setMaximumWidth(200)
        self.setStyleSheet("background-color: black;")

        self._profile_data = None
        self._min_val = 0
        self._max_val = 1

    def update_profile(self, image_array):
        """Update profile with vertical sum of image (rotated 90 degrees)"""
        if image_array is None:
            self._profile_data = None
            self.update()
            return

        try:
            # Calculate vertical projection (sum of each row)
            # This gives us the intensity profile along Y axis
            if len(image_array.shape) == 2:
                # Grayscale image - sum each row
                self._profile_data = image_array.sum(axis=1)
            else:
                # RGB image - sum all channels
                self._profile_data = image_array.sum(axis=2).sum(axis=1)

            # Update min/max for scaling
            if len(self._profile_data) > 0:
                self._min_val = float(self._profile_data.min())
                self._max_val = float(self._profile_data.max())
                if self._max_val == self._min_val:
                    self._max_val = self._min_val + 1

            self.update()
        except Exception as e:
            print(f"[PROFILE] Error updating profile: {e}")

    def paintEvent(self, event):
        """Paint the profile curve vertically (Y axis on left)"""
        super().paintEvent(event)
        if self._profile_data is None or len(self._profile_data) == 0:
            return

        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)

        w = self.width()
        h = self.height()

        # Draw background
        painter.fillRect(0, 0, w, h, QColor(20, 20, 20))

        # Draw grid lines (horizontal)
        painter.setPen(QColor(60, 60, 60))
        for i in range(5):
            y = int(h * i / 5)
            painter.drawLine(0, y, w, y)

        # Calculate points - vertical orientation
        # Y axis on left, X axis shows intensity
        n = len(self._profile_data)
        points = []
        for i, val in enumerate(self._profile_data):
            # Y position (image row index, from top to bottom)
            y = int(i * h / n)
            # X position (intensity value, from left to right)
            normalized = (val - self._min_val) / (self._max_val - self._min_val)
            x = int(normalized * w)
            points.append(QPointF(x, y))

        # Draw filled curve
        if len(points) > 1:
            painter.setPen(QPen(QColor(0, 255, 100), 1))
            painter.setBrush(QBrush(QColor(0, 255, 100, 50)))
            poly = [QPointF(0, 0)] + points + [QPointF(0, h)]
            painter.drawPolygon(poly)

            # Draw line
            painter.setPen(QPen(QColor(0, 255, 100), 2))
            painter.drawPolyline(points)

        # Draw scale labels
        painter.setPen(QColor(150, 150, 150))
        font = painter.font()
        font.setPointSize(8)
        painter.setFont(font)
        painter.drawText(5, 15, f"Top: 0")
        painter.drawText(5, h - 5, f"Bot: {n}")
        painter.drawText(w - 40, 15, f"Mx:{self._max_val:.0f}")
        painter.drawText(w - 40, h - 5, f"Mn:{self._min_val:.0f}")
