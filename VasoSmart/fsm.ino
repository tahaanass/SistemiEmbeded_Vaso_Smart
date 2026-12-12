#include "config.h"

const char* nomiStati[] = {
  "STATO_INIT",            
  "STATO_MONITORAGGIO",    
  "STATO_IRRIGAZIONE",     
  "STATO_VENTILAZIONE",    
  "STATO_NEBULIZZAZIONE", 
  "STATO_ERRORE"
};

// Function helper locale per la disattivazione ordinata degli attuatori FSM
static void gestisci_fms_OFF();
// =============================================================================
// CORE FSM: GESTIONE TRANSIZIONI, ISTERESI E SAFETY INTERLOCKS
// =============================================================================
void gestisciFSM() {
  unsigned long ora = millis();
  // ---------------------------------------------------------------------------
  // SAFETY INTERLOCK PRIMARIO (Priorità Assoluta)
  // Se manca acqua nel serbatoio o è forzata la simulazione allarme, la FSM
  // transita immediatamente allo STATO_ERRORE spegnendo gli attuatori.
  // ---------------------------------------------------------------------------
  if (!percentualeAcqua || allarmeMancanzaAcqua) {
    statoAttuale = STATO_ERRORE;
  }

  // ---------------------------------------------------------------------------
  // CALCOLO SOGLIE D'ISTERESI DINAMICHE (Settataggio Circadiano Basilico)
  // ---------------------------------------------------------------------------
  float targetPompaON    = isGiorno ? 30.0 : 20.0;
  float targetPompaOFF   = isGiorno ? 50.0 : 40.0;
  float targetVentolaON  = isGiorno ? 28.0 : 24.0;
  float targetVentolaOFF = isGiorno ? 25.0 : 22.0;
  float targetMistON     = isGiorno ? 40.0 : 30.0;
  float targetMistOFF    = isGiorno ? 55.0 : 45.0;

  // ---------------------------------------------------------------------------
  // EVALUATION DEGLI STATI FSM
  // ---------------------------------------------------------------------------
  switch (statoAttuale) {

    case STATO_MONITORAGGIO:
      // In IDLE tutti gli attuatori rimangono spenti
      impostaPompa(false);
      impostaVentola(false);
      impostaNebulizzatore(false);

      if (modalitaManualeAttiva) { 
      // ---- RAMO MAN: MODALITÀ MANUALE ATTIVA (modalitaManualeAttiva == true) ----
        if (comandoManualePompa) {
          irrigazioneManuale = true;
          tempoAvvioPompa = ora;
          statoAttuale = STATO_IRRIGAZIONE;
        }
        else if (comandoManualeVentola) {
          ventilazioneManuale = true;
          statoAttuale = STATO_VENTILAZIONE;
        }
        else if (comandoManualeNebulizzatore) {
          nebulizzazioneManuale = true;
          statoAttuale = STATO_NEBULIZZAZIONE;
        }
        else if (allarmeMancanzaAcqua) {
          fermaTuttiAttuatori();
          statoAttuale = STATO_ERRORE;
        }
      }
      // ---- RAMO ROBOT : MODALITÀ AUTOMATICA CLOSED-LOOP (modalitaManualeAttiva == false) ----
      else {
        // Valuta l'irrigazione rispettando il tempo di Cooldown (60 secondi)
        if (umiditaTerrenoPct < targetPompaON && percentualeAcqua &&
            (ora - ultimoSpegnimentoPompa >= COOLDOWN_POMPA_MS)) {
          irrigazioneManuale = false;
          statoAttuale = STATO_IRRIGAZIONE;
          tempoAvvioPompa = ora;
        }
        else if (temperaturaAria > targetVentolaON) {
          ventilazioneManuale = false;
          statoAttuale = STATO_VENTILAZIONE;
        }
        else if (umiditaAria < targetMistON) {
          nebulizzazioneManuale = false;
          statoAttuale = STATO_NEBULIZZAZIONE;
        }
      }
      if(statoAttuale != STATO_MONITORAGGIO){
        Serial.printf("[FSM] Override closed-Loop (%s) -> %s",
                  modalitaManualeAttiva ? "MANUALE" : "AUTO",
                  nomiStati[statoAttuale]);
      }   
      break;

    case STATO_IRRIGAZIONE:
      impostaPompa(true);

      // Gestione disattivazione per modalità manuale
      if (irrigazioneManuale){
        if(!comandoManualePompa || !modalitaManualeAttiva) {
          gestisci_fms_OFF();
        }  
      }else if ((umiditaTerrenoPct >= targetPompaOFF) ||
            (ora - tempoAvvioPompa >= MAX_POMPA_RUN_MS) ||
            !percentualeAcqua) {
        gestisci_fms_OFF(); // Gestione disattivazione per modalità automatica closed-loop
      }
      break;

    case STATO_VENTILAZIONE:
      
      impostaVentola(true);
      if (ventilazioneManuale){
        if(!comandoManualeVentola || !modalitaManualeAttiva) {
          gestisci_fms_OFF();
        }
      }
      else if (temperaturaAria <= targetVentolaOFF) {
        gestisci_fms_OFF();
      }
      break;

    case STATO_NEBULIZZAZIONE:
      impostaNebulizzatore(true);

      if (nebulizzazioneManuale){
        if(!comandoManualeNebulizzatore || !modalitaManualeAttiva) {
          gestisci_fms_OFF();
        }  
      }
      else if (umiditaAria >= targetMistOFF) {
        gestisci_fms_OFF();
      }
      break;

    case STATO_ERRORE:
      fermaTuttiAttuatori();

      // Condizione di ripristino dall'allarme
      if (percentualeAcqua && !allarmeMancanzaAcqua) {
        gestisci_fms_OFF();
      }
      break;
  }
}

// =============================================================================
// HELPER PER SPEGNIMENTO ED RESET DELLE FLAG FSM
// =============================================================================
static void gestisci_fms_OFF() {
  unsigned long ora = millis();
  const char* nomeStato = "" ;
  switch (statoAttuale) {
    case STATO_IRRIGAZIONE:
      impostaPompa(false);
      ultimoSpegnimentoPompa = ora;
      irrigazioneManuale = false;
      nomeStato  = "irrigazione";
      break;

    case STATO_VENTILAZIONE:
      impostaVentola(false);
      ventilazioneManuale = false;
      nomeStato = "ventilazione";
      break;

    case STATO_NEBULIZZAZIONE:
      impostaNebulizzatore(false);
      nebulizzazioneManuale = false;
      nomeStato = "nebulizzazione";
      break;
    
    case STATO_ERRORE:
      nomeStato = "Allarme Acqua Rientrato";
      break;
  }

  statoAttuale = !percentualeAcqua ? STATO_ERRORE : STATO_MONITORAGGIO;
  if(statoAttuale == STATO_MONITORAGGIO)
    Serial.printf("[FSM] Fine %s (%s) -> %s\n",
                nomeStato,
                modalitaManualeAttiva ? "MANUALE" : "AUTO",
                !percentualeAcqua ? "STATO_ERRORE" : "STATO_MONITORAGGIO");

}
