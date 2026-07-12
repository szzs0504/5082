# acquisition.py - Acquisition Control panel
from PyQt5.QtWidgets import (QWidget, QVBoxLayout, QHBoxLayout, QPushButton,
                              QSpinBox, QLineEdit, QFileDialog, QProgressBar,
                              QLabel, QGroupBox, QCheckBox)
from PyQt5.QtCore import pyqtSignal, Qt


class AcquisitionPanel(QWidget):
    """
    Acquisition Control panel based on DEMO.xml AcquisitionControl group.

    Controls:
        - Start/Stop acquisition
        - Capture N frames
        - Accumulate N frames
        - Save directory selection
        - Progress display

    Signals:
        realtime_clicked: () - Start realtime acquisition
        capture_n_clicked: () - Start N-frame capture
        accumulate_n_clicked: () - Accumulate N frames
        stop_clicked: () - Stop acquisition
        save_path_changed: (str) - Save directory changed
        capture_count_changed: (int) - Capture count changed
        accumulate_count_changed: (int) - Accumulation count changed
    """

    realtime_clicked = pyqtSignal()
    capture_n_clicked = pyqtSignal()
    accumulate_n_clicked = pyqtSignal()
    stop_clicked = pyqtSignal()
    save_path_changed = pyqtSignal(str)
    capture_count_changed = pyqtSignal(int)
    accumulate_count_changed = pyqtSignal(int)

    def __init__(self, parent=None):
        super().__init__(parent)
        self._capturing = False
        self._connected = False
        self._init_ui()

    def _init_ui(self):
        """Initialize UI components"""
        layout = QVBoxLayout(self)
        layout.setContentsMargins(4, 4, 4, 4)

        # Acquisition buttons
        btn_layout = QHBoxLayout()
        self.btn_realtime = QPushButton("实时采集")
        self.btn_capture_n = QPushButton("保存N帧")
        self.btn_accumulate_n = QPushButton("累加N帧")
        self.btn_stop = QPushButton("停止")

        self.btn_realtime.clicked.connect(self.realtime_clicked.emit)
        self.btn_capture_n.clicked.connect(self.capture_n_clicked.emit)
        self.btn_accumulate_n.clicked.connect(self.accumulate_n_clicked.emit)
        self.btn_stop.clicked.connect(self.stop_clicked.emit)

        self.btn_stop.setEnabled(False)
        self.btn_realtime.setEnabled(False)
        self.btn_capture_n.setEnabled(False)
        self.btn_accumulate_n.setEnabled(False)

        btn_layout.addWidget(self.btn_realtime)
        btn_layout.addWidget(self.btn_stop)
        layout.addLayout(btn_layout)

        # Capture count with button
        count_layout = QHBoxLayout()
        count_layout.addWidget(QLabel("采集数量:"))
        self.spin_count = QSpinBox()
        self.spin_count.setRange(1, 10000)
        self.spin_count.setValue(10)
        self.spin_count.setFixedWidth(80)
        self.spin_count.valueChanged.connect(self._on_count_changed)
        count_layout.addWidget(self.spin_count)
        count_layout.addWidget(self.btn_capture_n)
        count_layout.addStretch()
        layout.addLayout(count_layout)

        # Accumulate count with button
        acc_layout = QHBoxLayout()
        acc_layout.addWidget(QLabel("累加数量:"))
        self.spin_accumulate = QSpinBox()
        self.spin_accumulate.setRange(2, 1000)
        self.spin_accumulate.setValue(10)
        self.spin_accumulate.setFixedWidth(80)
        self.spin_accumulate.valueChanged.connect(self._on_accumulate_count_changed)
        acc_layout.addWidget(self.spin_accumulate)
        acc_layout.addWidget(self.btn_accumulate_n)
        acc_layout.addStretch()
        layout.addLayout(acc_layout)

        # Save path
        path_layout = QHBoxLayout()
        path_layout.addWidget(QLabel("保存路径:"))
        self.edit_path = QLineEdit()
        self.edit_path.setText("C:/Users/xu/Desktop/5082")
        self.edit_path.textChanged.connect(self._on_path_changed)
        path_layout.addWidget(self.edit_path)

        self.btn_browse = QPushButton("浏览...")
        self.btn_browse.clicked.connect(self._on_browse)
        path_layout.addWidget(self.btn_browse)
        layout.addLayout(path_layout)

        # Progress bar
        self.progress_bar = QProgressBar()
        self.progress_bar.setRange(0, 100)
        self.progress_bar.setValue(0)
        self.progress_bar.setTextVisible(True)
        self.progress_bar.setFormat("%v/%m")
        self.progress_bar.setVisible(False)
        layout.addWidget(self.progress_bar)

        layout.addStretch()

    def _on_count_changed(self, value: int):
        self.capture_count_changed.emit(value)

    def _on_accumulate_count_changed(self, value: int):
        self.accumulate_count_changed.emit(value)

    def _on_path_changed(self, text: str):
        self.save_path_changed.emit(text)

    def _on_browse(self):
        """Open directory browser"""
        path = QFileDialog.getExistingDirectory(
            self, "选择保存目录", self.edit_path.text()
        )
        if path:
            self.edit_path.setText(path)

    # ==================== State Management ====================

    def set_connected(self, connected: bool):
        """Set connection state - enable/disable controls"""
        self._connected = connected
        self.btn_realtime.setEnabled(connected)
        # Capture N only enabled when realtime is running
        self.btn_capture_n.setEnabled(False)
        # Accumulate N enabled when connected (works independently)
        self.btn_accumulate_n.setEnabled(connected)

    def set_capturing(self, capturing: bool):
        """Set capturing state"""
        self._capturing = capturing
        self.btn_realtime.setEnabled(not capturing)
        self.btn_stop.setEnabled(capturing)
        # Capture N only enabled when not capturing
        self.btn_capture_n.setEnabled(not capturing)
        # Accumulate N always enabled when connected (independent operation)
        self.btn_accumulate_n.setEnabled(self._connected)

    def set_realtime_mode(self, enabled: bool):
        """Enable/disable capture N button based on realtime mode"""
        # Capture N only works during realtime acquisition
        self.btn_capture_n.setEnabled(enabled and self._connected)
        # Accumulate N always enabled when connected (independent mode)
        # Don't change accumulate_n state when realtime mode changes

    def show_progress(self, total: int):
        """Show progress bar with total count"""
        self.progress_bar.setVisible(True)
        self.progress_bar.setRange(0, total)
        self.progress_bar.setValue(0)

    def update_progress(self, current: int):
        """Update progress bar"""
        self.progress_bar.setValue(current)

    def hide_progress(self):
        """Hide progress bar"""
        self.progress_bar.setVisible(False)

    def set_save_path(self, path: str):
        """Set save path"""
        self.edit_path.setText(path)

    def get_save_path(self) -> str:
        """Get save path"""
        return self.edit_path.text()

    def get_capture_count(self) -> int:
        """Get capture count"""
        return self.spin_count.value()

    def get_accumulate_count(self) -> int:
        """Get accumulate count"""
        return self.spin_accumulate.value()
