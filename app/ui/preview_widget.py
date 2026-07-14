# preview_widget.py
# Image preview widget with optimized real-time display

import sys
import numpy as np
from PyQt5.QtWidgets import QWidget, QLabel, QVBoxLayout, QToolTip, QMenu
from PyQt5.QtCore import Qt, QSize, QPoint
from PyQt5.QtGui import QPixmap, QImage, QFont, QTransform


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
        self._image_label.setMouseTracking(True)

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

        # Store original image for mouse position lookup
        self._original_image = None

        # Mouse position tracking
        self._mouse_x = -1
        self._mouse_y = -1
        self._mouse_gray = 0
        self._last_tooltip_pos = None

        # Zoom and pan
        self._zoom_factor = 1.0
        self._pan_offset = QPoint(0, 0)
        self._is_panning = False
        self._last_mouse_pos = QPoint(0, 0)

        # Enable mouse tracking for the widget
        self.setMouseTracking(True)
        self._image_label.setMouseTracking(True)
        self.setContextMenuPolicy(Qt.CustomContextMenu)
        self.customContextMenuRequested.connect(self._show_context_menu)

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
        self._original_image = image_array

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
            if self._zoom_factor == 1.0:
                # Fit to window mode
                scaled_pixmap = pixmap.scaled(label_size, Qt.KeepAspectRatio, Qt.SmoothTransformation)
                self._image_label.setPixmap(scaled_pixmap)
                debug(f"[PREVIEW] setPixmap (fit): {scaled_pixmap.size()}")
            else:
                # Zoomed mode - apply zoom, then scale
                zoomed_size = pixmap.size() * self._zoom_factor
                scaled_pixmap = pixmap.scaled(zoomed_size, Qt.KeepAspectRatio, Qt.SmoothTransformation)
                self._image_label.setPixmap(scaled_pixmap)
                debug(f"[PREVIEW] setPixmap (zoom {self._zoom_factor:.1f}x): {scaled_pixmap.size()}")
        else:
            self._image_label.setPixmap(pixmap)
            debug(f"[PREVIEW] setPixmap (full): {pixmap.size()}")

        # Update stats display
        self._update_stats_display()

        # Update tooltip if mouse is over image (real-time gray value update)
        if (self._mouse_x >= 0 and self._mouse_y >= 0 and
            self._mouse_y < self._height and self._mouse_x < self._width and
            self._last_tooltip_pos is not None):
            self._mouse_gray = float(self._original_image[self._mouse_y, self._mouse_x])
            tooltip_text = "({}, {})\n灰度: {:.0f}".format(self._mouse_x, self._mouse_y, self._mouse_gray)
            QToolTip.showText(self._last_tooltip_pos, tooltip_text, self)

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

    def mouseMoveEvent(self, event):
        """Handle mouse move to show pixel gray value"""
        if self._original_image is None:
            super().mouseMoveEvent(event)
            return

        # Get position relative to image label
        pos = self._image_label.mapFrom(self, event.pos())
        pixmap = self._image_label.pixmap()
        if pixmap is None or pixmap.isNull():
            super().mouseMoveEvent(event)
            return

        # Calculate scale factor (image may be scaled to fit label)
        pixmap_size = pixmap.size()
        scale_x = self._width / pixmap_size.width() if pixmap_size.width() > 0 else 1
        scale_y = self._height / pixmap_size.height() if pixmap_size.height() > 0 else 1

        # Convert mouse position to image coordinates
        img_x = int(pos.x() * scale_x)
        img_y = int(pos.y() * scale_y)

        # Check bounds
        if 0 <= img_x < self._width and 0 <= img_y < self._height:
            self._mouse_x = img_x
            self._mouse_y = img_y
            self._mouse_gray = float(self._original_image[img_y, img_x])
            self._last_tooltip_pos = event.globalPos()
            # Show tooltip near mouse position
            tooltip_text = f"({img_x}, {img_y})\n灰度: {self._mouse_gray:.0f}"
            QToolTip.showText(event.globalPos(), tooltip_text, self)
            self._update_stats_display()

        super().mouseMoveEvent(event)

    def leaveEvent(self, event):
        """Handle mouse leaving the widget"""
        self._mouse_x = -1
        self._mouse_y = -1
        self._update_stats_display()
        super().leaveEvent(event)

    def clear(self):
        """Clear the display"""
        self._image_label.clear()
        self._scaled_pixmap = None
        self._original_image = None
        self._mouse_x = -1
        self._mouse_y = -1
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
        self._zoom_factor = 1.0
        self._update_stats_display()

    def resizeEvent(self, event):
        """Handle resize - invalidate cache"""
        super().resizeEvent(event)
        self._last_label_size = QSize(0, 0)
        self._scaled_pixmap = None

    def wheelEvent(self, event):
        """Handle mouse wheel for zoom"""
        if self._original_image is None:
            super().wheelEvent(event)
            return

        # Get zoom delta
        delta = event.angleDelta().y()
        if delta > 0:
            self._zoom_factor *= 1.1  # Zoom in
        else:
            self._zoom_factor /= 1.1  # Zoom out

        # Clamp zoom factor
        self._zoom_factor = max(0.1, min(10.0, self._zoom_factor))

        # Redisplay image with new zoom
        if self._original_image is not None:
            self.update_image(self._original_image, self._min_value, self._mean_value, self._max_value)

    def _show_context_menu(self, pos):
        """Show context menu for zoom options"""
        menu = QMenu(self)
        fit_action = menu.addAction("适应窗口")
        fit_action.triggered.connect(self._fit_to_window)
        menu.exec_(self.mapToGlobal(pos))

    def _fit_to_window(self):
        """Reset zoom to fit window"""
        self._zoom_factor = 1.0
        if self._original_image is not None:
            self.update_image(self._original_image, self._min_value, self._mean_value, self._max_value)

