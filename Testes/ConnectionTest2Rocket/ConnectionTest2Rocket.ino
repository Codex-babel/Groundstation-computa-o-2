#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

#include "Protocol.h"


// ============================================================
// SX1262 - HELTEC WIFI LORA 32 V3
// ============================================================

SX1262 radio = new Module(
    8,   // NSS
    14,  // DIO1
    12,  // RESET
    13   // BUSY
);


// ============================================================
// CONFIGURAÇÃO
// ============================================================

constexpr float RADIO_FREQUENCY = 915.0;

uint8_t sequence = 0;


// ============================================================
// ENVIA PACOTE
// ============================================================

bool sendPacket(const Protocol::Packet& packet) {

    uint8_t buffer[64];

    size_t size =
        Protocol::encode(
            packet,
            buffer,
            sizeof(buffer)
        );

    if (size == 0) {

        Serial.println("Erro ao codificar pacote");

        return false;
    }

    int state =
        radio.transmit(buffer, size);

    if (state != RADIOLIB_ERR_NONE) {

        Serial.print("Erro transmitindo: ");
        Serial.println(state);

        return false;
    }

    return true;
}


// ============================================================
// PONG
// ============================================================

void sendPong(uint8_t receivedSequence) {

    Protocol::Packet packet{};

    packet.type = Protocol::PONG;

    packet.sequence = receivedSequence;

    packet.length = 0;

    sendPacket(packet);
}


// ============================================================
// SETUP
// ============================================================

void setup() {

    Serial.begin(115200);

    delay(2000);

    Serial.println();
    Serial.println("==============================");
    Serial.println(" MINERVA ROCKETS");
    Serial.println(" ESP32 FOGUETE");
    Serial.println(" PROTOCOL TEST");
    Serial.println("==============================");


    SPI.begin(
        9,
        11,
        10,
        8
    );


    Serial.println("Inicializando SX1262...");


    int state =
        radio.begin(RADIO_FREQUENCY);


    if (state == RADIOLIB_ERR_NONE) {

        Serial.println("SX1262 inicializado!");

    } else {

        Serial.print(
            "Falha ao inicializar SX1262: "
        );

        Serial.println(state);

        while (true) {
            delay(1000);
        }
    }


    Serial.println("Aguardando pacotes...");
}


// ============================================================
// LOOP
// ============================================================

void loop() {

    uint8_t buffer[64];

    int state =
        radio.receive(
            buffer,
            sizeof(buffer)
        );


    if (state == RADIOLIB_ERR_NONE) {

        size_t receivedSize =
            radio.getPacketLength();


        Protocol::Packet packet{};


        bool valid =
            Protocol::decode(
                buffer,
                receivedSize,
                packet
            );


        if (!valid) {

            Serial.println(
                "Pacote invalido!"
            );

            return;
        }


        Serial.print("Pacote recebido. TYPE = 0x");

        Serial.println(
            packet.type,
            HEX
        );


        if (packet.type == Protocol::PING) {

            Serial.println(
                "PING recebido!"
            );


            sendPong(
                packet.sequence
            );


            Serial.println(
                "PONG enviado!"
            );
        }

    } else {

        if (state != RADIOLIB_ERR_RX_TIMEOUT) {

            Serial.print(
                "Erro RX: "
            );

            Serial.println(state);
        }
    }
}