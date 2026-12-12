#include "config.h"

// =============================================================================
// INIZIALIZZAZIONE ATTUATORI
// =============================================================================
void initAttuatori() {
  // Arresto di tutti i Attuatori 
  impostaPompa(false);
  impostaVentola(false);
  impostaNebulizzatore(false);
  // Configura i pin GPIO come uscite digitali per i relè
  pinMode(PIN_RELAY_PUMP, OUTPUT);
  pinMode(PIN_RELAY_FAN,  OUTPUT);
  pinMode(PIN_RELAY_MIST, OUTPUT);

  // Garantisce che all'avvio tutti gli attuatori siano rigorosamente spenti
  fermaTuttiAttuatori();
  Serial.println("[ATTUATORI] Configurate uscite relè per Pompa, Ventola e Nebulizzatore.");
}

// =============================================================================
// DISATTIVAZIONE GENERALE DI SICUREZZA
// =============================================================================
void fermaTuttiAttuatori() {
  impostaPompa(false);
  impostaVentola(false);
  impostaNebulizzatore(false);
  comandoManualeVentola       = false;
  comandoManualePompa         = false;
  comandoManualeNebulizzatore = false;
  allarmeMancanzaAcqua        = false;
  irrigazioneManuale     = false;
  ventilazioneManuale    = false;
  nebulizzazioneManuale  = false;
}

// =============================================================================
// PILOTAGGIO SINGOLI RELÈ (ACTIVE-LOW: LOW = ON, HIGH = OFF)
// =============================================================================
void impostaPompa(bool stato) {
  digitalWrite(PIN_RELAY_PUMP, stato ? RELAY_ON : RELAY_OFF);
}

void impostaVentola(bool stato) {
  digitalWrite(PIN_RELAY_FAN, stato ? RELAY_ON : RELAY_OFF);
}

void impostaNebulizzatore(bool stato) {
  digitalWrite(PIN_RELAY_MIST, stato ? RELAY_OFF : RELAY_ON);
}
