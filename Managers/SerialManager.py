import serial
import threading
import time
import json

from PyQt5.QtCore import QObject, pyqtSignal


class SerialManager(QObject):

    data_received = pyqtSignal(bytes)


    def __init__(self, port, config_path="config.json"):

        super().__init__()

        self.port = port
        self.config_path = config_path

        self.serial = None
        self.connected = False
        self.buffer = bytearray()

        self.packet_size = self.load_packet_size()
        self.baudrate = self.load_baudrate()

        self.thread = threading.Thread(target=self.connection_loop, daemon=True)
        self.thread.start()



    def load_config(self):

        try:

            with open(self.config_path, "r", encoding="utf-8") as file:
                return json.load(file)

        except Exception as error:

            print("Erro lendo config:", error)
            return {}



    def load_baudrate(self):

        config = self.load_config()

        return int(
            config.get(
                "BAUD_RATE",
                config.get("BOUD_RATE", 115200)
            )
        )



    def load_packet_size(self):

        config = self.load_config()

        return int(
            config.get("protocol", {}).get("packet_size", 7)
        )



    def connection_loop(self):

        while True:

            if not self.connected:
                self.try_connect()
            else:
                self.read_serial()

            time.sleep(0.005)



    def try_connect(self):

        try:

            self.serial = serial.Serial(
                self.port,
                self.baudrate,
                timeout=0.1
            )

            self.connected = True

            print(f"Conectado {self.port} @ {self.baudrate}")


        except Exception as error:

            print("Erro conexão:", error)
            time.sleep(1)



    def read_serial(self):

        try:

            if self.serial.in_waiting:

                data = self.serial.read(
                    self.serial.in_waiting
                )

                self.buffer.extend(data)



            while len(self.buffer) >= self.packet_size:

                packet = bytes(
                    self.buffer[:self.packet_size]
                )

                del self.buffer[:self.packet_size]

                self.data_received.emit(packet)



        except Exception as error:

            print("Erro leitura:", error)

            self.connected = False

            if self.serial:
                self.serial.close()

            self.serial = None



    def send(self, data):

        if self.connected:

            self.serial.write(data)
            self.serial.flush()



    def send_data(self, data):

        self.send(data)