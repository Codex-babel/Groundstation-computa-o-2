#include <Arduino.h>
#include <RadioLib.h>

#include "Protocol.h"


// ============================================================
// RÁDIO
// ============================================================
//
// Use a mesma configuração que funcionou no seu teste.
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
// ESTÁGIO DO FOGUETE
// ============================================================

uint8_t currentStage = 0;


// ============================================================
// ESTADO DA MUDANÇA DE FREQUÊNCIA
// ============================================================

bool frequencyChangePending = false;

uint8_t pendingSequence = 0;

uint32_t pendingFrequency = 0;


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
// ENVIA ACK NORMAL
// ============================================================

void sendAck(
    uint8_t sequence,
    uint8_t command,
    uint8_t result
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::ACK;


    packet.sequence =
        sequence;


    packet.length =
        2;


    packet.payload[0] =
        command;


    packet.payload[1] =
        result;


    sendPacket(packet);
}


// ============================================================
// PONG
// ============================================================

void sendPong(
    uint8_t sequence
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::PONG;


    packet.sequence =
        sequence;


    packet.length =
        0;


    Serial.println(
        "Enviando PONG..."
    );


    sendPacket(packet);
}


// ============================================================
// CHANGE_FREQ ACK
// ============================================================

void sendFrequencyAck(
    uint8_t sequence,
    uint8_t result
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::CHANGE_FREQ_ACK;


    packet.sequence =
        sequence;


    packet.length =
        1;


    packet.payload[0] =
        result;


    sendPacket(packet);
}


// ============================================================
// CHANGE_FREQ READY
// ============================================================

void sendFrequencyReady(
    uint8_t sequence
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::CHANGE_FREQ_READY;


    packet.sequence =
        sequence;


    packet.length =
        0;


    Serial.println(
        "Enviando CHANGE_FREQ_READY..."
    );


    sendPacket(packet);
}


// ============================================================
// FREQUENCY CHANGED
// ============================================================

void sendFrequencyChanged(
    uint8_t sequence
) {

    Protocol::Packet packet{};


    packet.type =
        Protocol::FREQUENCY_CHANGED;


    packet.sequence =
        sequence;


    packet.length =
        0;


    sendPacket(packet);
}


// ============================================================
// PROCESSA CHANGE_FREQ_REQUEST
// ============================================================

void handleFrequencyRequest(
    const Protocol::Packet& packet
) {

    // --------------------------------------------------------
    // ESTÁGIO 1 NÃO ACEITA COMANDOS
    // --------------------------------------------------------

    if (
        currentStage == 1
    ) {

        Serial.println(
            "CHANGE_FREQ recusado: ESTAGIO 1."
        );


        sendFrequencyAck(
            packet.sequence,
            Protocol::ACK_INVALID_STAGE
        );


        return;
    }


    // --------------------------------------------------------
    // VALIDA TAMANHO
    // --------------------------------------------------------

    if (
        packet.length != 4
    ) {

        Serial.println(
            "CHANGE_FREQ com tamanho invalido."
        );


        sendFrequencyAck(
            packet.sequence,
            Protocol::ACK_INVALID_PARAMETER
        );


        return;
    }


    // --------------------------------------------------------
    // VERIFICA SE JÁ EXISTE UMA OPERAÇÃO
    // --------------------------------------------------------

    if (
        frequencyChangePending
    ) {

        Serial.println(
            "CHANGE_FREQ recusado: dispositivo ocupado."
        );


        sendFrequencyAck(
            packet.sequence,
            Protocol::ACK_BUSY
        );


        return;
    }


    // --------------------------------------------------------
    // LÊ FREQUÊNCIA
    // --------------------------------------------------------

    uint32_t frequency =
        Protocol::readUint32(
            packet.payload
        );


    Serial.print(
        "Solicitacao de frequencia: "
    );

    Serial.print(
        frequency
    );

    Serial.println(
        " Hz"
    );


    // --------------------------------------------------------
    // GUARDA A SOLICITAÇÃO
    // --------------------------------------------------------

    pendingSequence =
        packet.sequence;


    pendingFrequency =
        frequency;


    frequencyChangePending =
        true;


    // --------------------------------------------------------
    // IMPORTANTE:
    //
    // NÃO MUDA A FREQUÊNCIA.
    //
    // Apenas confirma que recebeu e aceitou.
    // --------------------------------------------------------

    sendFrequencyAck(
        packet.sequence,
        Protocol::ACK_OK
    );


    Serial.println(
        "CHANGE_FREQ aceito."
    );

    Serial.println(
        "Aguardando COMMIT..."
    );
}


// ============================================================
// PROCESSA COMMIT
// ============================================================

void handleFrequencyCommit(
    const Protocol::Packet& packet
) {

    if (
        !frequencyChangePending
    ) {

        Serial.println(
            "COMMIT sem REQUEST."
        );

        return;
    }


    if (
        packet.sequence !=
        pendingSequence
    ) {

        Serial.println(
            "COMMIT com sequence incorreta."
        );

        return;
    }


    if (
        packet.length != 4
    ) {

        Serial.println(
            "COMMIT com tamanho invalido."
        );

        return;
    }


    uint32_t frequency =
        Protocol::readUint32(
            packet.payload
        );


    if (
        frequency !=
        pendingFrequency
    ) {

        Serial.println(
            "COMMIT com frequencia diferente!"
        );

        return;
    }


    Serial.println();
    Serial.println(
        "================================"
    );

    Serial.println(
        "CHANGE_FREQ_COMMIT RECEBIDO"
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

    Serial.println(
        "================================"
    );


    // ========================================================
    // AINDA NÃO ALTERAMOS O RÁDIO.
    //
    // Apenas avisamos:
    //
    // "Estou pronto para mudar."
    // ========================================================

    sendFrequencyReady(
        packet.sequence
    );


    Serial.println(
        "READY enviado."
    );

    Serial.println(
        "Frequencia ainda nao foi alterada."
    );


    /*
     * FUTURAMENTE:
     *
     * aqui entra o mecanismo de sincronização.
     *
     * radio.setFrequency(...)
     *
     * mas NÃO vamos fazer isso agora.
     */


    frequencyChangePending =
        false;
}


// ============================================================
// PROCESSA COMMAND
// ============================================================

void handleCommand(
    const Protocol::Packet& packet
) {

    if (
        packet.length < 1
    ) {

        return;
    }


    uint8_t command =
        packet.payload[0];


    // ========================================================
    // ESTÁGIO 1
    // ========================================================

    if (
        currentStage == 1
    ) {

        Serial.println(
            "Comando ignorado: ESTAGIO 1."
        );


        sendAck(
            packet.sequence,
            command,
            Protocol::ACK_INVALID_STAGE
        );


        return;
    }


    // ========================================================
    // START
    // ========================================================

    if (
        command ==
        Protocol::START
    ) {

        Serial.println(
            "START recebido."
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
            "STOP recebido."
        );


        sendAck(
            packet.sequence,
            command,
            Protocol::ACK_OK
        );


        return;
    }


    // ========================================================
    // DESCONHECIDO
    // ========================================================

    sendAck(
        packet.sequence,
        command,
        Protocol::ACK_INVALID_COMMAND
    );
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
    // PING
    // ========================================================

    if (
        packet.type ==
        Protocol::PING
    ) {

        sendPong(
            packet.sequence
        );

        return;
    }


    // ========================================================
    // COMMAND
    // ========================================================

    if (
        packet.type ==
        Protocol::COMMAND
    ) {

        handleCommand(
            packet
        );

        return;
    }


    // ========================================================
    // CHANGE_FREQ_REQUEST
    // ========================================================

    if (
        packet.type ==
        Protocol::CHANGE_FREQ_REQUEST
    ) {

        handleFrequencyRequest(
            packet
        );

        return;
    }


    // ========================================================
    // CHANGE_FREQ_COMMIT
    // ========================================================

    if (
        packet.type ==
        Protocol::CHANGE_FREQ_COMMIT
    ) {

        handleFrequencyCommit(
            packet
        );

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
        " ESP32 FOGUETE"
    );

    Serial.println(
        "================================"
    );


    // --------------------------------------------------------
    // ESTÁGIO
    // --------------------------------------------------------

    currentStage = 0;


    Serial.print(
        "Stage: "
    );

    Serial.println(
        currentStage
    );


    // --------------------------------------------------------
    // RÁDIO
    // --------------------------------------------------------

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
    }
}