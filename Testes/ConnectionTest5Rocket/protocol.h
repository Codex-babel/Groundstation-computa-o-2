#ifndef PROTOCOL_H
#define PROTOCOL_H

// ============================================================
// PROTOCOLO GROUND <-> FOGUETE
// ============================================================

// Tipos de mensagem
#define MSG_PING                 0x01
#define MSG_PONG                 0x02

#define MSG_CHANGE_FREQ_REQUEST  0x10
#define MSG_CHANGE_FREQ_ACK      0x11
#define MSG_CHANGE_FREQ_COMMIT   0x12
#define MSG_CHANGE_FREQ_READY    0x13
#define MSG_CHANGE_FREQ_CONFIRM  0x14
#define MSG_CHANGE_FREQ_ABORT    0x15


// Frequências de teste
#define DEFAULT_FREQUENCY 915.0
#define TEST_FREQUENCY    920.0


// Timeout do handshake
#define HANDSHAKE_TIMEOUT 3000


// Estrutura para comando de frequência
struct FrequencyCommand {

  uint8_t type;

  float frequency;

};


// Estrutura simples de mensagem
struct Message {

  uint8_t type;

  float frequency;

};

#endif