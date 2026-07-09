# main_window.py
# Main window for OCT Camera Acquisition application

import os
import logging
import numpy as np
import threading
import time
import queue

from PyQt5.QtWidgets import QMainWindow, QWidget, QHBoxLayout, QVBoxLayout, QMessageBox
from PyQt5.QtCore import QThread, pyqtSignal, Qt

from ui.control_panel import ControlPanel
from ui.preview_widget import PreviewWidget
from ui.status_bar import StatusBar

# SDK imports
from sdk import DeviceDiscovery, Device, DeviceType

# Configure logging for parameter setting debugging
_logger = logging.getLogger(__name__)

# Debug flag - set to True to enable detailed capture logging
_CAPTURE_DEBUG = True


class SaveThread(QThread):
    """Thread for saving images to disk - runs independently of capture"""

    def __init__(self, save_dir):
        super().__init__()
        self._save_dir = save_dir
        self._queue = queue.Queue()
        self._running = False

    def add_image(self, img, index):
        """Add an image to the save queue"""
        self._queue.put((img, index))

    def stop(self):
        """Stop the save thread"""
        self._running = False

    def run(self):
        """Process save queue"""
        self._running = True
        try:
            import tifffile
            has_tifffile = True
        except ImportError:
            has_tifffile = False

        while self._running or not self._queue.empty():
            try:
                img, index = self._queue.get(timeout=0.1)
                filename = f"frame_{index:06d}.tiff"
                filepath = os.path.join(self._save_dir, filename)
                if has_tifffile:
                    tifffile.imwrite(filepath, img)
                else:
                    import cv2
                    cv2.imwrite(filepath, img)
            except queue.Empty:
                continue
            except Exception as e:
                _logger.error(f"Save error: {e}")

        self._running = False


class CaptureThread(QThread):
    """Thread for continuous image capture"""

    # Signals - use object type for numpy array to avoid cross-thread pickle overhead
    frame_acquired = pyqtSignal(object, float, float, float, int)  # image, min, mean, max, frame_id
    stats_updated = pyqtSignal(float, int, int, float)  # fps, frame_count, saved_count, mean_value
    error_occurred = pyqtSignal(str)  # error message
    acquisition_complete = pyqtSignal()  # when N frames captured
    saving_complete = pyqtSignal(int)  # when N frames saved (emits saved count)

    def __init__(self, stream, nodemap, save_dir=None, capture_count=0, frame_rate=0):
        super().__init__()
        self._stream = stream
        self._nodemap = nodemap
        self._save_dir = save_dir
        self._capture_count = capture_count  # 0 = unlimited
        self._frame_rate = frame_rate  # 0 = no limit
        self._running = False
        self._saved_count = 0
        self._frame_count = 0
        self._img_width = 0
        self._img_height = 0
        self._last_emit_time = 0
        self._fps_start_time = 0
        self._fps_frame_count = 0
        self._fps_mean_sum = 0.0
        self._fps_mean_count = 0
        # Saving mode - for capturing N frames during realtime
        self._saving_mode = False
        self._save_capture_count = 0
        self._save_started = False

    @property
    def saved_count(self):
        return self._saved_count

    def set_frame_rate(self, fps):
        """Set target frame rate (0 = no limit)"""
        self._frame_rate = fps

    def start_saving(self, save_dir, capture_count):
        """Start saving frames during realtime acquisition

        Args:
            save_dir: directory to save frames
            capture_count: number of frames to save
        """
        self._save_dir = save_dir
        self._save_capture_count = capture_count
        self._saving_mode = True
        self._save_started = True
        self._saved_count = 0  # Reset saved count for this saving session
        if _CAPTURE_DEBUG:
            print(f"[CAPTURE] 开始保存模式: 保存 {capture_count} 帧到 {save_dir}")

    def run(self):
        """Main capture loop"""
        self._running = True
        self._frame_count = 0
        self._saved_count = 0
        self._last_emit_time = 0
        self._fps_start_time = time.time()
        self._fps_frame_count = 0
        self._fps_mean_sum = 0.0
        self._fps_mean_count = 0
        self._log_interval = 0

        _logger.info(f"CaptureThread started: save_dir={self._save_dir}, capture_count={self._capture_count}, frame_rate={self._frame_rate}")

        # Calculate minimum interval between frames
        min_interval = 1.0 / self._frame_rate if self._frame_rate > 0 else 0

        # Get image dimensions from nodemap
        try:
            if self._nodemap:
                self._img_width = self._nodemap.width or 0
                self._img_height = self._nodemap.height or 0
                _logger.info(f"Image dimensions: {self._img_width}x{self._img_height}")
        except Exception as e:
            _logger.error(f"Failed to get image dimensions: {e}")

        if _CAPTURE_DEBUG:
            print(f"[CAPTURE] ====== CaptureThread 运行中 ======")
            print(f"[CAPTURE] 保存目录: {self._save_dir if self._save_dir else '不保存'}")
            print(f"[CAPTURE] 目标数量: {self._capture_count if self._capture_count > 0 else '无限制'}")
            print(f"[CAPTURE] 帧率限制: {self._frame_rate} Hz {'(无限制)' if self._frame_rate == 0 else ''}")
            print(f"[CAPTURE] 帧间隔: {min_interval*1000:.2f} ms")
            print(f"[CAPTURE] 图像尺寸: {self._img_width} x {self._img_height}")
            print(f"[CAPTURE] ===============================")

        while self._running:
            current_time = time.time()

            # Check if stream is open (but first check if we're still running)
            try:
                stream_open = self._stream.is_open
            except Exception as e:
                print(f"[CAPTURE] Stream is_open exception: {e}")
                stream_open = False

            if not stream_open:
                if current_time - self._log_interval > 2.0:
                    _logger.warning(f"Stream is not open, waiting...")
                    if _CAPTURE_DEBUG:
                        print(f"[CAPTURE] 等待流打开... stream.is_open={stream_open}")
                    self._log_interval = current_time
                time.sleep(0.1)
                continue

            # Retrieve buffer
            buffer = self._stream.retrieve_buffer(timeout=500)  # Increased timeout for debugging
            if buffer is None:
                # Check if we should stop (timeout is normal when stopping)
                if not self._running:
                    break
                # Log every ~2 seconds that we're still waiting
                if _CAPTURE_DEBUG and self._frame_count < 5:
                    print(f"[CAPTURE] 等待帧数据... (stream.is_open={self._stream.is_open})")
                continue

            # Track if buffer was already queued in this iteration
            buffer_queued = False

            try:
                # Get image dimensions from buffer
                width = buffer.width if buffer.width > 0 else self._img_width
                height = buffer.height if buffer.height > 0 else self._img_height

                if width <= 0 or height <= 0:
                    if _CAPTURE_DEBUG and self._frame_count < 5:
                        print(f"[CAPTURE] 跳过无效尺寸: {width}x{height}")
                    buffer_queued = True
                    self._stream.queue_buffer(buffer)
                    continue

                # Get image as numpy array - pass pixel format for correct unpacking
                pixel_format = self._nodemap.pixel_format if self._nodemap else "Mono12"
                t0 = time.time()
                img = buffer.get_numpy_array(width, height, pixel_format)
                t1 = time.time()
                if img is None:
                    if _CAPTURE_DEBUG and self._frame_count < 5:
                        print(f"[CAPTURE] 跳过空帧")
                    buffer_queued = True
                    self._stream.queue_buffer(buffer)
                    continue

                # Software frame rate limiting - check before emitting
                if min_interval > 0 and (current_time - self._last_emit_time) < min_interval:
                    buffer_queued = True
                    self._stream.queue_buffer(buffer)
                    continue

                # Calculate mean, min, max values
                mean_val = float(np.mean(img))
                min_val = float(np.min(img))
                max_val = float(np.max(img))
                t2 = time.time()
                self._fps_mean_sum += mean_val
                self._fps_mean_count += 1

                # Make a copy of the image for emit (buffer may be reused)
                img_copy = img.copy()
                t3 = time.time()

                # Emit frame signal for display
                self.frame_acquired.emit(img_copy, min_val, mean_val, max_val, buffer.block_id)
                t4 = time.time()
                self._frame_count += 1
                self._fps_frame_count += 1
                self._last_emit_time = current_time

                if self._frame_count <= 10 or self._frame_count % 50 == 0:
                    print(f"[CAPTURE] timing[{self._frame_count}]: get_numpy={t1-t0:.3f}s, mean={t2-t1:.3f}s, copy={t3-t2:.3f}s, emit={t4-t3:.3f}s")

                if _CAPTURE_DEBUG:
                    # First 10 frames print details, then every 100 frames
                    if self._frame_count <= 10 or self._frame_count % 100 == 0:
                        print(f"[CAPTURE] 帧 #{self._frame_count}: BlockID={buffer.block_id}, Min={min_val:.0f}, Mean={mean_val:.1f}, Max={max_val:.0f}, "
                              f"Size={width}x{height}, Saved={self._saved_count}/{self._capture_count if self._capture_count > 0 else '∞'}")

                self.frame_acquired.emit(img_copy, min_val, mean_val, max_val, buffer.block_id)

                # Save image if needed
                # Check if we should save (either normal capture or saving mode during realtime)
                should_save = False
                save_count_limit = 0
                if self._save_dir:
                    if self._saving_mode and self._save_started:
                        # Saving mode: save until we reach _save_capture_count
                        should_save = self._saved_count < self._save_capture_count
                        save_count_limit = self._save_capture_count
                    elif self._capture_count > 0:
                        # Normal capture mode: save until we reach _capture_count
                        should_save = self._saved_count < self._capture_count
                        save_count_limit = self._capture_count

                if should_save:
                    filepath = self._save_tiff(img)
                    if filepath:
                        self._saved_count += 1
                        if _CAPTURE_DEBUG:
                            print(f"[CAPTURE] 保存帧 #{self._saved_count}/{save_count_limit}: {filepath}")

                        # Check if saving is complete (saving mode only)
                        if self._saving_mode and self._saved_count >= self._save_capture_count:
                            if _CAPTURE_DEBUG:
                                print(f"[CAPTURE] 保存完成! 共保存 {self._saved_count} 帧")
                            self._saving_mode = False
                            self._save_started = False
                            self.saving_complete.emit(self._saved_count)
                    elif _CAPTURE_DEBUG:
                        print(f"[CAPTURE] 保存帧 #{self._saved_count + 1} 失败")

                # Emit stats - calculate FPS ourselves
                elapsed = current_time - self._fps_start_time
                if elapsed >= 1.0:
                    fps = self._fps_frame_count / elapsed
                    mean_avg = self._fps_mean_sum / self._fps_mean_count if self._fps_mean_count > 0 else 0.0
                    if _CAPTURE_DEBUG and fps > 0:
                        print(f"[CAPTURE] FPS统计: {fps:.2f} fps, 总帧={self._frame_count}, 已保存={self._saved_count}")
                    self.stats_updated.emit(fps, self._frame_count, self._saved_count, mean_avg)
                    self._fps_start_time = current_time
                    self._fps_frame_count = 0
                    self._fps_mean_sum = 0.0
                    self._fps_mean_count = 0

                # Check if done - use _frame_count (received frames), not _saved_count
                # because single/capture_n mode may not save but should still stop after N frames
                if self._capture_count > 0 and self._frame_count >= self._capture_count:
                    if _CAPTURE_DEBUG:
                        print(f"[CAPTURE] ====== 采集完成 ======")
                        print(f"[CAPTURE] 总帧数: {self._frame_count}")
                        print(f"[CAPTURE] 已保存: {self._saved_count}")
                        print(f"[CAPTURE] =========================")
                    self._running = False
                    self.acquisition_complete.emit()
                    # Queue the buffer before exiting - the stream needs it back
                    buffer_queued = True
                    self._stream.queue_buffer(buffer)

            except Exception as e:
                _logger.error(f"Error processing buffer: {e}")
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] 错误: {e}")
                self.error_occurred.emit(str(e))

            finally:
                # Return buffer to stream only if not already queued in try block
                if not buffer_queued:
                    try:
                        self._stream.queue_buffer(buffer)
                    except Exception as e:
                        _logger.error(f"Failed to queue buffer: {e}")

        if _CAPTURE_DEBUG:
            print(f"[CAPTURE] ====== CaptureThread 退出 ======")
            print(f"[CAPTURE] 最终统计: 总帧={self._frame_count}, 保存={self._saved_count}")
            print(f"[CAPTURE] ==================================")

        self._running = False

    def increment_saved_count(self):
        """Increment saved count - called from main thread after save"""
        self._saved_count += 1

    def stop(self):
        """Stop capture"""
        if _CAPTURE_DEBUG:
            print(f"[CAPTURE] ====== 停止采集 ======")
            print(f"[CAPTURE] 停止请求已发送, 当前帧数={self._frame_count}, 已保存={self._saved_count}")
            print(f"[CAPTURE] =========================")
        self._running = False

    def _save_tiff(self, img):
        """Save image as TIFF. Returns filepath if successful, None otherwise."""
        filepath = None
        try:
            # Create directory if it doesn't exist
            if not os.path.exists(self._save_dir):
                os.makedirs(self._save_dir, exist_ok=True)
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] 创建保存目录: {self._save_dir}")

            import tifffile
            from datetime import datetime
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
            filename = f"{timestamp}_{self._saved_count:04d}.tiff"
            filepath = os.path.join(self._save_dir, filename)
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 尝试保存: {filepath}, img.shape={img.shape}, img.dtype={img.dtype}")
            tifffile.imwrite(filepath, img)
            return filepath
        except ImportError:
            try:
                import cv2
                from datetime import datetime
                timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
                filename = f"{timestamp}_{self._saved_count:04d}.tiff"
                filepath = os.path.join(self._save_dir, filename)
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] 尝试用cv2保存: {filepath}, img.shape={img.shape}, img.dtype={img.dtype}")
                cv2.imwrite(filepath, img)
                return filepath
            except Exception as e:
                _logger.error(f"Failed to save TIFF (cv2): {e}")
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] cv2保存失败: {e}")
                return None
        except Exception as e:
            _logger.error(f"Failed to save TIFF: {e}")
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] tifffile保存失败: {e}, img.shape={img.shape}, img.dtype={img.dtype}")
            return None


class MainWindow(QMainWindow):
    """Main application window"""

    def __init__(self):
        super().__init__()

        self._device = None
        self._nodemap = None
        self._discovery = None
        self._selected_device_index = -1
        self._capture_thread = None
        self._save_thread = None
        self._current_capture_mode = None
        self._img_width = 0
        self._img_height = 0

        # Latest frame buffer for display throttling
        self._latest_frame = None
        self._latest_frame_mean = 0.0
        self._latest_frame_id = 0
        self._frame_lock = threading.Lock()

        self._init_ui()
        self._init_device()

    def _init_ui(self):
        """Initialize UI components"""
        self.setWindowTitle("OCT相机采集")
        self.setGeometry(100, 100, 1200, 800)

        # Central widget with horizontal layout
        central_widget = QWidget()
        self.setCentralWidget(central_widget)
        layout = QHBoxLayout(central_widget)

        # Left panel - control panel
        self.control_panel = ControlPanel()
        self.control_panel.setMinimumWidth(280)
        self.control_panel.setMaximumWidth(320)
        layout.addWidget(self.control_panel)

        # Right panel - preview and status
        right_widget = QWidget()
        right_layout = QVBoxLayout(right_widget)

        # Preview widget
        self.preview_widget = PreviewWidget()
        right_layout.addWidget(self.preview_widget, 1)

        # Status bar
        self.status_bar = StatusBar()
        right_layout.addWidget(self.status_bar)

        layout.addWidget(right_widget, 1)

        # Connect signals
        self.control_panel.refresh_clicked.connect(self._on_refresh)
        self.control_panel.connect_clicked.connect(self._on_connect)
        self.control_panel.disconnect_clicked.connect(self._on_disconnect)
        self.control_panel.realtime_clicked.connect(self._on_realtime)
        self.control_panel.save_n_clicked.connect(self._on_save_n)
        self.control_panel.stop_clicked.connect(self._on_stop)
        self.control_panel.device_selected.connect(self._on_device_selected)
        self.control_panel.exposure_changed.connect(self._on_exposure_changed)
        self.control_panel.gain_mode_changed.connect(self._on_gain_mode_changed)
        self.control_panel.gain_level_changed.connect(self._on_gain_level_changed)
        self.control_panel.pixel_format_changed.connect(self._on_pixel_format_changed)
        self.control_panel.frame_rate_changed.connect(self._on_frame_rate_changed)

    def _init_device(self):
        """Initialize device discovery"""
        try:
            self._discovery = DeviceDiscovery()
        except Exception as e:
            _logger.error(f"Failed to initialize device discovery: {e}")

    def _on_refresh(self):
        """Handle refresh button click"""
        try:
            if not self._discovery:
                self.status_bar.show_error("Device discovery not initialized")
                return

            self.status_bar.showMessage("Searching for devices...")
            devices = self._discovery.find(timeout=5000)
            device_names = [f"{d.name} ({d.serial_number})" for d in devices]
            self.control_panel.set_devices(device_names)

            if devices:
                self.status_bar.showMessage(f"Found {len(devices)} device(s)", 3000)
            else:
                self.status_bar.showMessage("No devices found", 3000)

        except Exception as e:
            self.status_bar.show_error(f"Refresh failed: {e}")

    def _on_device_selected(self, index):
        """Handle device selection"""
        self._selected_device_index = index
        _logger.debug(f"Device selected: {index}")

    def _on_connect(self):
        """Handle connect button click"""
        try:
            if not self._discovery:
                self.status_bar.show_error("Please refresh device list first")
                return

            devices = self._discovery.devices
            if not devices or self._selected_device_index < 0 or self._selected_device_index >= len(devices):
                self.status_bar.show_error("Please select a device")
                return

            # Get device info and create device
            device_info = devices[self._selected_device_index]
            self._device = Device(device_info)

            # Connect
            if not self._device.connect():
                self.status_bar.show_error("Failed to connect to device")
                self._device = None
                return

            # Get nodemap
            self._nodemap = self._device.nodemap

            # Load camera parameters
            self._load_camera_params()

            # Update UI
            self.control_panel.set_connected(True)
            self.status_bar.set_connection_status(True, device_info.name)

            # Get image dimensions
            if self._nodemap:
                self._img_width = self._nodemap.width or 0
                self._img_height = self._nodemap.height or 0

        except Exception as e:
            self.status_bar.show_error(f"Connection failed: {e}")
            if self._device:
                self._device = None

    def _on_disconnect(self):
        """Handle disconnect button click"""
        try:
            # Stop capture if running
            if self._capture_thread and self._capture_thread.isRunning():
                self._on_stop()

            # Stop save thread if running
            if self._save_thread and self._save_thread.isRunning():
                self._save_thread.stop()
                self._save_thread.wait(1000)

            # Close stream
            if self._device:
                try:
                    self._device.close_stream()
                    self._device.disconnect()
                except:
                    pass
                self._device = None

            self._nodemap = None
            self.control_panel.set_connected(False)
            self.status_bar.set_connection_status(False)
            self.preview_widget.clear()
            self.status_bar.showMessage("Disconnected", 3000)

        except Exception as e:
            self.status_bar.show_error(f"Disconnect failed: {e}")

    def _load_camera_params(self):
        """Load camera parameters to UI"""
        if not self._nodemap:
            return

        try:
            # Set default pixel format to Mono14
            self._nodemap.pixel_format = "Mono14"

            # Read actual pixel format from camera (not assumed)
            pixel_fmt = self._nodemap.pixel_format
            self.control_panel.set_pixel_format(pixel_fmt)
            _logger.debug(f"Pixel format: requested=Mono14, actual={pixel_fmt}")

            # Determine if we're in 14-bit mode based on ACTUAL camera format
            is_14bit = (pixel_fmt != "Mono12")

            # HCG only available in Mono12
            self.control_panel.set_hcg_enabled(not is_14bit)
            _logger.debug(f"HCG enabled: {not is_14bit} (is_14bit={is_14bit})")

            # Set gain mode to LCG (low conversion gain) - available in both modes
            self._nodemap.conversion_gain = "LCG"
            self.control_panel.set_gain_mode("LCG")
            _logger.debug("Default gain mode set to: LCG")

            # Gain level only available in Mono12
            self.control_panel.set_gain_level("GainX1")
            self.control_panel.set_gain_level_enabled(not is_14bit)
            _logger.debug(f"Gain level enabled: {not is_14bit} (is_14bit={is_14bit})")

            # Get exposure time range from camera (GenICam pMin/pMax already accounts for pixel format)
            try:
                exp_range = self._nodemap.exposure_time_range
                if exp_range:
                    self.control_panel.set_exposure_range(exp_range[0], exp_range[1])
                    _logger.debug(f"Exposure time range: {exp_range}")
                else:
                    self.control_panel.set_exposure_range(0.001, 10000)
            except Exception as e:
                _logger.warning(f"Failed to get exposure range: {e}")
                self.control_panel.set_exposure_range(0.001, 10000)

            exp = self._nodemap.exposure_time
            if exp is not None:
                self.control_panel.set_exposure_value(exp)

            # Frame rate - use FrameRate_FPS node (correct GenICam name)
            try:
                fps_range = self._nodemap.frame_rate_range
                if fps_range:
                    self.control_panel.set_frame_rate_range(fps_range[0], fps_range[1])
                    _logger.debug(f"Frame rate range: {fps_range}")
                else:
                    self.control_panel.set_frame_rate_range(0.1, 1000.0)
            except Exception as e:
                _logger.warning(f"Failed to get frame rate range: {e}")
                self.control_panel.set_frame_rate_range(0.1, 1000.0)

            # Try to get current frame rate
            try:
                current_fps = self._nodemap.frame_rate
                if current_fps and current_fps > 0:
                    self.control_panel.set_frame_rate_value(current_fps)
                    _logger.debug(f"Current frame rate: {current_fps}")
            except Exception as e:
                _logger.warning(f"Failed to get frame rate: {e}")

            # Update max frame rate based on current exposure
            self._update_max_frame_rate()

            # Image dimensions
            self._img_width = self._nodemap.width or 0
            self._img_height = self._nodemap.height or 0

        except Exception as e:
            _logger.error(f"Failed to load parameters: {e}")
            self.status_bar.show_error(f"Failed to load parameters: {e}")

    # ========== Parameter Change Handlers ==========

    def _on_exposure_changed(self, value):
        """Handle exposure time change"""
        if not self._nodemap:
            return

        try:
            if not self._nodemap.set_float("ExposureTime_ms", value):
                self.status_bar.show_error("Failed to set exposure time")
            else:
                self._update_max_frame_rate()

        except Exception as e:
            _logger.error(f"Exposure error: {e}")
            self.status_bar.show_error(f"Exposure error: {e}")

    def _on_gain_mode_changed(self, mode):
        """Handle gain mode change"""
        if not self._nodemap:
            return

        try:
            # Debug: print available enum entries
            hcg_avail = self._nodemap.is_hcg_available()
            pixel_fmt = self._nodemap.pixel_format
            print(f"[DEBUG] _on_gain_mode_changed: mode={mode}, is_hcg_available={hcg_avail}, pixel_format={pixel_fmt}")
            entries = self._nodemap.get_enum_entries("ConversionGain")
            print(f"[DEBUG] ConversionGain available entries: {entries}")
            current_before = self._nodemap.get_enum("ConversionGain")
            print(f"[DEBUG] ConversionGain before set: {current_before}")

            # Check if HCG is being requested when not available (14-bit mode)
            if mode == "HCG" and not self._nodemap.is_hcg_available():
                self.status_bar.showMessage("HCG only available in 12-bit mode", 3000)
                return

            success = self._nodemap.set_enum("ConversionGain", mode)
            print(f"[DEBUG] ConversionGain set_enum result: {success}")
            current_after = self._nodemap.get_enum("ConversionGain")
            print(f"[DEBUG] ConversionGain after set: {current_after}")

            if success:
                self.status_bar.showMessage(f"Gain mode: {mode}", 2000)
            else:
                error = self._nodemap.get_last_error()
                print(f"[DEBUG] Failed to set ConversionGain: {error}")
                self.status_bar.show_error("Failed to set gain mode")

        except Exception as e:
            _logger.error(f"Gain mode error: {e}")
            self.status_bar.show_error(f"Gain mode error: {e}")

    def _on_gain_level_changed(self, level):
        """Handle gain level change - 可在采集过程中直接切换增益档位"""
        print(f"[DEBUG] _on_gain_level_changed ENTRY: level={level}")
        if not self._nodemap:
            print(f"[DEBUG] _on_gain_level_changed: _nodemap is None")
            return

        try:
            print(f"[DEBUG] AnalogGain: user selected {level}")

            # Check if AnalogGain is available (only in Mono12 mode)
            is_avail = self._nodemap.is_analog_gain_available()
            pixel_fmt = self._nodemap.pixel_format
            print(f"[DEBUG] AnalogGain available: {is_avail}, pixel_format: {pixel_fmt}")
            if not is_avail:
                self.status_bar.showMessage("AnalogGain only works in Mono12 mode", 3000)
                return

            # 使用符号名称设置（如 "GainX8"），不使用数字值
            success = self._nodemap.set_enum("AnalogGain", level)
            print(f"[DEBUG] AnalogGain set_enum result: {success}")

            # 验证设置是否真的生效
            if success:
                current = self._nodemap.get_enum("AnalogGain")
                print(f"[DEBUG] AnalogGain after set: {current}")
                self.status_bar.showMessage(f"Gain: {level}", 2000)
            else:
                error_msg = self._nodemap.get_last_error()
                print(f"[DEBUG] Failed to set AnalogGain: {error_msg}")
                self.status_bar.show_error(f"Failed to set gain to {level}")

        except Exception as e:
            self.status_bar.show_error(f"Gain error: {e}")

    def _on_pixel_format_changed(self, fmt):
        """Handle pixel format change - ONLY set format, caller handles acquisition"""
        print(f"[MAINWINDOW] _on_pixel_format_changed: {fmt}")
        if not self._nodemap:
            return

        try:
            # IMPORTANT: Camera requires acquisition to be fully stopped before changing PixelFormat
            # Stop acquisition and close stream before changing pixel format
            if self._capture_thread and self._capture_thread.isRunning():
                print(f"[DEBUG] PixelFormat: Capture is running, stopping first...")
                self._capture_thread.stop()
                self._capture_thread.wait(2000)
                try:
                    self._nodemap.stop_acquisition()
                except:
                    pass
                # Wait for camera to fully stop
                import time
                time.sleep(0.5)
                print(f"[DEBUG] PixelFormat: Capture stopped, now closing stream...")

            # Close stream to release camera buffers
            self._device.close_stream()
            import time
            time.sleep(0.5)  # Give camera time to process

            _logger.debug(f"Setting PixelFormat to {fmt}")

            # Debug: check current pixel format before change
            old_fmt = self._nodemap.pixel_format
            _logger.debug(f"Pixel format before change: {old_fmt}")

            # Debug: check if node exists
            node_exists = self._nodemap.node_exists('PixelFormat')
            print(f"[DEBUG] PixelFormat node exists: {node_exists}")

            # Debug: print available pixel format entries
            entries = self._nodemap.get_enum_entries("PixelFormat")
            print(f"[DEBUG] PixelFormat available entries: {entries}")

            print(f"[CAPTURE] === 切换像素格式: 正在设置 {fmt} ===")
            success = self._nodemap.set_enum("PixelFormat", fmt)
            print(f"[CAPTURE] === 切换像素格式: set_enum结果={success} ===")
            _logger.debug(f"set_enum result: {success}")

            if not success:
                error_msg = self._nodemap.get_last_error()
                print(f"[DEBUG] PixelFormat set failed, error: {error_msg}")
                _logger.error(f"Failed to set PixelFormat to {fmt}: {error_msg}")
                self.status_bar.show_error(f"Failed to set pixel format: {error_msg}")
                return

            # Verify the change took effect
            import time
            time.sleep(0.5)  # Give camera time to process pixel format change

            new_fmt = self._nodemap.pixel_format
            print(f"[DEBUG] PixelFormat after change: old={old_fmt}, requested={fmt}, actual={new_fmt}")
            _logger.debug(f"Pixel format after change: {new_fmt}")

            if new_fmt != fmt:
                _logger.warning(f"Pixel format mismatch: set={fmt}, got={new_fmt}")
                print(f"[DEBUG] WARNING: Pixel format mismatch!")

            print(f"[DEBUG] PixelFormat change complete, device ready for new capture")

            # HCG/LCG only available in Mono12 mode
            hcg_available = self._nodemap.is_hcg_available()
            _logger.debug(f"HCG available after format change: {hcg_available}")
            self.control_panel.set_hcg_enabled(hcg_available)

            # If switching away from Mono12, reset gain mode to LCG if needed
            if not hcg_available:
                current_gain = self._nodemap.get_enum("ConversionGain")
                _logger.debug(f"Current gain mode: {current_gain}")
                if current_gain == "HCG":
                    lcg_success = self._nodemap.set_enum("ConversionGain", "LCG")
                    _logger.debug(f"Set LCG result: {lcg_success}")
                self.control_panel.set_gain_mode("LCG")
                self.status_bar.showMessage("Gain mode reset to LCG (HCG not available in Mono14)", 3000)

            # AnalogGain is only available in Mono12 mode
            if fmt != "Mono12":
                self.control_panel.set_gain_level("GainX1")
                self.control_panel.set_gain_level_enabled(False)
                self.status_bar.showMessage("AnalogGain disabled (not available in Mono14)", 3000)
                # Set exposure time to 0.5ms for Mono14
                self._nodemap.exposure_time = 0.5
                self.control_panel.set_exposure_value(0.5)
                self.status_bar.showMessage("Exposure set to 0.5ms for Mono14", 3000)
            else:
                self.control_panel.set_gain_level_enabled(True)

            # Update exposure time range from camera
            try:
                exp_range = self._nodemap.exposure_time_range
                if exp_range:
                    self.control_panel.set_exposure_range(exp_range[0], exp_range[1])
                    _logger.debug(f"Exposure range updated: {exp_range}")
            except Exception as e:
                _logger.warning(f"Failed to get updated exposure range: {e}")

            # Update max frame rate
            self._update_max_frame_rate()

        except Exception as e:
            _logger.error(f"Pixel format error: {e}")
            self.status_bar.show_error(f"Pixel format error: {e}")

    def _on_frame_rate_changed(self, value):
        """Handle frame rate change"""
        if not self._nodemap:
            return

        try:
            success = self._nodemap.set_float("FrameRate_FPS", value)
            if success:
                self.status_bar.showMessage(f"Frame rate: {value} Hz", 2000)
            else:
                self.status_bar.show_error("Failed to set frame rate")

        except Exception as e:
            _logger.error(f"Frame rate error: {e}")
            self.status_bar.show_error(f"Frame rate error: {e}")

    def _update_max_frame_rate(self):
        """Update max frame rate based on current exposure time"""
        if not self._nodemap:
            return

        try:
            exp_time = self._nodemap.exposure_time
            if exp_time and exp_time > 0:
                max_fps = 1000.0 / exp_time  # exposure in ms, fps = 1000 / exposure
                self.control_panel.set_max_frame_rate(max_fps)
        except Exception as e:
            _logger.warning(f"Failed to update max frame rate: {e}")

    def _restart_capture_if_needed(self):
        """如果正在采集，重启采集以应用新参数"""
        if not self._capture_thread or not self._capture_thread.isRunning():
            return

        mode = self._current_capture_mode or "realtime"
        self._current_capture_mode = None

        # 停止当前采集 (don't wait - prevents UI blocking)
        self._capture_thread.stop()
        if self._nodemap:
            try:
                self._nodemap.stop_acquisition()
            except:
                pass

        # 重新开始采集
        self._start_capture(mode)

    # ========== Acquisition Control Handlers ==========

    def _on_realtime(self):
        """Handle realtime acquisition button click"""
        if _CAPTURE_DEBUG:
            save_path = self.control_panel.get_save_path()
            frame_rate = self.control_panel.get_frame_rate()
            exposure = self._nodemap.exposure_time if self._nodemap else 0
            print(f"[CAPTURE] ================== 实时采集 START ==================")
            print(f"[CAPTURE] 模式: 实时采集 (连续采集)")
            print(f"[CAPTURE] 保存路径: {save_path} (注意: 实时模式不保存)")
            print(f"[CAPTURE] 目标帧率: {frame_rate} Hz")
            print(f"[CAPTURE] 当前曝光: {exposure:.3f} ms")
            print(f"[CAPTURE] 像素格式: {self._nodemap.pixel_format if self._nodemap else 'N/A'}")
            print(f"[CAPTURE] 图像尺寸: {self._img_width} x {self._img_height}")
            print(f"[CAPTURE] =====================================================")

        # 设置实时采集模式，启用保存N帧按钮
        self.control_panel.set_realtime_mode(True)
        self._start_capture(mode="realtime")

    def _on_save_n(self):
        """Handle capture N frames button click

        如果正在实时采集，直接从当前流保存N帧
        否则启动新的采集流程
        """
        if not self._device or not self._device.is_connected:
            self.status_bar.show_error("Device not connected")
            return

        save_path = self.control_panel.get_save_path()
        capture_count = self.control_panel.get_capture_count()

        if _CAPTURE_DEBUG:
            exposure = self._nodemap.exposure_time if self._nodemap else 0
            print(f"[CAPTURE] ================== 采集N帧 START ==================")
            print(f"[CAPTURE] 模式: 采集N帧")
            print(f"[CAPTURE] 保存路径: {save_path}")
            print(f"[CAPTURE] 采集数量: {capture_count} 帧")
            print(f"[CAPTURE] 当前曝光: {exposure:.3f} ms")
            print(f"[CAPTURE] 像素格式: {self._nodemap.pixel_format if self._nodemap else 'N/A'}")
            print(f"[CAPTURE] 图像尺寸: {self._img_width} x {self._img_height}")
            print(f"[CAPTURE] =====================================================")

        # 如果正在实时采集，直接从当前流保存N帧
        if self._current_capture_mode == "realtime" and self._capture_thread and self._capture_thread.isRunning():
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 实时采集中，直接保存 {capture_count} 帧...")

            # 禁用采集N帧按钮并显示进度条
            self.control_panel.set_capturing_n(True)
            self.control_panel.show_progress(capture_count)

            # 直接复用当前 CaptureThread，开始保存
            self._capture_thread.start_saving(save_path, capture_count)
            self.status_bar.showMessage(f"Saving {capture_count} frames from realtime stream...")
        else:
            # 非实时模式，启动新的采集流程
            self._start_capture(mode="capture_n")

    def _start_capture(self, mode):
        """Start acquisition with specified mode

        Args:
            mode: "realtime" or "capture_n"
        """
        if not self._device or not self._device.is_connected:
            self.status_bar.show_error("Device not connected")
            return

        try:
            # Stop existing capture
            old_stream = None
            if self._capture_thread and self._capture_thread.isRunning():
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] 停止旧采集线程...")
                self._capture_thread.stop()
                try:
                    self._nodemap.stop_acquisition()
                except:
                    pass
                # 不等待线程停止，避免阻塞主线程
                # 线程会在下次 retrieve_buffer 时检测到 _running=False 并退出

            # 关闭旧 Stream（释放相机端流通道，否则再次创建会失败）
            if self._device._stream:
                old_stream_handle = self._device._stream._handle
                print(f"[CAPTURE] 关闭Stream: 旧_handle={old_stream_handle}")
            self._device.close_stream()
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 已关闭旧 Stream, device._stream={self._device._stream}")

            # Debug: check device type first
            device_type = self._device.device_type
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 设备类型: {device_type}")
                print(f"[CAPTURE] 设备是否连接: {self._device.is_connected}")

            # ========== GigE 配置（SDK自动处理IP，这里仅协商PacketSize） ==========
            if device_type == DeviceType.GIGE:
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] 尝试协商PacketSize...")
                if self._device.negotiate_packet_size(0):  # 0 = auto
                    if _CAPTURE_DEBUG:
                        print(f"[CAPTURE] PacketSize协商成功")
                else:
                    if _CAPTURE_DEBUG:
                        print(f"[CAPTURE] PacketSize协商失败，但继续...")
                # SDK会自动处理目标IP，无需手动设置

            # Now get stream - AFTER GigE configuration is done
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 正在获取Stream...")
            stream = self._device.stream
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] Stream获取完成: handle={stream.handle if stream else None}, last_error={stream.last_error if stream else 'N/A'}")
            if not stream:
                self.status_bar.show_error("Failed to create stream")
                return

            # Check if stream has an error from creation
            if stream.last_error:
                self.status_bar.show_error(f"Stream creation error: {stream.last_error}")
                return

            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 流获取成功: is_open={stream.is_open}")
                print(f"[CAPTURE] stream.handle={stream.handle}")
                print(f"[CAPTURE] stream.channel_id={stream.channel_id}")
                print(f"[CAPTURE] 准备设置流模式...")


            # GigE: Set stream destination IP to this host
            if device_type == DeviceType.GIGE:
                # Get host IP from the network interface (camera subnet)
                # 主机IP: 169.254.148.166 (电脑本地网卡IP)
                host_ip_int = self._nodemap.ip_str_to_int("169.254.148.166")
                print(f"[CAPTURE] GigE配置: 主机IP=169.254.148.166 (hex=0x{host_ip_int:08X})")

                if host_ip_int:
                    # Check if node exists first
                    node_exists = self._nodemap.node_exists('GevStreamChannelDestinationAddress')
                    print(f"[CAPTURE] GevStreamChannelDestinationAddress exists: {node_exists}")

                    if node_exists:
                        result = self._nodemap.set_stream_destination_ip(host_ip_int)
                        print(f"[CAPTURE] set_stream_destination_ip result: {result}")
                    else:
                        print(f"[CAPTURE] WARNING: GevStreamChannelDestinationAddress node not found, skipping...")

                # GigE diagnostic info
                dest_ip = self._nodemap.get_stream_destination_ip()
                cam_ip = self._nodemap.get_camera_ip()
                cam_ip_str = self._nodemap.ip_int_to_str(cam_ip) if cam_ip else "N/A"
                dest_ip_str = self._nodemap.ip_int_to_str(dest_ip) if dest_ip else "None"
                print(f"[CAPTURE] GigE诊断: 目标IP={dest_ip_str}, 相机IP={cam_ip_str}")

            # Debug: check stream stats before starting capture
            fps, fcount, err, bw = stream.get_stats()
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 采集前StreamStats: fps={fps:.2f}, frames={fcount}, errors={err}, bw={bw:.2f}")

            # Configure stream - use latest mode for realtime display
            stream.set_retrieve_mode(stream.LATEST_MODE)
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 流模式: LATEST_MODE (丢弃旧帧，保留最新)")

            # Determine capture parameters
            # Only save when capturing N frames
            save_dir = self.control_panel.get_save_path() if mode == "capture_n" else None
            capture_count = 0 if mode == "realtime" else self.control_panel.get_capture_count()
            frame_rate = self.control_panel.get_frame_rate() if mode == "realtime" else 0

            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] ========== 采集参数 ==========")
                print(f"[CAPTURE] 采集模式: {mode}")
                print(f"[CAPTURE] 保存目录: {save_dir if save_dir else '不保存'}")
                print(f"[CAPTURE] 采集数量: {capture_count} ({'无限制' if capture_count == 0 else '有限'})")
                print(f"[CAPTURE] 帧率限制: {frame_rate} Hz ({'无限制' if frame_rate == 0 else '有限制'})")
                print(f"[CAPTURE] ===============================")

            # Create CaptureThread first
            self._capture_thread = CaptureThread(stream, self._nodemap, save_dir, capture_count, frame_rate)
            # Use QueuedConnection for frame_acquired to ensure UI updates happen in main thread
            self._capture_thread.frame_acquired.connect(self._on_frame_acquired, Qt.QueuedConnection)
            self._capture_thread.stats_updated.connect(self._on_stats_updated, Qt.QueuedConnection)
            self._capture_thread.error_occurred.connect(self._on_capture_error, Qt.QueuedConnection)
            self._capture_thread.acquisition_complete.connect(self._on_acquisition_complete, Qt.QueuedConnection)
            self._capture_thread.saving_complete.connect(self._on_saving_complete, Qt.QueuedConnection)
            self._capture_thread.start()

            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 采集线程已启动 (TID: {int(self._capture_thread.currentThreadId())})")

            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] 采集线程已启动 (TID: {int(self._capture_thread.currentThreadId())})")

            # Start acquisition on camera AFTER thread is ready
            try:
                print(f"[CAPTURE] 准备发送 AcquisitionStart...")
                result = self._nodemap.start_acquisition()
                print(f"[CAPTURE] AcquisitionStart result={result}")
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] 相机开始采集命令已发送, result={result}")

                # Verify acquisition actually started by checking stream stats
                import time
                time.sleep(1.0)  # Wait longer for camera to start sending
                fps, fcount, err, bw = stream.get_stats()
                print(f"[CAPTURE] 采集启动后StreamStats: fps={fps:.2f}, frames={fcount}, errors={err}, bw={bw:.2f}")
                if _CAPTURE_DEBUG:
                    print(f"[CAPTURE] 采集启动后StreamStats: fps={fps:.2f}, frames={fcount}, errors={err}, bw={bw:.2f}")
                    print(f"[CAPTURE] 如果 fps=0 且 bw=0，说明相机没有发送数据！")
            except Exception as e:
                _logger.error(f"Failed to start acquisition: {e}")
                self.status_bar.show_error(f"Failed to start acquisition: {e}")

            self.control_panel.set_capturing(True)
            self._current_capture_mode = mode  # Remember current mode
            self.status_bar.showMessage(f"{mode} capturing...")

        except Exception as e:
            self.status_bar.show_error(f"Start failed: {e}")

    def _on_stop(self):
        """Handle stop button click"""
        try:
            if _CAPTURE_DEBUG:
                print(f"[CAPTURE] ================== 停止操作 ==================")
                if self._capture_thread:
                    print(f"[CAPTURE] 当前帧数: {self._capture_thread._frame_count}")
                    print(f"[CAPTURE] 已保存帧数: {self._capture_thread._saved_count}")
                print(f"[CAPTURE] 正在停止采集...")
                print(f"[CAPTURE] ===========================================")

            # Stop acquisition immediately via SDK
            if self._nodemap:
                try:
                    self._nodemap.stop_acquisition()
                    if _CAPTURE_DEBUG:
                        print(f"[CAPTURE] 相机停止采集命令已发送")
                except:
                    pass

            # Stop capture thread - don't wait in UI thread
            # This allows queued signals to be processed
            if self._capture_thread and self._capture_thread.isRunning():
                self._capture_thread.stop()
                # Note: don't call wait() here as it blocks the UI thread
                # and prevents QueuedConnection signals from being processed

            self.control_panel.set_capturing(False)
            self.control_panel.set_realtime_mode(False)  # 退出实时采集模式，禁用保存N帧按钮
            self.control_panel.hide_progress()
            self.status_bar.showMessage("Stopped", 2000)

            # Clear latest frame buffer
            with self._frame_lock:
                self._latest_frame = None

        except Exception as e:
            self.status_bar.show_error(f"Stop failed: {e}")

    def _on_frame_acquired(self, image, min_val, mean_val, max_val, frame_id):
        """Handle acquired frame - display immediately"""
        print(f"[MAINWINDOW] _on_frame_acquired called: frame_id={frame_id}, min={min_val:.0f}, mean={mean_val:.1f}, max={max_val:.0f}, thread={int(QThread.currentThreadId())}")
        # Check image shape after cross-thread transfer (QueuedConnection can corrupt numpy array)
        img = image
        if len(img.shape) == 1:
            # Reshape if 1D (can happen with QueuedConnection pickle issue)
            expected_pixels = self._img_width * self._img_height
            if expected_pixels > 0 and img.size == expected_pixels:
                img = img.reshape((self._img_height, self._img_width))
            else:
                print(f"[MAINWINDOW] Frame reshape failed: shape={img.shape}, size={img.size}, expected={expected_pixels}")
                return
        print(f"[MAINWINDOW] Calling preview_widget.update_image, img shape={img.shape}")
        self.preview_widget.update_image(img, min_val, mean_val, max_val)

    def _on_stats_updated(self, fps, frame_count, saved_count, mean_value):
        """Handle stats update"""
        self.preview_widget.update_stats(fps, frame_count, mean_value)
        self.status_bar.set_frame_count(frame_count)
        self.status_bar.set_saved_count(saved_count)
        self.status_bar.set_fps(fps)

        # 更新进度条（如果在采集N帧）
        if self._capture_thread and self._capture_thread._saving_mode:
            self.control_panel.update_progress(saved_count)

    def _on_capture_error(self, error_msg):
        """Handle capture error"""
        self.status_bar.show_error(f"Capture error: {error_msg}")

    def _on_acquisition_complete(self):
        """Handle acquisition complete"""
        if _CAPTURE_DEBUG:
            print(f"[CAPTURE] ============== 采集完成回调 ==============")
            if self._capture_thread:
                print(f"[CAPTURE] 采集模式: {self._current_capture_mode}")
                print(f"[CAPTURE] 总帧数: {self._capture_thread._frame_count}")
                print(f"[CAPTURE] 已保存帧数: {self._capture_thread._saved_count}")
                if self._capture_thread._save_dir:
                    print(f"[CAPTURE] 保存路径: {self._capture_thread._save_dir}")
            print(f"[CAPTURE] ==========================================")

        self.control_panel.set_capturing(False)
        self.control_panel.set_realtime_mode(False)  # 退出实时采集模式
        self.control_panel.hide_progress()
        if self._capture_thread:
            self.status_bar.showMessage(f"Capture complete - {self._capture_thread.saved_count} frames saved")
        if self._nodemap:
            self._nodemap.stop_acquisition()

        # Clear latest frame buffer
        with self._frame_lock:
            self._latest_frame = None

    def _on_saving_complete(self, saved_count):
        """Handle saving N frames complete during realtime acquisition

        Args:
            saved_count: number of frames saved
        """
        if _CAPTURE_DEBUG:
            print(f"[CAPTURE] ============== 保存完成回调 ==============")
            print(f"[CAPTURE] 已保存帧数: {saved_count}")
            print(f"[CAPTURE] 实时采集继续中...")
            print(f"[CAPTURE] ==========================================")

        # 重新启用采集N帧按钮并隐藏进度条
        self.control_panel.set_capturing_n(False)
        self.control_panel.hide_progress()
        self.status_bar.showMessage(f"Saved {saved_count} frames from realtime stream", 3000)

    def closeEvent(self, event):
        """Handle window close"""
        # Stop capture
        if self._capture_thread and self._capture_thread.isRunning():
            self._capture_thread.stop()
            self._capture_thread.wait(3000)

        # Stop save thread
        if self._save_thread and self._save_thread.isRunning():
            self._save_thread.stop()
            self._save_thread.wait(1000)

        # Disconnect device
        if self._device:
            try:
                if self._nodemap:
                    self._nodemap.stop_acquisition()
                self._device.close_stream()
                self._device.disconnect()
            except:
                pass

        event.accept()
