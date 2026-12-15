import struct
import json

class CommandManager:
    def __init__(self, serial_manager, config_path='config.json'):
        self.serial_manager = serial_manager  
        with open(config_path, 'r') as f:
            data = json.load(f)
            self.cmds = data["COMMANDS"]

    def execute_start(self):
        cmd = struct.pack('<B', int(self.cmds["START"], 16))
        self.serial_manager.send(cmd)

    def execute_stop(self):
        cmd = struct.pack('<B', int(self.cmds["STOP"], 16))
        self.serial_manager.send(cmd)

    def execute_freq(self, frequency_hz):
        cmd = struct.pack('<Bf', int(self.cmds["CHANGE_FREQ"], 16), float(frequency_hz))
        self.serial_manager.send(cmd)

    def execute_change_state(self):
        # Lê o valor "0x07" diretamente do config.json de forma dinâmica
        cmd = struct.pack('<B', int(self.cmds["CHANGE_STATE"], 16))
        self.serial_manager.send(cmd)