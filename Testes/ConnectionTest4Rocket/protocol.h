#include <Arduino.h>
#include <RadioLib.h>

#include "Protocol.h"


// ============================================================
// SX1262 - HELTEC WIFI LORA 32 V3
// ============================================================

SX1262 radio = new Module(
    8,      // NSS
    14,     // DIO1
    12,     // RESET
    13      // BUSY
);


// ============================================================
// CONFIGURAÇÃO
// ============================================================

constexpr float RADIO_FREQUENCY = 915.0;


// ============================================================
// SEQUÊNCIA
// ============================================================

uint8_t sequence = 0;


// ============================================================
// ENVIA PACOTE
// ============================================================

bool sendPacket(
    const Protocol::Packet& packet
) {

    uint8_t buffer[
        Protocol::MAX_PACKET_SIZE
    ];


    size_t packetSize =
        Protocol::encode(
            packet,
            buffer,
            sizeof(buffer)
        );


    if (packetSize == 0) {

        Serial.println(
            "ERRO: falha ao codificar pacote"
        );

        return false;
    }


    int state =
        radio.transmit(
            buffer,
            packetSize
        );


    if (
        state !=
        RADIOLIB_ERR_NONE
    ) {

        Serial.print(
            "ERRO TX: "
        );

        Serial.println(state);

        return false;
    }


    return true;
}


// ============================================================
// ENVIA PING
// ============================================================

void sendPing() {

    Protocol::Packet packet{};


    packet.type =
        Protocol::PING;


    packet.sequence =
        sequence++;


    packet.length = 0;


    Serial.print(
        "Enviando PING. SEQ="
    );

    Serial.println(
        packet.sequence
    );


    sendPacket(packet);
}


// ============================================================
// ENVIA COMMAND
// ============================================================

void sendCommand(
    uint8_t command
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::COMMAND;


    packet.sequence =
        sequence++;


    packet.length = 1;


    packet.payload[0] =
        command;


    Serial.print(
        "Enviando COMMAND: 0x"
    );

    Serial.print(
        command,
        HEX
    );

    Serial.print(
        " SEQ="
    );

    Serial.println(
        packet.sequence
    );


    sendPacket(packet);
}


// ============================================================
// ENVIA CHANGE_FREQ
// ============================================================

void sendChangeFrequency(
    uint32_t frequencyHz
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::COMMAND;


    packet.sequence =
        sequence++;


    packet.length = 5;


    packet.payload[0] =
        Protocol::CHANGE_FREQ;


    Protocol::writeUint32(
        &packet.payload[1],
        frequencyHz
    );


    Serial.print(
        "Enviando CHANGE_FREQ: "
    );

    Serial.print(
        frequencyHz
    );

    Serial.println(
        " Hz"
    );


    sendPacket(packet);
}


// ============================================================
// PROCESSA PACOTE RECEBIDO
// ============================================================

void processReceivedPacket(
    uint8_t* buffer,
    size_t size
) {

    Protocol::Packet packet{};


    bool valid =
        Protocol::decode(
            buffer,
            size,
            packet
        );


    if (!valid) {

        Serial.println(
            "Pacote invalido!"
        );

        return;
    }


    Serial.print(
        "Pacote recebido. TYPE=0x"
    );

    Serial.print(
        packet.type,
        HEX
    );

    Serial.print(
        " SEQ="
    );

    Serial.println(
        packet.sequence
    );


    // ========================================================
    // PONG
    // ========================================================

    if (
        packet.type ==
        Protocol::PONG
    ) {

        Serial.println(
            ">>> PONG recebido <<<"
        );

        return;
    }


    // ========================================================
    // ACK
    // ========================================================

    if (
        packet.type ==
        Protocol::ACK
    ) {

        if (packet.length != 2) {

            Serial.println(
                "ACK invalido"
            );

            return;
        }


        uint8_t command =
            packet.payload[0];


        uint8_t result =
            packet.payload[1];


        Serial.print(
            "ACK recebido. CMD=0x"
        );

        Serial.print(
            command,
            HEX
        );

        Serial.print(
            " RESULT=0x"
        );

        Serial.println(
            result,
            HEX
        );


        if (
            result ==
            Protocol::ACK_OK
        ) {

            Serial.println(
                ">>> COMANDO ACEITO <<<"
            );

        } else {

            Serial.println(
                ">>> COMANDO RECUSADO <<<"
            );
        }


        return;
    }


    Serial.println(
        "Tipo de pacote desconhecido"
    );
}


// ============================================================
// SETUP
// ============================================================

void setup() {

    Serial.begin(115200);


    delay(2000);


    Serial.println();
    Serial.println(
        "================================"
    );

    Serial.println(
        " MINERVA ROCKETS"
    );

    Serial.println(
        " ESP32 GROUND STATION"
    );

    Serial.println(
        "================================"
    );


    // ========================================================
    // INICIALIZA RÁDIO
    // ========================================================

    Serial.println(
        "Inicializando SX1262..."
    );


    int state =
        radio.begin(
            RADIO_FREQUENCY
        );


    if (
        state !=
        RADIOLIB_ERR_NONE
    ) {

        Serial.print(
            "Falha ao inicializar radio. Codigo: "
        );

        Serial.println(state);


        while (true) {

            delay(1000);
        }
    }


    Serial.println(
        "SX1262 inicializado!"
    );


    Serial.print(
        "Frequencia: "
    );

    Serial.print(
        RADIO_FREQUENCY
    );

    Serial.println(
        " MHz"
    );


    Serial.println();
    Serial.println(
        "Comandos:"
    );

    Serial.println(
        "1 = PING"
    );

    Serial.println(
        "2 = START"
    );

    Serial.println(
        "3 = STOP"
    );

    Serial.println(
        "4 = CHANGE_FREQ"
    );

    Serial.println();
}


// ============================================================
// LOOP
// ============================================================

void loop() {

    // ========================================================
    // VERIFICA TECLADO DO MONITOR SERIAL
    // ========================================================

    if (Serial.available()) {

        char command =
            Serial.read();


        if (command == '1') {

            sendPing();
        }


        else if (command == '2') {

            sendCommand(
                Protocol::START
            );
        }


        else if (command == '3') {

            sendCommand(
                Protocol::STOP
            );
        }


        else if (command == '4') {

            sendChangeFrequency(
                920000000
            );
        }
    }


    // ========================================================
    // RECEBE PACOTES
    // ========================================================

    uint8_t buffer[
        Protocol::MAX_PACKET_SIZE
    ];


    int state =
        radio.receive(
            buffer,
            sizeof(buffer)
        );


    if (
        state ==
        RADIOLIB_ERR_NONE
    ) {

        size_t packetSize =
            radio.getPacketLength();


        processReceivedPacket(
            buffer,
            packetSize
        );


    } else {

        if (
            state !=
            RADIOLIB_ERR_RX_TIMEOUT
        ) {

            Serial.print(
                "Erro RX: "
            );

            Serial.println(state);
        }
    }
}