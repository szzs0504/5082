# acquisition.py - Acquisition task management
import os
import logging
import time
import queue
import threading
from enum import Enum
from dataclasses import dataclass
from typing import Optional, Callable
import numpy as np

import sys
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from PyQt5.QtCore import QThread, pyqtSignal

import sys
import os
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from sdk import Stream

# Try to import tifffile for saving images
try:
    import tifffile
    HAS_TIFFFILE = True
except ImportError:
    HAS_TIFFFILE = False

_logger = logging.getLogger(__name__)


class AcquisitionMode(Enum):
    """Acquisition mode"""
    REALTIME = 'realtime'      # Continuous capture, display only
    CAPTURE_N = 'capture_n'    # Capture N frames and save
    ACCUMULATE_N = 'accumulate_n'  # Accumulate N frames and save result
    CONTINUOUS_SAVE = 'continuous_save'  # Continuous capture and save


@dataclass
class CaptureConfig:
    """Capture configuration"""
    mode: AcquisitionMode = AcquisitionMode.REALTIME
    save_dir: Optional[str] = None
    capture_count: int = 0  # 0 = unlimited
    frame_rate_limit: float = 0  # 0 = no limit
    pixel_format: str = 'Mono14'


class CaptureStats:
    """Capture statistics"""
    def __init__(self):
        self.fps = 0.0
        self.frame_count = 0
        self.saved_count = 0
        self.error_count = 0
        self.bandwidth = 0.0  # MB/s
        self.min_val = 0.0
        self.mean_val = 0.0
        self.max_val = 0.0
        self.start_time = time.time()
        self._frame_times = []
        self._fps_window = 1.0  # 1 second window for FPS calculation
        self._frame_values = []  # For mean calculation

    def update_fps(self):
        """Update FPS based on recent frames"""
        now = time.time()
        # Remove old entries
        self._frame_times = [t for t in self._frame_times if now - t < self._fps_window]
        if self._frame_times:
            self.fps = len(self._frame_times) / (now - self._frame_times[0]) if len(self._frame_times) > 1 else 0.0

    def add_frame(self, min_v=None, mean_v=None, max_v=None):
        """Record a new frame"""
        self._frame_times.append(time.time())
        self.frame_count += 1
        self.update_fps()

        # Track values for statistics
        if min_v is not None:
            self.min_val = min_v
        if mean_v is not None:
            self.mean_val = mean_v
        if max_v is not None:
            self.max_val = max_v

    def add_saved(self):
        """Record a saved frame"""
        self.saved_count += 1

    def add_error(self):
        """Record an error"""
        self.error_count += 1

    def update_bandwidth(self, bw):
        """Update bandwidth"""
        self.bandwidth = bw

    def reset(self):
        """Reset all statistics"""
        self.fps = 0.0
        self.frame_count = 0
        self.saved_count = 0
        self.error_count = 0
        self.bandwidth = 0.0
        self.min_val = 0.0
        self.mean_val = 0.0
        self.max_val = 0.0
        self.start_time = time.time()
        self._frame_times = []
        self._frame_values = []


class CaptureThread(QThread):
    """
    Thread for continuous image capture from camera stream.

    Signals:
        frame_acquired: (numpy array, min, mean, max, block_id)
        stats_updated: (fps, frame_count, saved_count, bandwidth)
        error_occurred: (error message string)
        saving_complete: (saved count)
        acquisition_complete: ()
    """

    # Signals for thread-safe communication
    frame_acquired = pyqtSignal(object, float, float, float, int)
    stats_updated = pyqtSignal(float, int, int, float, float, float, float)
    error_occurred = pyqtSignal(str)
    saving_complete = pyqtSignal(int)
    accumulation_complete = pyqtSignal(object)
    acquisition_complete = pyqtSignal()

    def __init__(self, stream: Stream, nodemap, config: CaptureConfig = None):
        """
        Initialize capture thread.

        Args:
            stream: Stream object from Camera.create_stream()
            nodemap: NodeMap for pixel format and parameter access
            config: Capture configuration
        """
        super().__init__()
        self._stream = stream
        self._nodemap = nodemap
        self._config = config or CaptureConfig()
        self._running = False
        self._paused = False
        self._stats = CaptureStats()
        self._save_queue = queue.Queue()
        self._save_thread = None
        self._min_interval = 0.0  # Minimum interval between frames (1/fps)
        self._last_stats_time = 0.0  # For stats throttling
        self._last_emit_time = 0.0

        # For N-frame capture
        self._capture_count = 0
        self._saving_active = False

        # For N-frame accumulation
        self._accumulation_buffer = None
        self._accumulation_count = 0

        # Image dimensions
        self._img_width = 0
        self._img_height = 0

        # Debug
        self._debug = True

    # ==================== Properties ====================

    @property
    def is_running(self) -> bool:
        return self._running

    @property
    def saved_count(self) -> int:
        return self._stats.saved_count

    @property
    def frame_count(self) -> int:
        return self._stats.frame_count

    # ==================== Configuration ====================

    def set_frame_rate_limit(self, fps: float):
        """Set frame rate limit (0 = no limit)"""
        self._min_interval = 1.0 / fps if fps > 0 else 0

    def set_pixel_format(self, fmt: str):
        """Set pixel format for image processing"""
        self._config.pixel_format = fmt

    # ==================== Save Control ====================

    def start_saving(self, save_dir: str, capture_count: int):
        """
        Start saving frames during realtime acquisition.

        Args:
            save_dir: Directory to save frames
            capture_count: Number of frames to save (0 = unlimited)
        """
        self._config.save_dir = save_dir
        self._config.capture_count = capture_count
        self._saving_active = True
        self._stats.saved_count = 0

        if self._debug:
            print(f"[CAPTURE] Start saving: {capture_count} frames to {save_dir}")
            print(f"[CAPTURE] _saving_active={self._saving_active}, save_dir={self._config.save_dir}")

        # Start save thread if not running
        if self._debug:
            print(f"[CAPTURE] start_saving: _save_thread={self._save_thread}, is_alive={self._save_thread.is_alive() if self._save_thread else 'N/A'}")
        if self._save_thread is None or not self._save_thread.is_alive():
            if self._debug:
                print(f"[CAPTURE] Starting save thread...")
            self._save_thread = threading.Thread(target=self._save_worker, daemon=True)
            self._save_thread.start()
            if self._debug:
                print(f"[CAPTURE] Save thread started, is_alive={self._save_thread.is_alive()}")
        else:
            if self._debug:
                print(f"[CAPTURE] Save thread already running")

    def stop_saving(self):
        """Stop saving frames"""
        self._saving_active = False
        if self._debug:
            print(f"[CAPTURE] Stop saving, saved {self._stats.saved_count} frames")

    # ==================== Thread Control ====================

    def run(self):
        """Main capture loop - runs in separate thread"""
        self._running = True
        self._stats.reset()
        self._last_emit_time = 0

        if self._debug:
            print(f"[CAPTURE] ====== CaptureThread started ======")
            print(f"[CAPTURE] Mode: {self._config.mode.value}")
            print(f"[CAPTURE] Save dir: {self._config.save_dir or 'None'}")
            print(f"[CAPTURE] Capture count: {self._config.capture_count}")
            print(f"[CAPTURE] Frame rate limit: {self._min_interval*1000:.2f} ms")
            print(f"[CAPTURE] Pixel format: {self._config.pixel_format}")

        # Get image dimensions
        if self._nodemap:
            try:
                self._img_width = self._nodemap.width or 0
                self._img_height = self._nodemap.height or 0
            except:
                pass

        if self._debug:
            print(f"[CAPTURE] Image size: {self._img_width} x {self._img_height}")

        while self._running:
            try:
                # Check if stream is open
                if not self._stream.is_open:
                    if self._debug:
                        print("[CAPTURE] Stream not open, waiting...")
                    time.sleep(0.1)
                    continue

                # Retrieve buffer
                buffer = self._stream.retrieve_buffer(timeout=500)
                if buffer is None:
                    continue

                # Process buffer
                try:
                    self._process_buffer(buffer)
                finally:
                    # Always return buffer to stream
                    self._stream.queue_buffer(buffer)

            except Exception as e:
                _logger.error(f"Capture loop error: {e}")
                if self._debug:
                    print(f"[CAPTURE] Error: {e}")
                self.error_occurred.emit(str(e))

        if self._debug:
            print(f"[CAPTURE] ====== CaptureThread finished ======")
            print(f"[CAPTURE] Total frames: {self._stats.frame_count}")
            print(f"[CAPTURE] Saved frames: {self._stats.saved_count}")

        self._running = False

    def _process_buffer(self, buffer):
        """Process a retrieved buffer"""
        current_time = time.time()

        # Get image dimensions
        width = buffer.width if buffer.width > 0 else self._img_width
        height = buffer.height if buffer.height > 0 else self._img_height

        if width <= 0 or height <= 0:
            if self._debug:
                print(f"[CAPTURE] Skipping invalid buffer: {width}x{height}")
            return

        # Throttle UI updates to max 10 fps to prevent UI overload and memory issues
        ui_interval = 0.1  # 100ms = 10 fps
        time_since_last_emit = current_time - self._last_emit_time
        emit_frame = time_since_last_emit >= ui_interval

        if self._debug and emit_frame:
            print(f"[CAPTURE] emit_frame=True, interval={time_since_last_emit*1000:.1f}ms")

        # Get image data
        try:
            img = buffer.get_numpy_array(width, height, self._config.pixel_format)
            if img is None:
                return
        except Exception as e:
            _logger.error(f"Failed to get numpy array: {e}")
            return

        # Calculate statistics (always, lightweight)
        try:
            min_val = float(np.min(img))
            mean_val = float(np.mean(img))
            max_val = float(np.max(img))
        except Exception as e:
            _logger.error(f"Failed to calculate stats: {e}")
            return

        # Record frame for stats
        self._stats.add_frame(min_val, mean_val, max_val)

        # Determine what we need to do with this frame
        need_display = emit_frame
        need_save = self._saving_active and self._config.save_dir and \
                    (self._config.capture_count == 0 or self._stats.saved_count < self._config.capture_count)

        # For ACCUMULATE_N mode, we always need to copy the image
        need_copy = need_display or need_save or (self._config.mode == AcquisitionMode.ACCUMULATE_N)

        if self._debug and self._saving_active:
            print(f"[CAPTURE] need_save={need_save}, saved={self._stats.saved_count}/{self._config.capture_count}")

        img_copy = None
        if need_copy:
            # Single copy serves all purposes
            try:
                img_copy = img.copy()
            except Exception as e:
                _logger.error(f"Failed to copy image: {e}")
                return

        # Handle N-frame accumulation (always do this when in accumulate mode)
        if self._config.mode == AcquisitionMode.ACCUMULATE_N and img_copy is not None:
            if self._accumulation_buffer is None:
                self._accumulation_buffer = img_copy.astype(np.float64)
                self._accumulation_count = 1
            else:
                self._accumulation_buffer += img_copy
                self._accumulation_count += 1

            # Emit stats to update progress bar
            self.stats_updated.emit(
                self._stats.fps,
                self._accumulation_count,
                self._accumulation_count,
                self._stats.bandwidth,
                min_val,
                mean_val,
                max_val
            )

            # Check if accumulation complete
            if self._accumulation_count >= self._config.capture_count > 0:
                self._running = False
                # Emit accumulated image
                self.accumulation_complete.emit(self._accumulation_buffer)
                self._accumulation_buffer = None
                self._accumulation_count = 0
                return  # Skip further processing

        if img_copy is not None:
            if need_display:
                self._last_emit_time = current_time
                try:
                    self.frame_acquired.emit(img_copy, min_val, mean_val, max_val, buffer.block_id)
                except Exception as e:
                    _logger.error(f"Failed to emit frame signal: {e}")
                    return

            if need_save:
                self._save_queue.put((img_copy, self._stats.saved_count))

        # Check if N-frame capture is complete
        if self._config.mode == AcquisitionMode.CAPTURE_N:
            if self._stats.frame_count >= self._config.capture_count > 0:
                self._running = False
                self.acquisition_complete.emit()

        # Check if saving is complete
        if self._saving_active and self._config.capture_count > 0 and \
           self._stats.saved_count >= self._config.capture_count:
            self._saving_active = False
            self.saving_complete.emit(self._stats.saved_count)

        # Emit stats periodically (throttled to 10 Hz)
        if current_time - self._last_stats_time > 0.1:  # 100ms = 10 Hz
            self._last_stats_time = current_time
            self._emit_stats()

    def _emit_stats(self):
        """Emit stats update"""
        try:
            fps, fcount, err, bw = self._stream.get_stats()
            self._stats.update_bandwidth(bw)
            if self._debug:
                print(f"[CAPTURE] _emit_stats: local_fps={self._stats.fps:.1f}, sdk_fps={fps:.1f}, frames={fcount}, bw={bw:.1f}")
            # Use our calculated fps, not SDK's (SDK often returns 0)
            self.stats_updated.emit(
                self._stats.fps,
                self._stats.frame_count,
                self._stats.saved_count,
                bw,
                self._stats.min_val,
                self._stats.mean_val,
                self._stats.max_val
            )
        except Exception as e:
            print(f"[CAPTURE] _emit_stats error: {e}")

    def _save_worker(self):
        """Background thread for saving images"""
        if self._debug:
            print(f"[CAPTURE] _save_worker started, HAS_TIFFFILE={HAS_TIFFFILE}")

        while self._running or not self._save_queue.empty():
            try:
                if self._debug:
                    print(f"[CAPTURE] _save_worker waiting for image, queue size={self._save_queue.qsize()}")
                img, index = self._save_queue.get(timeout=0.1)
                if self._debug:
                    print(f"[CAPTURE] _save_worker got image index={index}")
                # Try to save, only count if successful
                success = self._save_image(img, index, HAS_TIFFFILE)
                if success:
                    self._stats.add_saved()
                    if self._debug:
                        print(f"[CAPTURE] _save_worker saved image, total saved={self._stats.saved_count}")
                else:
                    if self._debug:
                        print(f"[CAPTURE] _save_worker failed to save image")
            except queue.Empty:
                continue
            except Exception as e:
                _logger.error(f"Save error: {e}")
                if self._debug:
                    print(f"[CAPTURE] Save error: {e}")

    def _save_image(self, img, index, has_tifffile):
        """Save a single image, returns True on success, False on failure"""
        try:
            # Create directory if needed
            if not os.path.exists(self._config.save_dir):
                os.makedirs(self._config.save_dir, exist_ok=True)

            # Generate filename
            from datetime import datetime
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
            filename = f"{timestamp}_{index:04d}.tiff"
            filepath = os.path.join(self._config.save_dir, filename)

            # Save
            if has_tifffile:
                import tifffile as tf
                tf.imwrite(filepath, img)
                if self._debug:
                    print(f"[CAPTURE] Saved with tifffile: {filepath}, size={img.shape}")
            else:
                import cv2
                cv2.imwrite(filepath, img)
                if self._debug:
                    print(f"[CAPTURE] Saved with cv2: {filepath}, size={img.shape}")

            return True

        except Exception as e:
            _logger.error(f"Failed to save image: {e}")
            if self._debug:
                print(f"[CAPTURE] Save FAILED: {e}")
            return False

        except Exception as e:
            _logger.error(f"Failed to save image: {e}")

    def stop(self):
        """Stop capture"""
        if self._debug:
            print(f"[CAPTURE] Stop requested")
        self._running = False
        self._saving_active = False


class AcquisitionTask:
    """
    High-level acquisition task manager.

    This class provides a simplified interface for common acquisition
    scenarios without requiring direct QThread management.
    """

    def __init__(self, camera, stream: Stream):
        """
        Initialize acquisition task.

        Args:
            camera: Camera object
            stream: Stream object from camera.create_stream()
        """
        self._camera = camera
        self._stream = stream
        self._nodemap = camera.nodemap
        self._capture_thread: Optional[CaptureThread] = None
        self._config = CaptureConfig()

    @property
    def is_running(self) -> bool:
        """Check if acquisition is running"""
        return self._capture_thread is not None and self._capture_thread.is_running

    def start_realtime(self, save_dir: str = None, capture_count: int = 0):
        """
        Start realtime acquisition.

        Args:
            save_dir: Optional directory to save frames
            capture_count: Number of frames to save (0 = unlimited)
        """
        if self.is_running:
            _logger.warning("Acquisition already running")
            return

        self._config.mode = AcquisitionMode.REALTIME
        self._config.save_dir = save_dir
        self._config.capture_count = capture_count

        self._capture_thread = CaptureThread(self._stream, self._nodemap, self._config)
        self._capture_thread.start()

    def start_capture_n(self, count: int, save_dir: str):
        """
        Start N-frame capture.

        Args:
            count: Number of frames to capture
            save_dir: Directory to save frames
        """
        if self.is_running:
            _logger.warning("Acquisition already running")
            return

        self._config.mode = AcquisitionMode.CAPTURE_N
        self._config.save_dir = save_dir
        self._config.capture_count = count

        self._capture_thread = CaptureThread(self._stream, self._nodemap, self._config)
        self._capture_thread.start()

    def start_saving(self, save_dir: str, count: int):
        """
        Start saving frames during realtime acquisition.

        Args:
            save_dir: Directory to save frames
            count: Number of frames to save
        """
        if not self.is_running:
            _logger.warning("Acquisition not running")
            return

        self._capture_thread.start_saving(save_dir, count)

    def stop(self):
        """Stop acquisition"""
        if self._capture_thread:
            self._capture_thread.stop()
            self._capture_thread = None

    def connect_frame_callback(self, callback: Callable):
        """Connect a callback for frame acquisition"""
        if self._capture_thread:
            self._capture_thread.frame_acquired.connect(callback)

    def connect_stats_callback(self, callback: Callable):
        """Connect a callback for stats updates"""
        if self._capture_thread:
            self._capture_thread.stats_updated.connect(callback)

    def connect_error_callback(self, callback: Callable):
        """Connect a callback for errors"""
        if self._capture_thread:
            self._capture_thread.error_occurred.connect(callback)
