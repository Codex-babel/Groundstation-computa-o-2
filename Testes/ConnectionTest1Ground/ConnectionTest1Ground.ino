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
    Serial.println(" ESP32 GROUND");
    Serial.println(" SX1262 TRANSMITTER");
    Serial.println("==============================");

    SPI.begin(
        9,
        11,
        10,
        8
    );

    Serial.println("Inicializando SX1262...");

    int state = radio.begin(915.0);

    if (state == RADIOLIB_ERR_NONE) {

        Serial.println("SX1262 inicializado!");

    } else {

        Serial.print("Falha ao inicializar SX1262. Codigo: ");
        Serial.println(state);

        while (true) {
            delay(1000);
        }
    }
}

void loop() {

    Serial.println();
    Serial.println("Enviando PING...");

    int txState = radio.transmit("PING");

    if (txState == RADIOLIB_ERR_NONE) {

        Serial.println("PING enviado!");

        String response;

        int rxState = radio.receive(response);

        if (rxState == RADIOLIB_ERR_NONE) {

            Serial.print("Resposta: ");
            Serial.println(response);

            if (response == "PONG") {

                Serial.println(">>> COMUNICACAO OK! <<<");

            }

        } else {

            Serial.print("Nenhuma resposta. Codigo: ");
            Serial.println(rxState);
        }

    } else {

        Serial.print("Erro enviando PING: ");
        Serial.println(txState);
    }

    delay(2000);
}