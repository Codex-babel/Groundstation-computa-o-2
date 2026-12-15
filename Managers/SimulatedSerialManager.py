import json
import math
import random
import struct
import time

from PyQt5.QtCore import QObject, QTimer, pyqtSignal


def build_sensor_packet(sensor_id, value):
    """Pacote de 1 valor: 0xFF | ID | LEN(4) | float  (7 bytes)."""
    return struct.pack("<BBBf", 0xFF, sensor_id, 4, float(value))


def build_gyro_packet(roll, pitch, yaw):
    """Pacote do giroscópio: 0xFF | 0x06 | LEN(12) | 3 floats  (15 bytes)."""
    return struct.pack("<BBBfff", 0xFF, 0x06, 12, roll, pitch, yaw)


def generate_telemetry(t):
    """Gera um 'voo' fictício no instante t (segundos). Retorna bytes prontos."""
    altitude = (math.sin(t / 3.0) + 1.0) * 500.0           # 0 a 1000 m
    rssi = -70.0 + random.uniform(-15, 15)                 # dBm
    snr = 11.5 + random.uniform(-3.5, 3.5)                 # dB
    tx_rate = 100.0
    roll = 35.0 * math.sin(t * 1.1)
    pitch = 25.0 * math.sin(t * 0.7)
    yaw = 40.0 * math.sin(t * 0.4)

    return (
        build_sensor_packet(0x01, altitude)
        + build_sensor_packet(0x03, rssi)
        + build_sensor_packet(0x04, snr)
        + build_sensor_packet(0x05, tx_rate)
        + build_gyro_packet(roll, pitch, yaw)
    )


class SimulatedSerialManager(QObject):
    """Substitui o SerialManager quando não há Arduino/rádio.

    Tem a mesma interface (data_received, connected, send), então o resto do
    programa não percebe a diferença. Gera telemetria fictícia no mesmo
    protocolo binário e responde aos comandos com ROGER (0xBB).
    """

    data_received = pyqtSignal(bytes)

    def __init__(self, config_path="config.json", interval_ms=50):
        super().__init__()
        self.is_simulated = True
        self.connected = True
        self.streaming = True
        self._t0 = time.time()

        with open(config_path, "r", encoding="utf-8") as f:
            cmds = json.load(f)["COMMANDS"]
        self.cmd_start = int(cmds["START"], 16)
        self.cmd_stop = int(cmds["STOP"], 16)
        self.cmd_freq = int(cmds["CHANGE_FREQ"], 16)
        self.cmd_state = int(cmds["CHANGE_STATE"], 16)

        self.timer = QTimer(self)
        self.timer.timeout.connect(self._tick)
        self.timer.start(interval_ms)

    def _tick(self):
        if self.streaming:
            self.data_received.emit(generate_telemetry(time.time() - self._t0))

    def send(self, data):
        if not data:
            return
        cmd = data[0]
        if cmd == self.cmd_start:
            self.streaming = True
        elif cmd == self.cmd_stop:
            self.streaming = False
        elif cmd not in (self.cmd_freq, self.cmd_state):
            return  # comando desconhecido: o foguete simulado não responde
        # Responde ROGER depois de um instante, como o rádio faria
        QTimer.singleShot(300, lambda: self.data_received.emit(bytes([0xBB])))

    def send_data(self, data):
        self.send(data)
