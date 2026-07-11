# param_group.py - Collapsible parameter group box
from PyQt5.QtWidgets import QGroupBox, QWidget, QVBoxLayout, QLabel
from PyQt5.QtCore import pyqtSignal, Qt


class CollapsibleGroupBox(QGroupBox):
    """
    A collapsible group box for organizing parameters.

    Usage:
        group = CollapsibleGroupBox("Image Format")
        layout = QFormLayout()
        layout.addRow("Width:", width_spin)
        layout.addRow("Height:", height_spin)
        group.setLayout(layout)
    """

    collapsed_changed = pyqtSignal(bool)

    def __init__(self, title: str, parent=None):
        super().__init__(title, parent)
        self._collapsed = False
        self._content_widget = None
        self._main_layout = QVBoxLayout(self)
        self._main_layout.setContentsMargins(4, 4, 4, 4)

        # Set checkbox-like behavior
        self.setCheckable(True)
        self.setChecked(True)
        self.toggled.connect(self._on_checked_changed)

    def setContentWidget(self, widget: QWidget):
        """Set the content widget that will be shown/hidden"""
        if self._content_widget:
            self._main_layout.removeWidget(self._content_widget)
        self._content_widget = widget
        self._main_layout.addWidget(widget)

    def _on_checked_changed(self, checked: bool):
        """Handle checkbox state change"""
        self._collapsed = not checked
        if self._content_widget:
            self._content_widget.setVisible(checked)
        self.collapsed_changed.emit(self._collapsed)

    def is_collapsed(self) -> bool:
        """Check if the group is collapsed"""
        return self._collapsed

    def set_collapsed(self, collapsed: bool):
        """Set collapsed state"""
        self.setChecked(not collapsed)
        if self._content_widget:
            self._content_widget.setVisible(not collapsed)


class ParameterGroupWidget(QWidget):
    """
    Base class for parameter group widgets.

    Provides a standard layout for organizing related parameters.
    """

    def __init__(self, title: str, parent=None):
        super().__init__(parent)
        self._title = title
        self._layout = QVBoxLayout(self)
        self._layout.setContentsMargins(0, 0, 0, 0)

    @property
    def title(self) -> str:
        return self._title

    def add_widget(self, widget: QWidget):
        """Add a widget to the group"""
        self._layout.addWidget(widget)

    def add_layout(self, layout):
        """Add a layout to the group"""
        self._layout.addLayout(layout)
