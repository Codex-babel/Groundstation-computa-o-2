from collections import deque
import numpy as np
import pyqtgraph as pg
from PyQt5.QtWidgets import QGridLayout


class DashboardManager:

    def __init__(self, container_layout, available_sensors, max_history=150):
        self.layout = container_layout
        self.available_sensors = available_sensors
        self.max_history = max_history

        # Dicionários de estado
        self.config = {}
        self.active_plots = {}
        self.curves = {}
        self.data_buffers = {}
        self.layout_container = None

        self.has_new_data = False

        for sensor in available_sensors:
            self.data_buffers[sensor] = {
                "x": deque(maxlen=max_history),
                "y": deque(maxlen=max_history),
                "counter": 0,
            }

        self.init_default_grid()

    def init_default_grid(self):
        if hasattr(self.layout, "layout") and callable(self.layout.layout):
            grid_layout = self.layout.layout()
            if grid_layout is None:
                grid_layout = QGridLayout(self.layout)
                self.layout.setLayout(grid_layout)
            self.layout_container = grid_layout
        else:
            self.layout_container = self.layout

        while self.layout_container.count():
            item = self.layout_container.takeAt(0)
            widget = item.widget()
            if widget:
                widget.deleteLater()

        positions = [(0, 0), (0, 1), (1, 0), (1, 1)]
        default_sensors = self.available_sensors[:4]

        for i, pos in enumerate(positions):
            row, col = pos
            if i < len(default_sensors):
                sensor_name = default_sensors[i]
            else:
                sensor_name = (
                    self.available_sensors[0] if self.available_sensors else ""
                )

            self.config[pos] = sensor_name

            plot_widget = pg.PlotWidget()
            plot_widget.setBackground("#000000")
            plot_widget.showGrid(x=True, y=True, alpha=0.3)
            plot_widget.setTitle(sensor_name, color="#FFFFFF", size="10pt")
            plot_widget.setMouseEnabled(x=True, y=True)

            # Otimizações de desempenho para eliminar o engasgo nos 4 gráficos simultâneos
            plot_widget.setAntialiasing(False)
            plot_widget.getViewBox().setAutoVisible(y=True)

            pen = pg.mkPen(color=(255, 255, 0), width=2)
            curve = plot_widget.plot(pen=pen)

            self.active_plots[pos] = plot_widget
            self.curves[pos] = curve

            self.layout_container.addWidget(plot_widget, row, col)

    def apply_configuration(self, new_config):
        self.config = new_config
        for pos, sensor_name in new_config.items():
            if pos in self.active_plots:
                plot_widget = self.active_plots[pos]
                plot_widget.setTitle(sensor_name, color="#FFFFFF", size="10pt")
                self.curves[pos].setData([], [])
        self.has_new_data = True

    def buffer_data(self, sensor_name, value):
        if sensor_name in self.data_buffers:
            buf = self.data_buffers[sensor_name]
            buf["counter"] += 1
            buf["x"].append(buf["counter"])
            buf["y"].append(float(value))
            self.has_new_data = True

    def flush(self):
        if not self.has_new_data:
            return

        for pos, plot_widget in self.active_plots.items():
            sensor_name = self.config.get(pos)
            if sensor_name and sensor_name in self.data_buffers:
                buf = self.data_buffers[sensor_name]
                if buf["x"] and buf["y"]:
                    x_arr = np.array(buf["x"], dtype=float)
                    y_arr = np.array(buf["y"], dtype=float)
                    self.curves[pos].setData(x_arr, y_arr)

        self.has_new_data = False