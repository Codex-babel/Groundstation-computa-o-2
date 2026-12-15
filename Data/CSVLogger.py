import csv
import datetime

class CSVLogger:
    def __init__(self, filename="telemetria.csv", buffer_size=50):
        self.filename = filename
        self.buffer_size = buffer_size
        self.buffer = []

    def add_data(self, sensor_name, value):
        timestamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]
        self.buffer.append([timestamp, sensor_name, value])
        
        if len(self.buffer) >= self.buffer_size:
            self.flush()

    def flush(self):
        if not self.buffer: return
        with open(self.filename, mode='a', newline='') as f:
            writer = csv.writer(f)
            writer.writerows(self.buffer)
        self.buffer = []