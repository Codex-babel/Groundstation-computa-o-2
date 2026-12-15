#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <Arduino.h>

namespace Protocol {

    // ============================================================
    // PROTOCOLO
    // ============================================================

    constexpr uint8_t MAGIC_1 = 0xA5;
    constexpr uint8_t MAGIC_2 = 0x5A;

    constexpr uint8_t VERSION = 1;

    constexpr uint8_t MAX_PAYLOAD = 32;

    // ============================================================
    // TIPOS DE MENSAGEM
    // ============================================================

    enum MessageType : uint8_t {

        PING = 0x01,
        PONG = 0x02,

        COMMAND = 0x10,
        ACK = 0x11,

        TELEMETRY = 0x20,
        STATUS = 0x21
    };

    // ============================================================
    // COMANDOS
    // ============================================================

    enum Command : uint8_t {

        START = 0x01,
        STOP = 0x02,

        CHANGE_FREQ = 0xAA
    };

    // ============================================================
    // CÓDIGOS DE ACK
    // ============================================================

    enum AckCode : uint8_t {

        ACK_OK = 0x00,
        ACK_ERROR = 0x01,
        ACK_INVALID_COMMAND = 0x02,
        ACK_INVALID_PARAMETER = 0x03,
        ACK_BUSY = 0x04
    };

    // ============================================================
    // PACOTE
    // ============================================================

    struct Packet {

        uint8_t type;
        uint8_t sequence;
        uint8_t length;

        uint8_t payload[MAX_PAYLOAD];
    };


    // ============================================================
    // CRC16
    // ============================================================

    inline uint16_t crc16(const uint8_t* data, size_t length) {

        uint16_t crc = 0xFFFF;

        for (size_t i = 0; i < length; i++) {

            crc ^= data[i];

            for (uint8_t bit = 0; bit < 8; bit++) {

                if (crc & 1) {
                    crc = (crc >> 1) ^ 0xA001;
                } else {
                    crc >>= 1;
                }
            }
        }

        return crc;
    }


    // ============================================================
    // SERIALIZAÇÃO
    // ============================================================

    inline size_t encode(
        const Packet& packet,
        uint8_t* buffer,
        size_t bufferSize
    ) {

        const size_t totalSize =
            2 +       // MAGIC
            1 +       // VERSION
            1 +       // TYPE
            1 +       // SEQUENCE
            1 +       // LENGTH
            packet.length +
            2;        // CRC

        if (packet.length > MAX_PAYLOAD) {
            return 0;
        }

        if (bufferSize < totalSize) {
            return 0;
        }

        size_t index = 0;

        buffer[index++] = MAGIC_1;
        buffer[index++] = MAGIC_2;

        buffer[index++] = VERSION;

        buffer[index++] = packet.type;

        buffer[index++] = packet.sequence;

        buffer[index++] = packet.length;

        for (uint8_t i = 0; i < packet.length; i++) {
            buffer[index++] = packet.payload[i];
        }

        uint16_t crc = crc16(buffer, index);

        buffer[index++] = crc & 0xFF;
        buffer[index++] = (crc >> 8) & 0xFF;

        return index;
    }


    // ============================================================
    // DESSERIALIZAÇÃO
    // ============================================================

    inline bool decode(
        const uint8_t* buffer,
        size_t bufferSize,
        Packet& packet
    ) {

        if (bufferSize < 8) {
            return false;
        }

        if (buffer[0] != MAGIC_1 ||
            buffer[1] != MAGIC_2) {

            return false;
        }

        if (buffer[2] != VERSION) {
            return false;
        }

        uint8_t length = buffer[5];

        if (length > MAX_PAYLOAD) {
            return false;
        }

        size_t expectedSize =
            2 +
            1 +
            1 +
            1 +
            1 +
            length +
            2;

        if (bufferSize != expectedSize) {
            return false;
        }

        uint16_t receivedCRC =
            buffer[bufferSize - 2] |
            ((uint16_t)buffer[bufferSize - 1] << 8);

        uint16_t calculatedCRC =
            crc16(buffer, bufferSize - 2);

        if (receivedCRC != calculatedCRC) {
            return false;
        }

        packet.type = buffer[3];

        packet.sequence = buffer[4];

        packet.length = length;

        for (uint8_t i = 0; i < length; i++) {

            packet.payload[i] =
                buffer[6 + i];
        }

        return true;
    }

}

#endif