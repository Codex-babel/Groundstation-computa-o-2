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

float pendingFrequency = 0;

bool frequencyChangePending = false;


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
// ALTERAR FREQUÊNCIA
// ============================================================

bool changeFrequency(float frequency) {

  Serial.print("Mudando frequencia para ");
  Serial.print(frequency);
  Serial.println(" MHz");


  int state = radio.setFrequency(frequency);


  if (state != RADIOLIB_ERR_NONE) {

    Serial.print("ERRO setFrequency: ");
    Serial.println(state);

    return false;
  }


  currentFrequency = frequency;


  Serial.print("Nova frequencia: ");
  Serial.print(currentFrequency);
  Serial.println(" MHz");


  return true;
}


// ============================================================
// PROCESSAR MENSAGEM
// ============================================================

void processMessage(Message &message) {


  // ----------------------------------------------------------
  // PING
  // ----------------------------------------------------------

  if (message.type == MSG_PING) {

    Serial.println("PING recebido.");

    sendMessage(MSG_PONG);

    Serial.println("PONG enviado.");

    return;
  }


  // ----------------------------------------------------------
  // REQUEST
  // ----------------------------------------------------------

  if (message.type == MSG_CHANGE_FREQ_REQUEST) {

    Serial.println();
    Serial.println("==============================");
    Serial.println("REQUEST DE MUDANCA RECEBIDO");
    Serial.println("==============================");


    pendingFrequency = message.frequency;

    frequencyChangePending = true;


    Serial.print("Frequencia solicitada: ");
    Serial.print(pendingFrequency);
    Serial.println(" MHz");


    // Responde que recebeu
    sendMessage(
      MSG_CHANGE_FREQ_ACK,
      pendingFrequency
    );


    Serial.println("ACK enviado.");

    return;
  }


  // ----------------------------------------------------------
  // COMMIT
  // ----------------------------------------------------------

  if (message.type == MSG_CHANGE_FREQ_COMMIT) {


    if (!frequencyChangePending) {

      Serial.println(
        "COMMIT recebido sem REQUEST."
      );

      return;
    }


    if (message.frequency != pendingFrequency) {

      Serial.println(
        "Frequencia do COMMIT diferente do REQUEST."
      );

      return;
    }


    Serial.println();
    Serial.println("COMMIT recebido.");


    // Avisamos o Ground que estamos prontos
    sendMessage(
      MSG_CHANGE_FREQ_READY,
      pendingFrequency
    );


    Serial.println("READY enviado.");


    delay(100);


    // Agora muda a frequência
    if (changeFrequency(pendingFrequency)) {

      frequencyChangePending = false;

      Serial.println(
        "Frequencia alterada com sucesso."
      );

    } else {

      Serial.println(
        "ERRO ao alterar frequencia."
      );

      frequencyChangePending = false;
    }


    return;
  }


  // ----------------------------------------------------------
  // CONFIRM
  // ----------------------------------------------------------

  if (message.type == MSG_CHANGE_FREQ_CONFIRM) {

    Serial.println();
    Serial.println("CONFIRM recebido do Ground.");


    if (message.frequency == currentFrequency) {

      Serial.println(
        ">>> SINCRONIZACAO CONFIRMADA <<<"
      );

    } else {

      Serial.println(
        "ERRO: frequencias diferentes!"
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
  Serial.println("==============================");
  Serial.println("ESP32 FOGUETE");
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


  Serial.println(
    "Aguardando comandos..."
  );
}


// ============================================================
// LOOP
// ============================================================

void loop() {

  Message message;


  int state = radio.receive(
    (uint8_t*)&message,
    sizeof(message),
    1000
  );


  if (state == RADIOLIB_ERR_NONE) {

    processMessage(message);
  }
}