import sys
import struct
import time
import os
import json
from PyQt5.QtWidgets import QMainWindow, QApplication, QVBoxLayout
from PyQt5.QtCore import QTimer
from ui_mainwindow import Ui_MainWindow
from Managers.SerialManager import SerialManager
from Managers.SimulatedSerialManager import SimulatedSerialManager
from Managers.DashboardManager import DashboardManager
from Managers.CommandManager import CommandManager
from Comunication.ProtocolParser import ProtocolParser
from Managers.TelemetryProcessor import TelemetryProcessor
from Data.CSVLogger import CSVLogger
from WindowsTree.RocketViewer3D import RocketViewer3D

class MainWindow(QMainWindow, Ui_MainWindow):
    def __init__(self):
        super().__init__()
        self.setupUi(self)
        self.setStyleSheet("background-color: rgb(0, 0, 0); color: rgb(255, 255, 255);")
        
        self.bytes_received = 0
        self.last_bps_time = time.time()
        
        # Estado inicial da missão conforme STAGES: Começa obrigatoriamente em 0
        self.current_stage = 0
        self.last_sent_command = None
        
        # Atualiza a label_20 com o estado inicial logo na abertura
        self.update_state_ui()
        
        # Modo simulador: gera telemetria fictícia, sem Arduino/rádio.
        # Ligue em config.json ("SIMULATION_MODE": true) ou rodando: python main.py --sim
        if self._simulation_enabled():
            self.serial_manager = SimulatedSerialManager()
        else:
            self.serial_manager = SerialManager("COM4")
        self.cmd_manager = CommandManager(self.serial_manager)
        self.parser = ProtocolParser()
        self.logger = CSVLogger(buffer_size=50)
        
        # Armazenamento isolado para o último estado do giroscópio (evita gargalo no 3D)
        self.latest_gyro = (0.0, 0.0, 0.0)
        
        # Variáveis diretas de sensores para atualização rápida da UI sem loops
        self.current_altitude = 0.0
        self.current_rssi = 0.0
        self.current_snr = 0.0
        
        # Timer para controlar o timeout de 20s dos comandos enviados (Half-Duplex Watchdog)
        self.command_timeout_timer = QTimer()
        self.command_timeout_timer.setSingleShot(True)
        self.command_timeout_timer.timeout.connect(self.on_command_timeout)
        
        lista_sensores = self.parser.get_available_sensors()
        self.dash_manager = DashboardManager(self.Graficos, lista_sensores)
        
        # Inicializa o processador de telemetria isolado
        self.telemetry_processor = TelemetryProcessor(self.parser, self.logger, self.dash_manager)
        self.telemetry_processor.on_roger_received = self._handle_roger
        self.telemetry_processor.on_error_received = self._handle_error
        
        # Atualiza apenas a variável de estado, desacoplando o callback direto da renderização pesada
        self.telemetry_processor.on_gyro_updated = lambda r, p, y: setattr(self, 'latest_gyro', (r, p, y))
        
        self.latest_sensor_values = self.telemetry_processor.latest_sensor_values
        
        # Timer de atualização dos gráficos otimizado para 50ms (~20 FPS)
        self.plot_timer = QTimer()
        self.plot_timer.timeout.connect(self.dash_manager.flush)
        self.plot_timer.start(50)

        self.setup_3d_viewer()

        # Timer dedicado e constante para atualizar o 3D suavemente a ~30 FPS
        self.gyro_timer = QTimer()
        self.gyro_timer.timeout.connect(lambda: self.rocket_viewer.update_orientation(*self.latest_gyro))
        self.gyro_timer.start(33)

        self.popular_comboboxes(lista_sensores)
        self.pushButton_3.clicked.connect(self.setup_dashboard)
        self.sendbutton.clicked.connect(self.send_frequency_command)
        self.pushButton.clicked.connect(self.start_telemetry)
        self.pushButton_2.clicked.connect(self.stop_telemetry)
        self.pushButton_4.clicked.connect(self.change_state_command) # Botão CHANGE (mudar state)

        self.serial_manager.data_received.connect(self.receive_data)

        # UI Timer levemente suavizado para 200ms para aliviar a main thread
        self.ui_timer = QTimer()
        self.ui_timer.timeout.connect(self.update_ui_elements)
        self.ui_timer.start(200)

    @staticmethod
    def _simulation_enabled():
        if "--sim" in sys.argv:
            return True
        if "--real" in sys.argv:
            return False
        try:
            with open("config.json", "r", encoding="utf-8") as f:
                return bool(json.load(f).get("SIMULATION_MODE", False))
        except Exception:
            return False

    def setup_3d_viewer(self):
        if hasattr(self, 'DigitalShadow') and self.DigitalShadow is not None:
            self.DigitalShadow.setStyleSheet("background-color: rgb(111, 111, 111);")
            
            layout = self.DigitalShadow.layout()
            if layout is None:
                layout = QVBoxLayout(self.DigitalShadow)
                self.DigitalShadow.setLayout(layout)
            
            layout.setContentsMargins(0, 0, 0, 0)
            layout.setSpacing(0)
            
            base_dir = os.getcwd()
            obj_path = os.path.join(base_dir, "foguete.obj")
            
            if not os.path.exists(obj_path):
                for file in os.listdir(base_dir):
                    if file.lower().replace(" ", "").startswith("foguete") and file.lower().endswith(".obj"):
                        obj_path = os.path.join(base_dir, file)
                        break

            self.rocket_viewer = RocketViewer3D(self.DigitalShadow, obj_path)
            self.rocket_viewer.setMinimumSize(100, 100)
            layout.addWidget(self.rocket_viewer)

    def popular_comboboxes(self, lista):
        for combo in [self.Q1, self.Q2, self.Q3, self.Q4]:
            combo.clear()
            combo.addItems(lista)

    def setup_dashboard(self):
        config = {
            (0, 0): self.Q1.currentText(), (0, 1): self.Q2.currentText(),
            (1, 0): self.Q3.currentText(), (1, 1): self.Q4.currentText()
        }
        self.dash_manager.apply_configuration(config)

    def update_state_ui(self):
        """Atualiza a label_20 (STATE:) e gerencia o bloqueio de botões a partir do STATE 1"""
        self.label_20.setText(f"STATE: {self.current_stage}")
        
        # A partir do STATE 1, bloqueia permanentemente o envio de novos comandos
        if self.current_stage >= 1:
            self.pushButton.setEnabled(False)   # Start
            self.pushButton_2.setEnabled(False) # Stop
            self.pushButton_4.setEnabled(False) # Change
            self.sendbutton.setEnabled(False)   # Send Frequency
            self.spinBox.setEnabled(False)
            self.label_12.setText("Last_comand_result: LOCKED (STATE >= 1)")
            self.label_12.setStyleSheet("color: orange;")
        else:
            self.pushButton.setEnabled(True)
            self.pushButton_2.setEnabled(True)
            self.pushButton_4.setEnabled(True)
            self.sendbutton.setEnabled(True)
            self.spinBox.setEnabled(True)

    def receive_data(self, raw_bytes):
        if not raw_bytes: 
            return
        self.bytes_received += len(raw_bytes)
        self.telemetry_processor.process_incoming(raw_bytes)
        
        # Sincroniza as variáveis diretas dos valores de sensores para evitar loops na UI
        if "Altitude" in self.latest_sensor_values:
            self.current_altitude = self.latest_sensor_values["Altitude"]
        if "RSSI" in self.latest_sensor_values:
            self.current_rssi = self.latest_sensor_values["RSSI"]
        if "SNR" in self.latest_sensor_values:
            self.current_snr = self.latest_sensor_values["SNR"]

    def _handle_roger(self):
        self.command_timeout_timer.stop()
        self.label_12.setText("Last_comand_result: ROGER, ROGER")
        self.label_12.setStyleSheet("color: green;")
        
        # Identifica se o comando respondido foi o CHANGE_STATE (0x07)
        change_state_val = int(self.cmd_manager.cmds["CHANGE_STATE"], 16)
        if self.last_sent_command == change_state_val:
            self.current_stage = 1
            self.update_state_ui()

    def _handle_error(self):
        self.command_timeout_timer.stop()
        self.label_12.setText("Last_comand_result: NO RESPONSE")
        self.label_12.setStyleSheet("color: red;")

    def send_frequency_command(self):
        if self.current_stage >= 1:
            return
        try:
            freq = float(self.spinBox.value())
            self.cmd_manager.execute_freq(freq)
            
            self.last_sent_command = int(self.cmd_manager.cmds["CHANGE_FREQ"], 16)
            self.label_12.setText("Last_comand_result: waiting...")
            self.label_12.setStyleSheet("color: yellow;")
            self.command_timeout_timer.start(20000)
            
            novo_intervalo = int(800 - ((freq - 415) / 500) * 600)
            self.ui_timer.setInterval(novo_intervalo)
        except Exception as e:
            print(f"Erro ao enviar frequência: {e}")

    def start_telemetry(self):
        if self.current_stage >= 1:
            return
        self.last_sent_command = int(self.cmd_manager.cmds["START"], 16)
        self.cmd_manager.execute_start()
        self.label_12.setText("Last_comand_result: waiting...")
        self.label_12.setStyleSheet("color: yellow;")
        self.command_timeout_timer.start(20000)

    def stop_telemetry(self):
        if self.current_stage >= 1:
            return
        self.last_sent_command = int(self.cmd_manager.cmds["STOP"], 16)
        self.cmd_manager.execute_stop()
        self.label_12.setText("Last_comand_result: waiting...")
        self.label_12.setStyleSheet("color: yellow;")
        self.command_timeout_timer.start(20000)

    def change_state_command(self):
        if self.current_stage >= 1:
            return
        self.last_sent_command = int(self.cmd_manager.cmds["CHANGE_STATE"], 16)
        self.cmd_manager.execute_change_state() # Usando o CommandManager integrado com o config.json
        self.label_12.setText("Last_comand_result: waiting...")
        self.label_12.setStyleSheet("color: yellow;")
        self.command_timeout_timer.start(20000)

    def on_command_timeout(self):
        self.label_12.setText("Last_comand_result: NO RESPONSE")
        self.label_12.setStyleSheet("color: red;")

    def update_ui_elements(self):
        self.label_11.setText(f"Time: {time.strftime('%H:%M:%S')}")
        connected = getattr(self.serial_manager, 'connected', False)
        if getattr(self.serial_manager, 'is_simulated', False):
            self.Serial_connection.setText("SERIAL: SIMULATOR")
        else:
            self.Serial_connection.setText(f"SERIAL: {'ONLINE' if connected else 'OFFLINE'}")
        self.Serial_connection.setStyleSheet(f"color: {'green' if connected else 'red'};")
        
        # Atualização direta de labels sem loops em dicionários
        self.label_9.setText(f"Alt: {self.current_altitude:.2f}")
        self.label_7.setText(f"RSSI: {self.current_rssi:.1f} dBm")
        self.label_10.setText(f"SNR: {self.current_snr:.1f}")
        
        if time.time() - self.last_bps_time >= 1.0:
            self.label_13.setText(f"Rate: {self.bytes_received} bytes/s")
            self.bytes_received = 0
            self.last_bps_time = time.time()

if __name__ == "__main__":
    app = QApplication(sys.argv)
    window = MainWindow()
    window.show()
    sys.exit(app.exec_())