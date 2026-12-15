#include <Arduino.h>

#define HEADER_BYTE 0xFF
#define ID_ALTITUDE 0x01
#define ID_RSSI     0x03
#define ID_SNR      0x04
#define ID_RATE     0x05

struct __attribute__((packed)) TelemetryPacket {
    uint8_t header;
    uint8_t id;
    uint8_t length;
    float value;
};

void setup() {
    Serial.begin(500000);
    delay(100);
}

void loop() {
    float altitude = (sin(millis() / 1000.0) + 1.0) * 500.0; 
    float rssi = -70.0 + random(-150, 150) / 10.0; 
    float snr = 11.5 + random(-35, 35) / 10.0; 
    float tx_rate = 100.0;

    TelemetryPacket packets[4] = {
        {HEADER_BYTE, ID_ALTITUDE, 4, altitude},
        {HEADER_BYTE, ID_RSSI,     4, rssi},
        {HEADER_BYTE, ID_SNR,      4, snr},
        {HEADER_BYTE, ID_RATE,     4, tx_rate}
    };

    Serial.write((uint8_t*)packets, sizeof(packets));
    delay(20); 
}
