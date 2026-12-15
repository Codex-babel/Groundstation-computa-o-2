class OperationStatus:
    def __init__(self):
        # Conexões e Diagnóstico
        self.network_connection = False
        self.serial_connection = False
        self.rssi = 0
        self.snr = 0.0
        self.packets_received = 0
        self.last_time = "00:00:00"
        self.last_command_result = "N/A"
        self.transmitting_rate = 0.0

    def update_diagnostic(self, key, value):
        """Atualiza campos específicos de status"""
        if key == "NETWORK": self.network_connection = value
        elif key == "SERIAL": self.serial_connection = value
        elif key == "RSSI": self.rssi = value
        elif key == "SNR": self.snr = value
        elif key == "PACKETS": self.packets_received += 1 # Incrementa contador
        elif key == "TIME": self.last_time = value
        elif key == "CMD_RESULT": self.last_command_result = value
        elif key == "TX_RATE": self.transmitting_rate = value

    def to_dict(self):
        """Retorna o estado atual para ser usado pela GUI"""
        return self.__dict__