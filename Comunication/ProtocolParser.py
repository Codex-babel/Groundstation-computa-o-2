import struct
import json
import os


class ProtocolParser:

    def __init__(self, config_file="config.json"):
        self.config_file = config_file
        self.config = {}
        self.protocol = {}
        self.sensors = {}
        self._last_mtime = 0
        self.load_config()

    def load_config(self):
        try:
            if not os.path.exists(self.config_file):
                return
            
            current_mtime = os.path.getmtime(self.config_file)
            if current_mtime <= self._last_mtime:
                return

            with open(self.config_file, "r", encoding="utf-8") as file:
                self.config = json.load(file)

            self.protocol = self.config.get("protocol", {})
            
            # Mapeia IDs hexadecimais para inteiros e nomes
            self.sensors = {
                int(sensor_id, 16): name
                for sensor_id, name in self.config.get("sensors", {}).items()
            }

            self._last_mtime = current_mtime

        except Exception as error:
            print("Erro carregando config:", error)

    def get_available_sensors(self):
        # Apenas lê o cache em memória se já foi carregado, evitando I/O excessivo
        if not self.sensors:
            self.load_config()
        return list(self.sensors.values())

    def parse(self, raw_bytes):
        # Verifica atualizações do config de forma segura
        self.load_config()
        
        try:
            if len(raw_bytes) < 3:
                return None

            header = raw_bytes[0]
            sensor_id = raw_bytes[1]
            length = raw_bytes[2]

            config_header = self.protocol.get("header", "0xFF")
            if isinstance(config_header, str):
                config_header = int(config_header, 16)

            if header != config_header:
                return None

            if sensor_id not in self.sensors:
                return None

            sensor_name = self.sensors[sensor_id]
            endian = self.protocol.get("endianness", "<")

            # Tratamento dinâmico baseado no tamanho do payload ou ID do sensor
            if sensor_name == "Giroscopio" or length == 12:
                expected_size = 15
                packet_format = endian + "BBBfff"
            else:
                expected_size = 7
                packet_format = endian + "BBBf"

            if len(raw_bytes) < expected_size:
                return None

            # Desempacota apenas os bytes necessários do pacote atual
            packet_bytes = raw_bytes[:expected_size]
            unpacked = struct.unpack(packet_format, packet_bytes)

            if sensor_name == "Giroscopio":
                value = (unpacked[3], unpacked[4], unpacked[5])
            else:
                value = unpacked[3]

            return {
                "type": "SENSOR",
                "id": sensor_name,
                "sensor_id": sensor_id,
                "value": value
            }

        except struct.error as error:
            print("Erro struct unpacking:", error)
            return None

        except Exception as error:
            print("Erro parser:", error)
            return None