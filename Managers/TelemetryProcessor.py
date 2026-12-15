class TelemetryProcessor:
    def __init__(self, parser, logger, dash_manager):
        self.parser = parser
        self.logger = logger
        self.dash_manager = dash_manager
        self.serial_buffer = bytearray()
        self.latest_sensor_values = {}
        
        # Callbacks para avisar a MainWindow quando eventos importantes acontecerem
        self.on_roger_received = None  # callback()
        self.on_error_received = None  # callback()
        self.on_gyro_updated = None    # callback(roll, pitch, yaw)

    def process_incoming(self, raw_bytes):
        if not raw_bytes:
            return
            
        self.serial_buffer.extend(raw_bytes)
        
        while len(self.serial_buffer) > 0:
            first = self.serial_buffer[0]

            if first == 0xBB:
                # Confirmação bem-sucedida (ROGER, ROGER)
                if self.on_roger_received:
                    self.on_roger_received()
                del self.serial_buffer[0:1]

            elif first == 0xEE:
                # Erro no enlace (NO RESPONSE)
                if self.on_error_received:
                    self.on_error_received()
                del self.serial_buffer[0:1]

            elif first == 0xFF:
                if len(self.serial_buffer) < 2:
                    break
                sensor_id = self.serial_buffer[1]
                expected_size = 15 if sensor_id == 0x06 else 7

                if len(self.serial_buffer) < expected_size:
                    break  # pacote incompleto: espera o resto chegar

                packet_bytes = bytes(self.serial_buffer[:expected_size])
                del self.serial_buffer[:expected_size]

                packet = self.parser.parse(packet_bytes)
                if packet:
                    sensor_name = packet['id']
                    val = packet['value']

                    if sensor_name == "Giroscopio":
                        roll, pitch, yaw = val
                        if self.on_gyro_updated:
                            self.on_gyro_updated(roll, pitch, yaw)
                    else:
                        self.dash_manager.buffer_data(sensor_name, val)
                        self.logger.add_data(sensor_name, val)
                        self.latest_sensor_values[sensor_name] = val
            else:
                del self.serial_buffer[0:1]  # byte solto: descarta e ressincroniza
