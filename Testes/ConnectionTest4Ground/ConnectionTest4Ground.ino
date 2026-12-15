#include <Arduino.h>
#include <RadioLib.h>

#include "Protocol.h"


// ============================================================
// RÁDIO
// ============================================================
//
// Mantenha aqui a mesma configuração de pinos do exemplo
// que FUNCIONOU na sua Heltec WiFi LoRa 32 V3.
//

SX1262 radio = new Module(
    8,
    14,
    12,
    13
);


// ============================================================
// CONFIGURAÇÃO
// ============================================================

constexpr float RADIO_FREQUENCY = 915.0;


// ============================================================
// ESTADO
// ============================================================

uint8_t sequence = 0;

uint8_t pendingSequence = 0;

uint32_t pendingFrequency = 0;

bool waitingFrequencyAck = false;

bool waitingFrequencyReady = false;


// ============================================================
// ENVIA PACOTE
// ============================================================

bool sendPacket(
    const Protocol::Packet& packet
) {

    uint8_t buffer[
        Protocol::MAX_PACKET_SIZE
    ];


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


    if (
        state !=
        RADIOLIB_ERR_NONE
    ) {

        Serial.print(
            "Erro TX: "
        );

        Serial.println(
            state
        );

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


    packet.length =
        0;


    Serial.println(
        "Enviando PING..."
    );


    sendPacket(packet);
}


// ============================================================
// START / STOP
// ============================================================

void sendCommand(
    uint8_t command
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::COMMAND;


    packet.sequence =
        sequence++;


    packet.length =
        1;


    packet.payload[0] =
        command;


    Serial.print(
        "Enviando COMMAND 0x"
    );

    Serial.println(
        command,
        HEX
    );


    sendPacket(packet);
}


// ============================================================
// SOLICITA MUDANÇA DE FREQUÊNCIA
// ============================================================

void sendChangeFrequencyRequest(
    uint32_t frequency
) {

    if (
        waitingFrequencyAck ||
        waitingFrequencyReady
    ) {

        Serial.println(
            "Ja existe uma mudanca de frequencia em andamento."
        );

        return;
    }


    Protocol::Packet packet{};


    packet.type =
        Protocol::CHANGE_FREQ_REQUEST;


    packet.sequence =
        sequence++;


    packet.length =
        4;


    Protocol::writeUint32(
        packet.payload,
        frequency
    );


    pendingSequence =
        packet.sequence;


    pendingFrequency =
        frequency;


    waitingFrequencyAck =
        true;


    Serial.println();
    Serial.println(
        "================================"
    );

    Serial.println(
        "CHANGE FREQUENCY REQUEST"
    );

    Serial.print(
        "Frequencia: "
    );

    Serial.print(
        frequency
    );

    Serial.println(
        " Hz"
    );

    Serial.print(
        "Sequence: "
    );

    Serial.println(
        pendingSequence
    );

    Serial.println(
        "================================"
    );


    sendPacket(packet);
}


// ============================================================
// ENVIA COMMIT
// ============================================================

void sendFrequencyCommit() {

    Protocol::Packet packet{};


    packet.type =
        Protocol::CHANGE_FREQ_COMMIT;


    packet.sequence =
        pendingSequence;


    packet.length =
        4;


    Protocol::writeUint32(
        packet.payload,
        pendingFrequency
    );


    Serial.println();
    Serial.println(
        "Enviando CHANGE_FREQ_COMMIT..."
    );


    waitingFrequencyAck =
        false;


    waitingFrequencyReady =
        true;


    sendPacket(packet);
}


// ============================================================
// RECEBE PACOTE
// ============================================================

void processReceivedPacket(
    uint8_t* buffer,
    size_t size
) {

    Protocol::Packet packet{};


    if (
        !Protocol::decode(
            buffer,
            size,
            packet
        )
    ) {

        Serial.println(
            "Pacote invalido!"
        );

        return;
    }


    Serial.print(
        "RX TYPE=0x"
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
            ">>> PONG RECEBIDO <<<"
        );

        return;
    }


    // ========================================================
    // CHANGE_FREQ_ACK
    // ========================================================

    if (
        packet.type ==
        Protocol::CHANGE_FREQ_ACK
    ) {

        if (
            packet.sequence !=
            pendingSequence
        ) {

            Serial.println(
                "ACK de frequencia com sequence incorreta."
            );

            return;
        }


        if (
            packet.length < 1
        ) {

            Serial.println(
                "ACK invalido."
            );

            return;
        }


        uint8_t result =
            packet.payload[0];


        if (
            result ==
            Protocol::ACK_OK
        ) {

            Serial.println(
                ">>> FOGUETE ACEITOU A MUDANCA <<<"
            );


            sendFrequencyCommit();

        } else {

            Serial.print(
                "Foguete recusou. Codigo: "
            );

            Serial.println(
                result
            );


            waitingFrequencyAck =
                false;
        }


        return;
    }


    // ========================================================
    // CHANGE_FREQ_READY
    // ========================================================

    if (
        packet.type ==
        Protocol::CHANGE_FREQ_READY
    ) {

        if (
            packet.sequence !=
            pendingSequence
        ) {

            Serial.println(
                "READY com sequence incorreta."
            );

            return;
        }


        Serial.println();
        Serial.println(
            "================================"
        );

        Serial.println(
            ">>> FOGUETE PRONTO PARA MUDAR <<<"
        );

        Serial.println(
            "================================"
        );


        /*
         * IMPORTANTE:
         *
         * AINDA NÃO MUDAMOS A FREQUÊNCIA.
         *
         * Estamos apenas testando o handshake.
         */


        waitingFrequencyReady =
            false;


        Serial.println(
            "Handshake concluido."
        );

        Serial.println(
            "A frequencia NAO foi alterada ainda."
        );


        return;
    }


    // ========================================================
    // FREQUENCY_CHANGED
    // ========================================================

    if (
        packet.type ==
        Protocol::FREQUENCY_CHANGED
    ) {

        Serial.println(
            ">>> FREQUENCIA ALTERADA <<<"
        );

        return;
    }


    // ========================================================
    // ACK NORMAL
    // ========================================================

    if (
        packet.type ==
        Protocol::ACK
    ) {

        if (
            packet.length >= 2
        ) {

            uint8_t command =
                packet.payload[0];

            uint8_t result =
                packet.payload[1];


            Serial.print(
                "ACK CMD=0x"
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
        }


        return;
    }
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
        " ESP32 GROUND"
    );

    Serial.println(
        "================================"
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
            "Falha no radio: "
        );

        Serial.println(
            state
        );


        while (true) {

            delay(1000);
        }
    }


    Serial.println(
        "Radio inicializado!"
    );


    Serial.println();
    Serial.println(
        "COMANDOS:"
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
        "4 = CHANGE FREQ"
    );

    Serial.println();
}


// ============================================================
// LOOP
// ============================================================

void loop() {

    // ========================================================
    // SERIAL DO COMPUTADOR
    // ========================================================

    if (
        Serial.available()
    ) {

        char command =
            Serial.read();


        if (
            command == '1'
        ) {

            sendPing();
        }


        else if (
            command == '2'
        ) {

            sendCommand(
                Protocol::START
            );
        }


        else if (
            command == '3'
        ) {

            sendCommand(
                Protocol::STOP
            );
        }


        else if (
            command == '4'
        ) {

            // TESTE:
            // 915 MHz -> solicitar 920 MHz

            sendChangeFrequencyRequest(
                920000000
            );
        }
    }


    // ========================================================
    // RECEPÇÃO LORA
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
    }
}