#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

// Heltec WiFi LoRa 32 V3
// SX1262
SX1262 radio = new Module(8, 14, 12, 13);

void setup() {

    Serial.begin(115200);

    delay(2000);

    Serial.println();
    Serial.println("==============================");
    Serial.println(" MINERVA ROCKETS");
    Serial.println(" ESP32 FOGUETE");
    Serial.println(" SX1262 RECEIVER");
    Serial.println("==============================");

    SPI.begin(
        9,   // SCK
        11,  // MISO
        10,  // MOSI
        8    // SS
    );

    Serial.println("Inicializando SX1262...");

    int state = radio.begin(915.0);

    if (state == RADIOLIB_ERR_NONE) {

        Serial.println("SX1262 inicializado!");
        Serial.println("Aguardando PING...");

    } else {

        Serial.print("Falha ao inicializar SX1262. Codigo: ");
        Serial.println(state);

        while (true) {
            delay(1000);
        }
    }
}

void loop() {

    String received;

    int state = radio.receive(received);

    if (state == RADIOLIB_ERR_NONE) {

        Serial.print("Recebido: ");
        Serial.println(received);

        if (received == "PING") {

            Serial.println("PING recebido!");

            int txState = radio.transmit("PONG");

            if (txState == RADIOLIB_ERR_NONE) {

                Serial.println("PONG enviado!");

            } else {

                Serial.print("Erro enviando PONG: ");
                Serial.println(txState);
            }
        }

    } else if (state != RADIOLIB_ERR_RX_TIMEOUT) {

        Serial.print("Erro recebendo: ");
        Serial.println(state);
    }
}