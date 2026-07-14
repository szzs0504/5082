# image_format.py - Image Format Control panel
from PyQt5.QtWidgets import (QWidget, QVBoxLayout, QFormLayout, QLabel,
                              QSpinBox, QDoubleSpinBox, QComboBox,
                              QRadioButton, QButtonGroup, QHBoxLayout)
from PyQt5.QtCore import pyqtSignal, Qt


class ImageFormatPanel(QWidget):
    """
    Image Format Control panel based on DEMO.xml ImageFormatControl group.

    Parameters:
        - Width, Height: Image dimensions
        - PixelFormat: Mono12 / Mono14
        - ConversionGain: LCG / HCG (depends on PixelFormat)
        - AnalogGain: GainX1 - GainX8 (depends on PixelFormat)
        - ExposureTime_ms: Exposure time
        - FrameRate_FPS: Frame rate
        - TrigMode: IntTrig / ExtTrig

    Signals:
        width_changed(int)
        height_changed(int)
        pixel_format_changed(str)
        conversion_gain_changed(str)
        analog_gain_changed(str)
        exposure_changed(float)
        frame_rate_changed(float)
        trig_mode_changed(str)
    """

    # Parameter change signals
    width_changed = pyqtSignal(int)
    height_changed = pyqtSignal(int)
    pixel_format_changed = pyqtSignal(str)
    conversion_gain_changed = pyqtSignal(str)
    analog_gain_changed = pyqtSignal(str)
    exposure_changed = pyqtSignal(float)
    frame_rate_changed = pyqtSignal(float)
    trig_mode_changed = pyqtSignal(str)

    def __init__(self, parent=None):
        super().__init__(parent)
        self._init_ui()
        self._update_gain_availability()

    def _init_ui(self):
        """Initialize UI components"""
        layout = QVBoxLayout(self)
        layout.setContentsMargins(4, 4, 4, 4)

        # Image dimensions
        dim_layout = QHBoxLayout()
        self.spin_width = QSpinBox()
        self.spin_width.setRange(8, 2568)
        self.spin_width.setSingleStep(8)
        self.spin_width.setValue(2568)
        self.spin_width.valueChanged.connect(self._on_width_changed)

        self.spin_height = QSpinBox()
        self.spin_height.setRange(1, 2056)
        self.spin_height.setSingleStep(2)
        self.spin_height.setValue(2056)
        self.spin_height.valueChanged.connect(self._on_height_changed)

        dim_layout.addWidget(QLabel("Width:"))
        dim_layout.addWidget(self.spin_width)
        dim_layout.addWidget(QLabel("Height:"))
        dim_layout.addWidget(self.spin_height)
        dim_layout.addStretch()
        layout.addLayout(dim_layout)

        # Pixel format
        self.combo_pixel_format = QComboBox()
        self.combo_pixel_format.addItems(["Mono12", "Mono14"])
        self.combo_pixel_format.setCurrentText("Mono14")
        self.combo_pixel_format.currentTextChanged.connect(self._on_pixel_format_changed)
        layout.addWidget(self._create_row("Pixel Format:", self.combo_pixel_format))

        # Conversion Gain (LCG/HCG)
        gain_layout = QHBoxLayout()
        self.gain_group = QButtonGroup()
        self.radio_lcg = QRadioButton("LCG")
        self.radio_hcg = QRadioButton("HCG")
        self.gain_group.addButton(self.radio_lcg, 0)
        self.gain_group.addButton(self.radio_hcg, 1)
        self.radio_lcg.setChecked(True)
        self.gain_group.buttonClicked[int].connect(self._on_gain_mode_changed)
        gain_layout.addWidget(self.radio_lcg)
        gain_layout.addWidget(self.radio_hcg)
        gain_layout.addStretch()
        self._gain_widget = QWidget()
        self._gain_widget.setLayout(gain_layout)
        layout.addWidget(self._create_row("Conversion Gain:", self._gain_widget))

        # Analog Gain (GainX1-X8)
        self.combo_analog_gain = QComboBox()
        self.combo_analog_gain.addItems([
            "GainX1", "GainX2", "GainX3", "GainX4",
            "GainX5", "GainX6", "GainX7", "GainX8"
        ])
        self.combo_analog_gain.currentTextChanged.connect(self._on_analog_gain_changed)
        layout.addWidget(self._create_row("Analog Gain:", self.combo_analog_gain))

        # Exposure Time
        self.spin_exposure = QDoubleSpinBox()
        self.spin_exposure.setRange(0.001, 10000)
        self.spin_exposure.setValue(10.0)
        self.spin_exposure.setDecimals(3)
        self.spin_exposure.setSuffix(" ms")
        self.spin_exposure.valueChanged.connect(self._on_exposure_changed)
        layout.addWidget(self._create_row("Exposure Time:", self.spin_exposure))

        # Frame Rate
        self.spin_frame_rate = QDoubleSpinBox()
        self.spin_frame_rate.setRange(0.1, 1000)
        self.spin_frame_rate.setValue(30.0)
        self.spin_frame_rate.setDecimals(1)
        self.spin_frame_rate.setSuffix(" Hz")
        self.spin_frame_rate.valueChanged.connect(self._on_frame_rate_changed)
        layout.addWidget(self._create_row("Frame Rate:", self.spin_frame_rate))

        # Trigger Mode
        trig_layout = QHBoxLayout()
        self.trig_group = QButtonGroup()
        self.radio_int_trig = QRadioButton("IntTrig")
        self.radio_ext_trig = QRadioButton("ExtTrig")
        self.trig_group.addButton(self.radio_int_trig, 0)
        self.trig_group.addButton(self.radio_ext_trig, 1)
        self.radio_int_trig.setChecked(True)
        self.trig_group.buttonClicked[int].connect(self._on_trig_mode_changed)
        trig_layout.addWidget(self.radio_int_trig)
        trig_layout.addWidget(self.radio_ext_trig)
        trig_layout.addStretch()
        layout.addWidget(QLabel("Trigger Mode:"))
        layout.addLayout(trig_layout)

        layout.addStretch()

    def _create_row(self, label: str, widget: QWidget) -> QWidget:
        """Create a label + widget row"""
        row = QWidget()
        layout = QHBoxLayout(row)
        layout.setContentsMargins(0, 2, 0, 2)
        lbl = QLabel(label)
        lbl.setMinimumWidth(100)
        layout.addWidget(lbl)
        layout.addWidget(widget, 1)
        return row

    # ==================== Signal Handlers ====================

    def _on_width_changed(self, value: int):
        self.width_changed.emit(value)

    def _on_height_changed(self, value: int):
        self.height_changed.emit(value)

    def _on_pixel_format_changed(self, text: str):
        """Handle pixel format change - update gain availability"""
        self.pixel_format_changed.emit(text)
        self._update_gain_availability()

    def _on_gain_mode_changed(self, id: int):
        mode = "LCG" if id == 0 else "HCG"
        # Reset analog gain to GainX1 when switching conversion gain mode
        self.combo_analog_gain.setCurrentText("GainX1")
        self.conversion_gain_changed.emit(mode)

    def _on_analog_gain_changed(self, text: str):
        self.analog_gain_changed.emit(text)

    def _on_exposure_changed(self, value: float):
        """Handle exposure time change - adjust frame rate limit if needed"""
        # Calculate max frame rate based on exposure time
        # Frame period must be >= exposure time, so max_fps <= 1000/exposure_time
        if value > 0:
            max_fps = 1000.0 / value
            # Adjust frame rate if it exceeds new limit
            if self.spin_frame_rate.value() > max_fps:
                self.spin_frame_rate.setValue(max_fps)
            # Update frame rate maximum
            self.spin_frame_rate.setRange(0.1, max_fps)
        self.exposure_changed.emit(value)

    def _on_frame_rate_changed(self, value: float):
        """Handle frame rate change - adjust exposure time limit if needed"""
        # Calculate max exposure time based on frame rate
        # Frame period = 1000/fps, exposure must be <= frame period
        if value > 0:
            max_exposure = 1000.0 / value
            # Adjust exposure time if it exceeds new limit
            if self.spin_exposure.value() > max_exposure:
                self.spin_exposure.setValue(max_exposure)
            # Update exposure time maximum
            self.spin_exposure.setRange(0.001, max_exposure)
        self.frame_rate_changed.emit(value)

    def _on_trig_mode_changed(self, id: int):
        mode = "IntTrig" if id == 0 else "ExtTrig"
        self.trig_mode_changed.emit(mode)

    # ==================== UI Update Methods ====================

    def _update_gain_availability(self):
        """Update gain controls availability based on pixel format"""
        is_14bit = self.combo_pixel_format.currentText() == "Mono14"

        # In Mono14: HCG not available, AnalogGain not available
        # In Mono12: Both gain modes available, AnalogGain available
        self.radio_hcg.setEnabled(not is_14bit)
        if is_14bit and self.radio_hcg.isChecked():
            self.radio_lcg.setChecked(True)

        self.combo_analog_gain.setEnabled(not is_14bit)
        if is_14bit:
            self.combo_analog_gain.setCurrentText("GainX1")

    def set_width(self, value: int):
        self.spin_width.setValue(value)

    def set_height(self, value: int):
        self.spin_height.setValue(value)

    def set_pixel_format(self, fmt: str):
        """Set pixel format"""
        if fmt in ["Mono12", "Mono14"]:
            self.combo_pixel_format.setCurrentText(fmt)

    def set_conversion_gain(self, gain: str):
        """Set conversion gain (LCG/HCG)"""
        if gain == "LCG":
            self.radio_lcg.setChecked(True)
        else:
            self.radio_hcg.setChecked(True)

    def set_analog_gain(self, gain: str):
        """Set analog gain"""
        if gain in [self.combo_analog_gain.itemText(i) for i in range(self.combo_analog_gain.count())]:
            self.combo_analog_gain.setCurrentText(gain)

    def set_exposure_time(self, value: float):
        self.spin_exposure.setValue(value)

    def set_frame_rate(self, value: float):
        self.spin_frame_rate.setValue(value)

    def set_trig_mode(self, mode: str):
        """Set trigger mode"""
        if mode == "IntTrig":
            self.radio_int_trig.setChecked(True)
        else:
            self.radio_ext_trig.setChecked(True)

    def set_exposure_range(self, min_val: float, max_val: float):
        """Set exposure time range"""
        self.spin_exposure.setRange(min_val, max_val)

    def set_frame_rate_range(self, min_val: float, max_val: float):
        """Set frame rate range"""
        self.spin_frame_rate.setRange(min_val, max_val)

    def set_hcg_enabled(self, enabled: bool):
        """Enable/disable HCG mode"""
        self.radio_hcg.setEnabled(enabled)
        if not enabled and self.radio_hcg.isChecked():
            self.radio_lcg.setChecked(True)

    def set_analog_gain_enabled(self, enabled: bool):
        """Enable/disable analog gain"""
        self.combo_analog_gain.setEnabled(enabled)
        if not enabled:
            self.combo_analog_gain.setCurrentText("GainX1")

    def set_enabled(self, enabled: bool):
        """Enable/disable all controls"""
        self.spin_width.setEnabled(enabled)
        self.spin_height.setEnabled(enabled)
        self.combo_pixel_format.setEnabled(enabled)
        self.radio_lcg.setEnabled(enabled)
        # HCG enabled state is managed separately
        self.spin_exposure.setEnabled(enabled)
        self.spin_frame_rate.setEnabled(enabled)
        self.radio_int_trig.setEnabled(enabled)
        self.radio_ext_trig.setEnabled(enabled)
        # Analog gain enabled state is managed separately

    def set_trig_mode_enabled(self, enabled: bool):
        """Enable/disable trigger mode controls"""
        self.radio_int_trig.setEnabled(enabled)
        self.radio_ext_trig.setEnabled(enabled)

    def set_pixel_format_enabled(self, enabled: bool):
        """Enable/disable pixel format control"""
        self.combo_pixel_format.setEnabled(enabled)
