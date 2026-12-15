#include <Arduino.h>
#include <RadioLib.h>

#include "Protocol.h"


// ============================================================
// SX1262 - HELTEC WIFI LORA 32 V3
// ============================================================

// ATENÇÃO:
// Estes pinos são os utilizados pela Heltec WiFi LoRa 32 V3.
//
// Se o seu exemplo oficial da Heltec/RadioLib estiver usando
// outra configuração, me mande o exemplo que funcionou no seu
// teste anterior e ajustamos para ele.

SX1262 radio = new Module(
    8,      // NSS
    14,     // DIO1
    12,     // RESET
    13      // BUSY
);


// ============================================================
// CONFIGURAÇÃO DO RÁDIO
// ============================================================

constexpr float RADIO_FREQUENCY = 915.0;

uint32_t currentFrequencyHz = 915000000;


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


    if (state != RADIOLIB_ERR_NONE) {

        Serial.print(
            "ERRO TX: "
        );

        Serial.println(state);

        return false;
    }


    return true;
}


// ============================================================
// ENVIA ACK
// ============================================================

void sendAck(
    uint8_t receivedSequence,
    uint8_t command,
    uint8_t result
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::ACK;


    packet.sequence =
        receivedSequence;


    packet.length = 2;


    packet.payload[0] =
        command;


    packet.payload[1] =
        result;


    Serial.print(
        "Enviando ACK. CMD=0x"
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


    sendPacket(packet);
}


// ============================================================
// PROCESSA COMMAND
// ============================================================

void handleCommand(
    const Protocol::Packet& packet
) {

    if (packet.length < 1) {

        Serial.println(
            "COMMAND sem payload"
        );

        return;
    }


    uint8_t command =
        packet.payload[0];


    Serial.print(
        "Comando recebido: 0x"
    );

    Serial.println(
        command,
        HEX
    );


    // ========================================================
    // START
    // ========================================================

    if (
        command ==
        Protocol::START
    ) {

        Serial.println(
            "START recebido"
        );


        sendAck(
            packet.sequence,
            command,
            Protocol::ACK_OK
        );


        return;
    }


    // ========================================================
    // STOP
    // ========================================================

    if (
        command ==
        Protocol::STOP
    ) {

        Serial.println(
            "STOP recebido"
        );


        sendAck(
            packet.sequence,
            command,
            Protocol::ACK_OK
        );


        return;
    }


    // ========================================================
    // CHANGE_FREQ
    // ========================================================

    if (
        command ==
        Protocol::CHANGE_FREQ
    ) {

        // COMMAND + 4 bytes da frequência
        if (packet.length != 5) {

            Serial.println(
                "CHANGE_FREQ: tamanho invalido"
            );


            sendAck(
                packet.sequence,
                command,
                Protocol::ACK_INVALID_PARAMETER
            );


            return;
        }


        uint32_t frequency =
            Protocol::readUint32(
                &packet.payload[1]
            );


        Serial.print(
            "Frequencia solicitada: "
        );

        Serial.print(
            frequency
        );

        Serial.println(
            " Hz"
        );


        // ====================================================
        // IMPORTANTE
        //
        // AINDA NÃO ALTERAMOS O RÁDIO.
        //
        // Estamos apenas testando o protocolo.
        // ====================================================

        sendAck(
            packet.sequence,
            command,
            Protocol::ACK_OK
        );


        return;
    }


    // ========================================================
    // COMANDO DESCONHECIDO
    // ========================================================

    Serial.println(
        "Comando desconhecido"
    );


    sendAck(
        packet.sequence,
        command,
        Protocol::ACK_INVALID_COMMAND
    );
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

    Serial.println(
        packet.type,
        HEX
    );


    // ========================================================
    // COMMAND
    // ========================================================

    if (
        packet.type ==
        Protocol::COMMAND
    ) {

        handleCommand(packet);

        return;
    }


    // ========================================================
    // PING
    // ========================================================

    if (
        packet.type ==
        Protocol::PING
    ) {

        Serial.println(
            "PING recebido"
        );


        Protocol::Packet response{};


        response.type =
            Protocol::PONG;


        response.sequence =
            packet.sequence;


        response.length = 0;


        sendPacket(response);


        Serial.println(
            "PONG enviado"
        );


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
        " ESP32 FOGUETE"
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


    Serial.println(
        "Aguardando comandos..."
    );
}


// ============================================================
// LOOP
// ============================================================

void loop() {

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