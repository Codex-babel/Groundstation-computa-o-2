#include <RadioLib.h>
#include "Protocol.h"


// ============================================================
// SX1262
// ============================================================

SX1262 radio = new Module(
  10,   // NSS
  2,    // DIO1
  3,    // NRST
  9     // BUSY
);


// ============================================================
// ESTADO
// ============================================================

float currentFrequency = DEFAULT_FREQUENCY;

bool changingFrequency = false;

float requestedFrequency = 0;


// ============================================================
// ENVIO
// ============================================================

void sendMessage(uint8_t type, float frequency = 0) {

  Message message;

  message.type = type;
  message.frequency = frequency;

  int state = radio.transmit(
    (uint8_t*)&message,
    sizeof(message)
  );

  if (state != RADIOLIB_ERR_NONE) {

    Serial.print("Erro transmitindo: ");
    Serial.println(state);

  }
}


// ============================================================
// RECEBIMENTO
// ============================================================

bool receiveMessage(Message &message, unsigned long timeout) {

  int state = radio.receive(
    (uint8_t*)&message,
    sizeof(message),
    timeout
  );

  if (state == RADIOLIB_ERR_NONE) {
    return true;
  }

  return false;
}


// ============================================================
// ALTERAR FREQUÊNCIA
// ============================================================

bool changeFrequency(float frequency) {

  Serial.print("Mudando para ");
  Serial.print(frequency);
  Serial.println(" MHz");

  int state = radio.setFrequency(frequency);

  if (state != RADIOLIB_ERR_NONE) {

    Serial.print("ERRO setFrequency: ");
    Serial.println(state);

    return false;
  }

  currentFrequency = frequency;

  Serial.print("Frequencia atual: ");
  Serial.print(currentFrequency);
  Serial.println(" MHz");

  return true;
}


// ============================================================
// PING
// ============================================================

void sendPing() {

  Serial.println();
  Serial.println("Enviando PING...");

  sendMessage(MSG_PING);

  Message message;

  if (receiveMessage(message, 3000)) {

    if (message.type == MSG_PONG) {

      Serial.println(">>> PONG RECEBIDO <<<");

    }

  } else {

    Serial.println("Timeout esperando PONG");

  }
}


// ============================================================
// MUDANÇA DE FREQUÊNCIA
// ============================================================

void requestFrequencyChange(float newFrequency) {

  if (changingFrequency) {

    Serial.println("Mudanca de frequencia ja em andamento.");

    return;
  }


  changingFrequency = true;

  requestedFrequency = newFrequency;


  Serial.println();
  Serial.println("==============================");
  Serial.println("INICIANDO MUDANCA DE FREQUENCIA");
  Serial.println("==============================");


  // ----------------------------------------------------------
  // ETAPA 1
  // ----------------------------------------------------------

  Serial.println("1. Enviando REQUEST...");

  sendMessage(
    MSG_CHANGE_FREQ_REQUEST,
    requestedFrequency
  );


  // ----------------------------------------------------------
  // ETAPA 2
  // ----------------------------------------------------------

  Message message;

  Serial.println("Esperando ACK...");


  unsigned long startTime = millis();

  bool ackReceived = false;


  while (millis() - startTime < HANDSHAKE_TIMEOUT) {

    if (receiveMessage(message, 500)) {

      if (
        message.type == MSG_CHANGE_FREQ_ACK &&
        message.frequency == requestedFrequency
      ) {

        ackReceived = true;

        break;
      }
    }
  }


  if (!ackReceived) {

    Serial.println("ERRO: ACK nao recebido.");

    changingFrequency = false;

    return;
  }


  Serial.println("ACK recebido!");


  // ----------------------------------------------------------
  // ETAPA 3
  // ----------------------------------------------------------

  Serial.println("2. Enviando COMMIT...");

  sendMessage(
    MSG_CHANGE_FREQ_COMMIT,
    requestedFrequency
  );


  // ----------------------------------------------------------
  // ETAPA 4
  // ----------------------------------------------------------

  Serial.println("Esperando READY...");

  startTime = millis();

  bool readyReceived = false;


  while (millis() - startTime < HANDSHAKE_TIMEOUT) {

    if (receiveMessage(message, 500)) {

      if (
        message.type == MSG_CHANGE_FREQ_READY &&
        message.frequency == requestedFrequency
      ) {

        readyReceived = true;

        break;
      }
    }
  }


  if (!readyReceived) {

    Serial.println("ERRO: READY nao recebido.");

    changingFrequency = false;

    return;
  }


  Serial.println("READY recebido!");


  // ----------------------------------------------------------
  // ETAPA 5
  // ----------------------------------------------------------

  Serial.println("3. Mudando frequencia do Ground...");


  if (!changeFrequency(requestedFrequency)) {

    Serial.println("Falha ao mudar frequencia.");

    changingFrequency = false;

    return;
  }


  // ----------------------------------------------------------
  // ETAPA 6
  // ----------------------------------------------------------

  Serial.println("4. Enviando CONFIRM...");

  sendMessage(
    MSG_CHANGE_FREQ_CONFIRM,
    requestedFrequency
  );


  // ----------------------------------------------------------

  Serial.println();
  Serial.println("==============================");
  Serial.println("MUDANCA CONCLUIDA");
  Serial.println("==============================");


  changingFrequency = false;
}


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(2000);


  Serial.println();
  Serial.println("==============================");
  Serial.println("GROUND STATION ESP32");
  Serial.println("==============================");


  Serial.print("Inicializando SX1262... ");


  int state = radio.begin(DEFAULT_FREQUENCY);


  if (state == RADIOLIB_ERR_NONE) {

    Serial.println("OK");

  } else {

    Serial.print("ERRO ");
    Serial.println(state);

    while (true) {

      delay(1000);
    }
  }


  currentFrequency = DEFAULT_FREQUENCY;


  Serial.print("Frequencia: ");
  Serial.print(currentFrequency);
  Serial.println(" MHz");


  Serial.println();
  Serial.println("Comandos:");
  Serial.println("1 = PING");
  Serial.println("4 = mudar para 920 MHz");
  Serial.println();
}


// ============================================================
// LOOP
// ============================================================

void loop() {

  if (Serial.available()) {

    char command = Serial.read();


    if (command == '1') {

      sendPing();
    }


    else if (command == '4') {

      requestFrequencyChange(
        TEST_FREQUENCY
      );
    }
  }
}