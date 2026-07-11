# preview_widget.py
# Image preview widget with optimized real-time display

import sys
import numpy as np
from PyQt5.QtWidgets import QWidget, QLabel, QVBoxLayout
from PyQt5.QtCore import Qt, QSize
from PyQt5.QtGui import QPixmap, QImage, QFont


def debug(msg):
    """Print debug message immediately"""
    print(msg, flush=True)


class PreviewWidget(QWidget):
    """Widget for displaying camera image preview with statistics overlay"""

    def __init__(self, parent=None):
        super().__init__(parent)

        # Image display using QLabel with QPixmap
        self._image_label = QLabel()
        self._image_label.setAlignment(Qt.AlignCenter)
        self._image_label.setMinimumSize(640, 480)
        self._image_label.setStyleSheet("background-color: white;")

        # Statistics label
        self._stats_label = QLabel()
        self._stats_label.setFont(QFont("Consolas", 10))
        self._stats_label.setStyleSheet("color: white; background-color: rgba(0,0,0,180); padding: 5px;")

        # Layout
        layout = QVBoxLayout(self)
        layout.addWidget(self._image_label, 1)
        layout.addWidget(self._stats_label)

        # Image data
        self._fps = 0.0
        self._frame_count = 0
        self._min_value = 0.0
        self._mean_value = 0.0
        self._max_value = 0.0
        self._width = 0
        self._height = 0

        # Pre-allocated buffer for normalization (fixed range for 14-bit: 0-16383)
        self._norm_buffer = None
        self._current_h = 0
        self._current_w = 0

        # Cached scaled pixmap
        self._scaled_pixmap = None
        self._last_label_size = QSize(0, 0)

        # Stats display
        self._update_stats_display()

    def update_image(self, image_array, min_value=None, mean_value=None, max_value=None):
        """Update displayed image - optimized for real-time performance

        Args:
            image_array: numpy array (H, W) or (H, W, 3)
            min_value: optional min gray value
            mean_value: optional mean gray value
            max_value: optional max gray value
        """
        debug("[PREVIEW] update_image ENTRY")

        if image_array is None:
            debug("[PREVIEW] image_array is None - returning")
            return

        debug(f"[PREVIEW] shape={image_array.shape}, dtype={image_array.dtype}")

        h, w = image_array.shape[:2]
        self._height, self._width = h, w

        if min_value is not None:
            self._min_value = min_value
        if mean_value is not None:
            self._mean_value = mean_value
        if max_value is not None:
            self._max_value = max_value

        # Convert to QImage - normalize to 0-255 for display
        if len(image_array.shape) == 2:
            # Ensure input is contiguous before processing
            if not image_array.flags['C_CONTIGUOUS']:
                image_array = np.ascontiguousarray(image_array)

            if self._norm_buffer is None or self._current_h != h or self._current_w != w:
                self._norm_buffer = np.empty((h, w), dtype=np.uint8)
                self._current_h = h
                self._current_w = w
                debug("[PREVIEW] Created new norm_buffer")

            # Min-max auto-contrast stretch to 0-255
            raw_min = min_value if min_value is not None else image_array.min()
            raw_max = max_value if max_value is not None else image_array.max()
            if raw_max > raw_min:
                # Linear stretch from [raw_min, raw_max] to [0, 255]
                scale = 255.0 / (raw_max - raw_min)
                temp = (image_array.astype(np.float32) - raw_min) * scale
                np.clip(temp, 0, 255, out=temp)
                self._norm_buffer[:] = temp.astype(np.uint8)
            else:
                self._norm_buffer.fill(0 if raw_max == 0 else 255)
            image_bytes = self._norm_buffer.tobytes()
            qimage = QImage(image_bytes, w, h, w, QImage.Format_Grayscale8)
        else:
            arr = np.ascontiguousarray(image_array.astype(np.uint8))
            image_bytes = arr.tobytes()
            qimage = QImage(image_bytes, w, h, w * 3, QImage.Format_RGB888)

        if qimage.isNull():
            debug("[PREVIEW] QImage is NULL!")
            return

        # Create pixmap
        pixmap = QPixmap.fromImage(qimage)
        debug(f"[PREVIEW] pixmap created: {pixmap.size()}")

        # Scale pixmap to fit label while keeping aspect ratio
        label_size = self._image_label.size()
        debug(f"[PREVIEW] label_size: {label_size.width()} x {label_size.height()}")
        if label_size.width() > 0 and label_size.height() > 0:
            scaled_pixmap = pixmap.scaled(label_size, Qt.KeepAspectRatio, Qt.SmoothTransformation)
            self._image_label.setPixmap(scaled_pixmap)
            debug(f"[PREVIEW] setPixmap (scaled): {scaled_pixmap.size()}")
        else:
            self._image_label.setPixmap(pixmap)
            debug(f"[PREVIEW] setPixmap (full): {pixmap.size()}")

        # Update stats display
        self._update_stats_display()
        debug("[PREVIEW] EXIT - update complete")

    def update_stats(self, fps, frame_count, mean_value=None):
        """Update statistics display"""
        self._fps = fps
        self._frame_count = frame_count
        if mean_value is not None:
            self._mean_value = mean_value
        self._update_stats_display()

    def update_image_stats(self, min_value, mean_value, max_value):
        """Update image statistics display"""
        self._min_value = min_value
        self._mean_value = mean_value
        self._max_value = max_value
        self._update_stats_display()

    def _update_stats_display(self):
        """Update statistics text"""
        stats_text = (
            f"最小: {self._min_value:.0f} | 均值: {self._mean_value:.1f} | 最大: {self._max_value:.0f} | "
            f"帧率: {self._fps:.1f} Hz | 帧数: {self._frame_count} | 尺寸: {self._width} x {self._height}"
        )
        self._stats_label.setText(stats_text)

    def clear(self):
        """Clear the display"""
        self._image_label.clear()
        self._scaled_pixmap = None
        self._fps = 0.0
        self._frame_count = 0
        self._min_value = 0.0
        self._mean_value = 0.0
        self._max_value = 0.0
        self._width = 0
        self._height = 0
        self._norm_buffer = None
        self._current_h = 0
        self._current_w = 0
        self._last_label_size = QSize(0, 0)
        self._update_stats_display()

    def resizeEvent(self, event):
        """Handle resize - invalidate cache"""
        super().resizeEvent(event)
        self._last_label_size = QSize(0, 0)
        self._scaled_pixmap = None
