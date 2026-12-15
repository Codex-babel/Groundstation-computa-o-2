#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

#include "Protocol.h"


SX1262 radio = new Module(
    8,
    14,
    12,
    13
);


constexpr float RADIO_FREQUENCY = 915.0;

uint8_t sequence = 0;


// ============================================================
// ENVIA PACOTE
// ============================================================

bool sendPacket(
    const Protocol::Packet& packet
) {

    uint8_t buffer[64];

    size_t size =
        Protocol::encode(
            packet,
            buffer,
            sizeof(buffer)
        );


    if (size == 0) {

        Serial.println(
            "Erro codificando pacote"
        );

        return false;
    }


    int state =
        radio.transmit(
            buffer,
            size
        );


    if (state != RADIOLIB_ERR_NONE) {

        Serial.print(
            "Erro TX: "
        );

        Serial.println(state);

        return false;
    }


    return true;
}


// ============================================================
// PING
// ============================================================

void sendPing() {

    Protocol::Packet packet{};

    packet.type =
        Protocol::PING;

    packet.sequence =
        sequence++;

    packet.length = 0;


    Serial.print(
        "Enviando PING. SEQ = "
    );

    Serial.println(
        packet.sequence
    );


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
    Serial.println(" ESP32 GROUND");
    Serial.println(" PROTOCOL TEST");
    Serial.println("==============================");


    SPI.begin(
        9,
        11,
        10,
        8
    );


    Serial.println(
        "Inicializando SX1262..."
    );


    int state =
        radio.begin(
            RADIO_FREQUENCY
        );


    if (state == RADIOLIB_ERR_NONE) {

        Serial.println(
            "SX1262 inicializado!"
        );

    } else {

        Serial.print(
            "Falha ao inicializar SX1262: "
        );

        Serial.println(state);

        while (true) {
            delay(1000);
        }
    }
}


// ============================================================
// LOOP
// ============================================================

void loop() {

    sendPing();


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
                "PONG invalido!"
            );

            return;
        }


        if (packet.type ==
            Protocol::PONG) {

            Serial.print(
                "PONG recebido! SEQ = "
            );

            Serial.println(
                packet.sequence
            );

            Serial.println(
                ">>> PROTOCOLO OK <<<"
            );
        }

    } else {

        Serial.print(
            "Nenhuma resposta. Codigo: "
        );

        Serial.println(state);
    }


    delay(2000);
}