# main_window.py - Main window for OCT Camera Acquisition
import os
import sys
import logging
import time
import threading
import numpy as np

from PyQt5.QtWidgets import (QMainWindow, QWidget, QHBoxLayout, QVBoxLayout,
                              QMessageBox, QListWidget, QPushButton, QLabel,
                              QGroupBox, QFormLayout, QCheckBox)
from PyQt5.QtCore import QThread, QTimer, pyqtSignal, Qt

# Add parent directory to path for imports
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from core import Camera, AcquisitionTask, AcquisitionMode, CameraState
from core.acquisition import CaptureThread, CaptureConfig
from ui.preview_widget import PreviewWidget
from ui.profile_widget import ProfileWidget
from ui.status_bar import StatusBar
from ui.widgets.image_format import ImageFormatPanel
from ui.widgets.acquisition import AcquisitionPanel
from sdk import DeviceDiscovery

_logger = logging.getLogger(__name__)

# Debug flag
_CAPTURE_DEBUG = True


class MainWindow(QMainWindow):
    """
    Main application window for OCT Camera Acquisition.

    Layout:
        ┌─────────────────────────────────────────────────────────┐
        │ [设备刷新] [连接] [断开]          OCT相机采集系统         │
        ├───────────────┬─────────────────────────────────────────┤
        │ 设备列表       │  ImageFormatControl 组                  │
        │ ┌───────────┐ │  - Width, Height, PixelFormat           │
        │ │ Device 1  │ │  - ConversionGain, AnalogGain           │
        │ │ Device 2  │ │  - ExposureTime, FrameRate              │
        │ └───────────┘ │  - TrigMode                              │
        │               ├─────────────────────────────────────────┤
        │ 连接状态       │  AcquisitionControl 组                  │
        │ IP: ...       │  - [实时采集] [保存N帧] [停止]           │
        │ 类型: GIGE    │  - 采集数量, 保存路径                    │
        │               ├─────────────────────────────────────────┤
        │               │  图像预览区                              │
        │               │  统计信息: Min/Mean/Max, FPS, 帧数       │
        └───────────────┴─────────────────────────────────────────┘
    """

    def __init__(self):
        super().__init__()

        # Core components
        self._discovery: DeviceDiscovery = None
        self._camera: Camera = None
        self._capture_thread: CaptureThread = None
        self._capture_lock = threading.Lock()  # Protect capture thread access
        self._devices = []

        # UI state
        self._selected_device_index = -1
        self._realtime_mode = False

        self._init_ui()
        self._init_device()

    # ==================== UI Initialization ====================

    def _init_ui(self):
        """Initialize UI components"""
        self.setWindowTitle("OCT相机采集系统")
        self.setGeometry(100, 100, 1200, 800)

        # Central widget
        central_widget = QWidget()
        self.setCentralWidget(central_widget)
        main_layout = QHBoxLayout(central_widget)

        # Left panel - Device and controls
        left_panel = self._create_left_panel()
        main_layout.addWidget(left_panel, 0, Qt.AlignLeft)  # Fixed width

        # Right panel - Parameters and preview
        right_panel = self._create_right_panel()
        main_layout.addWidget(right_panel, 1)  # Stretches

        # Status bar
        self.status_bar = StatusBar()
        self.setStatusBar(self.status_bar)

    def _create_left_panel(self) -> QWidget:
        """Create left panel with device list and connection controls"""
        panel = QWidget()
        panel.setMaximumWidth(420)
        panel.setMinimumWidth(390)
        layout = QVBoxLayout(panel)
        layout.setSpacing(10)  # 各模块之间间距

        # Device group
        device_group = QGroupBox("设备")
        device_layout = QVBoxLayout()
        device_layout.setSpacing(3)
        device_layout.setContentsMargins(6, 4, 6, 4)

        # Refresh button
        self.btn_refresh = QPushButton("刷新设备")
        self.btn_refresh.clicked.connect(self._on_refresh)
        device_layout.addWidget(self.btn_refresh)

        # Device list
        device_layout.addWidget(QLabel("设备列表:"))
        self.list_devices = QListWidget()
        self.list_devices.itemClicked.connect(self._on_device_selected)
        device_layout.addWidget(self.list_devices)

        # Connection buttons
        btn_layout = QHBoxLayout()
        self.btn_connect = QPushButton("连接")
        self.btn_disconnect = QPushButton("断开")
        self.btn_connect.clicked.connect(self._on_connect)
        self.btn_disconnect.clicked.connect(self._on_disconnect)
        self.btn_disconnect.setEnabled(False)
        btn_layout.addWidget(self.btn_connect)
        btn_layout.addWidget(self.btn_disconnect)
        device_layout.addLayout(btn_layout)

        device_group.setLayout(device_layout)
        device_group.setFixedHeight(150)  # 设备区域高度
        layout.addWidget(device_group)

        # Connection info
        self.info_group = QGroupBox("连接信息")
        self.info_group.setEnabled(False)
        info_layout = QFormLayout()
        self.label_dev_name = QLabel("-")
        self.label_dev_type = QLabel("-")
        self.label_dev_ip = QLabel("-")
        self.label_dev_serial = QLabel("-")
        info_layout.addRow("名称:", self.label_dev_name)
        info_layout.addRow("类型:", self.label_dev_type)
        info_layout.addRow("IP:", self.label_dev_ip)
        info_layout.addRow("序列号:", self.label_dev_serial)
        self.info_group.setLayout(info_layout)
        layout.addWidget(self.info_group)

        # Image Format Control panel
        self.image_format_panel = ImageFormatPanel()
        self.image_format_panel.setEnabled(False)
        layout.addWidget(self.image_format_panel)

        # Acquisition Control panel
        self.acquisition_panel = AcquisitionPanel()
        self.acquisition_panel.setEnabled(False)
        layout.addWidget(self.acquisition_panel)

        # Connect signals
        self._connect_param_signals()

        layout.addStretch()
        return panel

    def _create_right_panel(self) -> QWidget:
        """Create right panel with preview and profile"""
        panel = QWidget()
        layout = QVBoxLayout(panel)

        # Profile toggle
        self.check_show_profile = QCheckBox("显示曲线")
        self.check_show_profile.setChecked(True)
        self.check_show_profile.stateChanged.connect(self._on_profile_toggled)
        layout.addWidget(self.check_show_profile)

        # Preview and profile in horizontal layout
        preview_layout = QHBoxLayout()
        self.preview_widget = PreviewWidget()
        preview_layout.addWidget(self.preview_widget, 1)  # Stretches

        # Profile widget
        self.profile_widget = ProfileWidget()
        preview_layout.addWidget(self.profile_widget)

        layout.addLayout(preview_layout)

        return panel

    def _on_profile_toggled(self, state):
        """Toggle profile widget visibility"""
        self.profile_widget.setVisible(state == Qt.Checked)

    def _connect_param_signals(self):
        """Connect parameter panel signals to handlers"""
        # Image format panel
        self.image_format_panel.pixel_format_changed.connect(self._on_pixel_format_changed)
        self.image_format_panel.conversion_gain_changed.connect(self._on_conversion_gain_changed)
        self.image_format_panel.analog_gain_changed.connect(self._on_analog_gain_changed)
        self.image_format_panel.exposure_changed.connect(self._on_exposure_changed)
        self.image_format_panel.frame_rate_changed.connect(self._on_frame_rate_changed)
        self.image_format_panel.trig_mode_changed.connect(self._on_trig_mode_changed)

        # Acquisition panel
        self.acquisition_panel.realtime_clicked.connect(self._on_realtime)
        self.acquisition_panel.capture_n_clicked.connect(self._on_save_n)
        self.acquisition_panel.accumulate_n_clicked.connect(self._on_accumulate_n)
        self.acquisition_panel.stop_clicked.connect(self._on_stop)

    # ==================== Device Discovery ====================

    def _init_device(self):
        """Initialize device discovery"""
        try:
            self._discovery = DeviceDiscovery()
            _logger.info("Device discovery initialized")
        except Exception as e:
            _logger.error(f"Failed to initialize device discovery: {e}")
            self.status_bar.show_error(f"设备发现初始化失败: {e}")

    def _on_refresh(self):
        """Handle refresh button click"""
        try:
            self.status_bar.showMessage("正在搜索设备...")
            devices = self._discovery.find(timeout=5000)
            self._devices = devices

            # Update device list
            self.list_devices.clear()
            for d in devices:
                name = f"{d.name} ({d.serial_number})"
                self.list_devices.addItem(name)

            if devices:
                self.status_bar.showMessage(f"发现 {len(devices)} 个设备", 3000)
            else:
                self.status_bar.showMessage("未发现设备", 3000)

        except Exception as e:
            _logger.error(f"Refresh failed: {e}")
            self.status_bar.show_error(f"刷新失败: {e}")

    def _on_device_selected(self, item):
        """Handle device selection"""
        index = self.list_devices.row(item)
        self._selected_device_index = index
        _logger.debug(f"Device selected: {index}")

    # ==================== Connection Management ====================

    def _on_connect(self):
        """Handle connect button click"""
        if self._selected_device_index < 0:
            self.status_bar.show_error("请先选择设备")
            return

        try:
            device_info = self._devices[self._selected_device_index]
            self._camera = Camera(device_info)

            if not self._camera.connect():
                self.status_bar.show_error("连接失败")
                self._camera = None
                return

            # Update UI
            self._update_connection_info()
            self._enable_controls(True)
            self.acquisition_panel.set_connected(True)  # Enable acquisition buttons
            self._load_camera_params()

            self.status_bar.set_connection_status(True, device_info.name)
            self.status_bar.showMessage("连接成功", 3000)

        except Exception as e:
            _logger.error(f"Connection failed: {e}")
            self.status_bar.show_error(f"连接失败: {e}")
            self._camera = None

    def _on_disconnect(self):
        """Handle disconnect button click"""
        try:
            # Stop capture with lock (non-blocking)
            with self._capture_lock:
                thread_to_stop = self._capture_thread
                self._capture_thread = None

            if thread_to_stop:
                thread_to_stop.stop()
                QTimer.singleShot(100, lambda: self._cleanup_capture_thread(thread_to_stop))

            # Disconnect camera
            if self._camera:
                self._camera.disconnect()
                self._camera = None

            # Reset UI
            self._enable_controls(False)
            self.acquisition_panel.set_connected(False)  # Disable acquisition buttons
            self._reset_connection_info()
            self.preview_widget.clear()

            self.status_bar.set_connection_status(False)
            self.status_bar.showMessage("已断开连接", 3000)

        except Exception as e:
            _logger.error(f"Disconnect failed: {e}")
            self.status_bar.show_error(f"断开失败: {e}")

    def _update_connection_info(self):
        """Update connection info display"""
        if not self._camera:
            return

        self.label_dev_name.setText(self._camera.name)
        self.label_dev_type.setText(str(self._camera.device_type.value))
        self.label_dev_ip.setText(self._camera.get_camera_ip() or "-")
        self.label_dev_serial.setText(self._camera.serial_number)

    def _reset_connection_info(self):
        """Reset connection info display"""
        self.label_dev_name.setText("-")
        self.label_dev_type.setText("-")
        self.label_dev_ip.setText("-")
        self.label_dev_serial.setText("-")

    def _enable_controls(self, enabled: bool):
        """Enable/disable controls based on connection state"""
        self.info_group.setEnabled(enabled)
        self.image_format_panel.setEnabled(enabled)
        self.acquisition_panel.setEnabled(enabled)
        self.btn_connect.setEnabled(not enabled)
        self.btn_disconnect.setEnabled(enabled)

    # ==================== Parameter Loading ====================

    def _load_camera_params(self):
        """Load camera parameters to UI"""
        if not self._camera or not self._camera.nodemap:
            return

        nodemap = self._camera.nodemap

        try:
            # Pixel format - default to Mono14
            nodemap.set_enum('PixelFormat', 'Mono14')
            pixel_fmt = nodemap.pixel_format
            self.image_format_panel.set_pixel_format(pixel_fmt)

            # Conversion gain - default to LCG
            nodemap.set_enum('ConversionGain', 'LCG')
            self.image_format_panel.set_conversion_gain('LCG')

            # Analog gain - default to GainX1
            self.image_format_panel.set_analog_gain('GainX1')

            # Exposure time
            try:
                exp_range = nodemap.exposure_time_range
                self.image_format_panel.set_exposure_range(exp_range[0], exp_range[1])
            except:
                self.image_format_panel.set_exposure_range(0.001, 10000)

            try:
                exp = nodemap.exposure_time
                if exp:
                    self.image_format_panel.set_exposure_time(exp)
            except:
                pass

            # Frame rate
            try:
                fps_range = nodemap.frame_rate_range
                self.image_format_panel.set_frame_rate_range(fps_range[0], fps_range[1])
            except:
                self.image_format_panel.set_frame_rate_range(0.1, 1000.0)

            try:
                fps = nodemap.frame_rate
                if fps and fps > 0:
                    self.image_format_panel.set_frame_rate(fps)
            except:
                pass

            # Update gain availability based on pixel format
            self._update_gain_availability()

            _logger.info("Camera parameters loaded")

        except Exception as e:
            _logger.error(f"Failed to load parameters: {e}")
            self.status_bar.show_error(f"参数加载失败: {e}")

    def _update_gain_availability(self):
        """Update gain controls availability based on pixel format"""
        if not self._camera:
            return

        nodemap = self._camera.nodemap

        # HCG availability
        try:
            hcg_avail = nodemap.is_hcg_available()
            self.image_format_panel.set_hcg_enabled(hcg_avail)
        except:
            self.image_format_panel.set_hcg_enabled(False)

        # Analog gain availability
        try:
            analog_avail = nodemap.is_analog_gain_available()
            self.image_format_panel.set_analog_gain_enabled(analog_avail)
        except:
            self.image_format_panel.set_analog_gain_enabled(False)

    # ==================== Parameter Change Handlers ====================

    def _on_pixel_format_changed(self, fmt: str):
        """Handle pixel format change"""
        if not self._camera or not self._camera.nodemap:
            return

        _logger.debug(f"Pixel format changing to {fmt}")

        # Stop capture first
        with self._capture_lock:
            thread_to_stop = self._capture_thread
            self._capture_thread = None

        if thread_to_stop:
            thread_to_stop.stop()
            QTimer.singleShot(100, lambda: self._cleanup_capture_thread(thread_to_stop))

        # Stop camera acquisition
        try:
            self._camera.nodemap.stop_acquisition()
        except Exception as e:
            _logger.error(f"Stop acquisition error: {e}")

        try:
            self._camera.close_stream()
        except Exception as e:
            _logger.error(f"Close stream error: {e}")

        # Set pixel format
        try:
            success = self._camera.nodemap.set_enum('PixelFormat', fmt)
            if not success:
                self.status_bar.show_error("像素格式设置失败")
                return

            # Update gain availability
            self._update_gain_availability()

            # If switching to Mono14, reset gain to LCG
            if fmt == 'Mono14':
                self._camera.nodemap.set_enum('ConversionGain', 'LCG')
                self.image_format_panel.set_conversion_gain('LCG')
                self.status_bar.showMessage("已切换到Mono14模式", 3000)
            else:
                self.status_bar.showMessage(f"已切换到{fmt}模式", 3000)

        except Exception as e:
            _logger.error(f"Pixel format change error: {e}")
            self.status_bar.show_error(f"像素格式切换失败: {e}")

    def _on_conversion_gain_changed(self, mode: str):
        """Handle conversion gain change"""
        if not self._camera or not self._camera.nodemap:
            return

        try:
            # Check and unlock TLParamsLocked if needed
            try:
                tl_locked = self._camera.nodemap.get_int('TLParamsLocked')
                if tl_locked and tl_locked > 0:
                    self._camera.nodemap.set_int('TLParamsLocked', 0)
            except:
                pass

            success = self._camera.nodemap.set_enum('ConversionGain', mode)
            if not success:
                import time
                time.sleep(0.1)
                success = self._camera.nodemap.set_enum('ConversionGain', mode)

            if success:
                self.status_bar.showMessage(f"增益模式: {mode}", 2000)
            else:
                self.status_bar.show_error("增益模式设置失败")

        except Exception as e:
            _logger.error(f"Conversion gain error: {e}")
            self.status_bar.show_error(f"增益模式设置失败: {e}")

    def _on_analog_gain_changed(self, level: str):
        """Handle analog gain change"""
        if not self._camera or not self._camera.nodemap:
            return

        try:
            # Check and unlock TLParamsLocked if needed
            try:
                tl_locked = self._camera.nodemap.get_int('TLParamsLocked')
                if tl_locked and tl_locked > 0:
                    self._camera.nodemap.set_int('TLParamsLocked', 0)
            except:
                pass

            # Retry setting analog gain in case of timing issues
            success = self._camera.nodemap.set_enum('AnalogGain', level)
            if not success:
                import time
                time.sleep(0.1)
                success = self._camera.nodemap.set_enum('AnalogGain', level)

            if success:
                self.status_bar.showMessage(f"增益档位: {level}", 2000)
            else:
                self.status_bar.show_error("增益档位设置失败")

        except Exception as e:
            _logger.error(f"Analog gain error: {e}")
            self.status_bar.show_error(f"增益档位设置失败: {e}")

    def _on_exposure_changed(self, value: float):
        """Handle exposure time change"""
        if not self._camera or not self._camera.nodemap:
            return

        try:
            success = self._camera.nodemap.set_float('ExposureTime_ms', value)
            if success:
                # Update max frame rate display
                try:
                    max_fps = self._camera.get_max_frame_rate()
                    # Could update a label here
                except:
                    pass
            else:
                self.status_bar.show_error("曝光时间设置失败")

        except Exception as e:
            _logger.error(f"Exposure error: {e}")
            self.status_bar.show_error(f"曝光时间设置失败: {e}")

    def _on_frame_rate_changed(self, value: float):
        """Handle frame rate change"""
        if not self._camera or not self._camera.nodemap:
            return

        try:
            success = self._camera.nodemap.set_float('FrameRate_FPS', value)
            if success:
                self.status_bar.showMessage(f"帧率: {value} Hz", 2000)
            else:
                self.status_bar.show_error("帧率设置失败")

        except Exception as e:
            _logger.error(f"Frame rate error: {e}")
            self.status_bar.show_error(f"帧率设置失败: {e}")

    def _on_trig_mode_changed(self, mode: str):
        """Handle trigger mode change"""
        if not self._camera or not self._camera.nodemap:
            self.status_bar.show_error("相机未连接")
            return

        try:
            # First check if node exists
            exists = self._camera.nodemap.node_exists('TrigMode')
            _logger.info(f"TrigMode node exists: {exists}")

            # Check TLParamsLocked status
            tl_locked = self._camera.nodemap.get_int('TLParamsLocked')
            _logger.info(f"TLParamsLocked = {tl_locked}")

            # If locked, try to unlock
            if tl_locked and tl_locked > 0:
                _logger.info("Unlocking TLParamsLocked...")
                self._camera.nodemap.set_int('TLParamsLocked', 0)

            # Get current value
            current = self._camera.nodemap.get_enum('TrigMode')
            _logger.info(f"TrigMode current value: {current}")

            # Try setting
            _logger.info(f"Trying to set TrigMode={mode}")
            success = self._camera.nodemap.set_enum('TrigMode', mode)
            _logger.info(f"set_enum result: {success}")

            if success:
                new_value = self._camera.nodemap.get_enum('TrigMode')
                _logger.info(f"TrigMode after set: {new_value}")
                self.status_bar.showMessage(f"触发模式: {mode}", 2000)
            else:
                error = self._camera.nodemap.get_last_error()
                _logger.error(f"TrigMode set failed, error: {error}")
                self.status_bar.show_error(f"触发模式设置失败: {error}")

        except Exception as e:
            _logger.error(f"Trigger mode error: {e}")
            self.status_bar.show_error(f"触发模式设置失败: {e}")

    # ==================== Acquisition Control ====================

    def _on_realtime(self):
        """Handle realtime acquisition button click"""
        if not self._camera or not self._camera.is_connected:
            self.status_bar.show_error("设备未连接")
            return

        _logger.info("Starting realtime acquisition")

        # Use lock to prevent concurrent access
        with self._capture_lock:
            # Stop any existing capture thread first
            existing_thread = self._capture_thread
            self._capture_thread = None

        if existing_thread and existing_thread.is_running:
            existing_thread.stop()
            existing_thread.wait(1000)

        with self._capture_lock:
            try:
                # Create stream if needed
                if not self._camera.stream:
                    stream = self._camera.create_stream()
                    if not stream:
                        self.status_bar.show_error("创建流失败")
                        return

                # Configure stream
                stream = self._camera.stream
                stream.set_retrieve_mode(stream.LATEST_MODE)

                # GigE configuration
                if self._camera.device_type.value == 'GIGE':
                    # Set destination IP (would need actual host IP)
                    # self._camera.set_stream_destination('192.168.12.100')
                    pass

                # Create capture thread
                config = CaptureConfig(
                    mode=AcquisitionMode.REALTIME,
                    save_dir=None,
                    capture_count=0,
                    frame_rate_limit=0,
                    pixel_format=self._camera.get_pixel_format()
                )

                self._capture_thread = CaptureThread(stream, self._camera.nodemap, config)
                self._capture_thread.frame_acquired.connect(self._on_frame_acquired, Qt.QueuedConnection)
                self._capture_thread.stats_updated.connect(self._on_stats_updated, Qt.QueuedConnection)
                self._capture_thread.error_occurred.connect(self._on_capture_error, Qt.QueuedConnection)
                self._capture_thread.saving_complete.connect(self._on_saving_complete)
                self._capture_thread.start()

                # Start acquisition
                self._camera.start_acquisition()

                # Update UI
                self._realtime_mode = True
                self.acquisition_panel.set_capturing(True)
                self.acquisition_panel.set_realtime_mode(True)
                # Disable pixel format switching during acquisition
                self.image_format_panel.set_pixel_format_enabled(False)
                self.status_bar.showMessage("实时采集中...")

            except Exception as e:
                _logger.error(f"Start realtime failed: {e}")
                self.status_bar.show_error(f"开始采集失败: {e}")

    def _on_save_n(self):
        """Handle save N frames button click"""
        if not self._camera:
            self.status_bar.show_error("设备未连接")
            return

        save_path = self.acquisition_panel.get_save_path()
        capture_count = self.acquisition_panel.get_capture_count()

        # Use lock to prevent concurrent access to capture thread
        with self._capture_lock:
            # If already capturing realtime, start saving
            if self._capture_thread and self._capture_thread.is_running:
                self.acquisition_panel.show_progress(capture_count)
                self._capture_thread.start_saving(save_path, capture_count)
                self.status_bar.showMessage(f"正在保存 {capture_count} 帧...")
            else:
                # Not capturing - need to start a new capture with saving
                _logger.info("Starting capture N (no realtime running)")

                # Check if stream exists
                if not self._camera.stream:
                    stream = self._camera.create_stream()
                    if not stream:
                        self.status_bar.show_error("创建流失败")
                        return

                # Configure stream
                stream = self._camera.stream
                stream.set_retrieve_mode(stream.LATEST_MODE)

                # Create capture thread with saving enabled from start
                config = CaptureConfig(
                    mode=AcquisitionMode.CAPTURE_N,
                    save_dir=save_path,
                    capture_count=capture_count,
                    frame_rate_limit=0,
                    pixel_format=self._camera.get_pixel_format()
                )

                self._capture_thread = CaptureThread(stream, self._camera.nodemap, config)
                self._capture_thread.frame_acquired.connect(self._on_frame_acquired, Qt.QueuedConnection)
                self._capture_thread.stats_updated.connect(self._on_stats_updated, Qt.QueuedConnection)
                self._capture_thread.error_occurred.connect(self._on_capture_error, Qt.QueuedConnection)
                self._capture_thread.saving_complete.connect(self._on_saving_complete)
                self._capture_thread.start()

                self._camera.start_acquisition()

                self.acquisition_panel.show_progress(capture_count)
                self.acquisition_panel.set_capturing(True)
                # Disable pixel format switching during acquisition
                self.image_format_panel.set_pixel_format_enabled(False)
                self.status_bar.showMessage(f"正在采集并保存 {capture_count} 帧...")

    def _on_accumulate_n(self):
        """Handle accumulate N frames button click"""
        if not self._camera:
            self.status_bar.show_error("设备未连接")
            return

        accumulate_count = self.acquisition_panel.get_accumulate_count()
        save_path = self.acquisition_panel.get_save_path()

        _logger.info(f"Starting accumulate {accumulate_count} frames")

        # Check if stream exists
        if not self._camera.stream:
            stream = self._camera.create_stream()
            if not stream:
                self.status_bar.show_error("创建流失败")
                return

        # Configure stream
        stream = self._camera.stream
        stream.set_retrieve_mode(stream.LATEST_MODE)

        # Create capture thread with accumulation config
        config = CaptureConfig(
            mode=AcquisitionMode.ACCUMULATE_N,
            save_dir=save_path,
            capture_count=accumulate_count,
            frame_rate_limit=0,
            pixel_format=self._camera.get_pixel_format()
        )

        self._capture_thread = CaptureThread(stream, self._camera.nodemap, config)
        self._capture_thread.frame_acquired.connect(self._on_frame_acquired, Qt.QueuedConnection)
        self._capture_thread.stats_updated.connect(self._on_stats_updated, Qt.QueuedConnection)
        self._capture_thread.error_occurred.connect(self._on_capture_error, Qt.QueuedConnection)
        self._capture_thread.accumulation_complete.connect(self._on_accumulation_complete)
        self._capture_thread.start()

        self._camera.start_acquisition()

        self.acquisition_panel.show_progress(accumulate_count)
        self.acquisition_panel.set_capturing(True)
        # Disable pixel format switching during acquisition
        self.image_format_panel.set_pixel_format_enabled(False)
        self.status_bar.showMessage(f"正在累加 {accumulate_count} 帧...")

    def _on_accumulation_complete(self, accumulated_img):
        """Handle accumulation complete"""
        _logger.info("Accumulation complete")

        # Display accumulated image in preview
        min_val = float(np.min(accumulated_img))
        mean_val = float(np.mean(accumulated_img))
        max_val = float(np.max(accumulated_img))
        self.preview_widget.update_image(accumulated_img, min_val, mean_val, max_val)

        # Save accumulated image
        save_path = self.acquisition_panel.get_save_path()
        try:
            import os
            from datetime import datetime
            if not os.path.exists(save_path):
                os.makedirs(save_path, exist_ok=True)
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
            filename = f"{timestamp}_accumulated.tiff"
            filepath = os.path.join(save_path, filename)
            import tifffile
            tifffile.imwrite(filepath, accumulated_img)
            _logger.info(f"Accumulated image saved: {filepath}")
            self.status_bar.showMessage(f"累加完成，已保存: {filename}", 5000)
        except Exception as e:
            _logger.error(f"Failed to save accumulated image: {e}")
            self.status_bar.show_error(f"保存失败: {e}")

        self.acquisition_panel.hide_progress()
        self.acquisition_panel.set_capturing(False)

    def _on_saving_complete(self, saved_count):
        """Handle saving complete"""
        _logger.info(f"Saving complete: {saved_count} frames")
        self.status_bar.showMessage(f"保存完成: {saved_count} 帧", 5000)
        self.acquisition_panel.hide_progress()

    def _on_stop(self):
        """Handle stop button click"""
        _logger.info("Stopping acquisition")

        # Use lock to prevent concurrent access to capture thread
        with self._capture_lock:
            thread_to_stop = self._capture_thread
            self._capture_thread = None

        if thread_to_stop:
            # Stop the capture thread
            thread_to_stop.stop()
            # Schedule cleanup after thread finishes - don't block UI
            QTimer.singleShot(100, lambda: self._cleanup_capture_thread(thread_to_stop))

        # Stop camera acquisition
        if self._camera and self._camera.nodemap:
            try:
                self._camera.stop_acquisition()
            except Exception as e:
                _logger.error(f"Stop acquisition error: {e}")

        # Update UI immediately
        self._realtime_mode = False
        self.acquisition_panel.set_capturing(False)
        self.acquisition_panel.set_realtime_mode(False)
        self.acquisition_panel.hide_progress()
        # Re-enable pixel format switching when stopped
        self.image_format_panel.set_pixel_format_enabled(True)
        self.status_bar.showMessage("已停止", 2000)

    def _cleanup_capture_thread(self, thread):
        """Cleanup capture thread after it stops"""
        try:
            if thread.isRunning():
                thread.wait(1000)  # Brief wait for thread to finish
            _logger.info("Capture thread cleanup complete")
        except Exception as e:
            _logger.error(f"Cleanup error: {e}")

    # ==================== Capture Callbacks ====================

    def _on_frame_acquired(self, image, min_val, mean_val, max_val, block_id):
        """Handle acquired frame"""
        # Check if window is being destroyed
        if not self.isVisible():
            return

        # Capture reference to avoid race condition
        capture_thread = self._capture_thread
        if not self._camera or not capture_thread or not capture_thread.is_running:
            return

        try:
            # Handle reshape if needed (QueuedConnection can corrupt numpy array)
            if len(image.shape) == 1:
                expected_pixels = self._camera.width * self._camera.height
                if expected_pixels > 0 and image.size == expected_pixels:
                    image = image.reshape((self._camera.height, self._camera.width))

            self.preview_widget.update_image(image, min_val, mean_val, max_val)
            self.profile_widget.update_profile(image)
        except Exception as e:
            _logger.error(f"Frame display error: {e}")

    def _on_stats_updated(self, fps, frame_count, saved_count, bandwidth, min_val, mean_val, max_val):
        """Handle stats update"""
        # Check if window is being destroyed
        if not self.isVisible():
            return

        # Capture reference to avoid race condition
        capture_thread = self._capture_thread
        if not self._camera or not capture_thread or not capture_thread.is_running:
            return

        try:
            self.preview_widget.update_stats(fps, frame_count, mean_val)
            self.preview_widget.update_image_stats(min_val, mean_val, max_val)
            self.status_bar.set_fps(fps)
            self.status_bar.set_frame_count(frame_count)
            self.status_bar.set_saved_count(saved_count)
            # Update progress bar if saving is active
            if saved_count > 0:
                self.acquisition_panel.update_progress(saved_count)
            self.status_bar.set_saved_count(saved_count)
        except Exception as e:
            _logger.error(f"Stats update error: {e}")

    def _on_capture_error(self, error_msg: str):
        """Handle capture error"""
        self.status_bar.show_error(f"采集错误: {error_msg}")

    # ==================== Window Events ====================

    def closeEvent(self, event):
        """Handle window close"""
        try:
            # Stop capture with lock (non-blocking for clean exit)
            with self._capture_lock:
                thread_to_stop = self._capture_thread
                self._capture_thread = None

            if thread_to_stop:
                thread_to_stop.stop()
                thread_to_stop.wait(1000)  # Brief wait for clean shutdown

            # Disconnect camera
            if self._camera:
                self._camera.disconnect()

        except:
            pass

        event.accept()
