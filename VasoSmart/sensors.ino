#include "config.h"

#define CAMPIONI_MEDIA_ADC 10

// =============================================================================
// INIZIALIZZAZIONE INGRESSI ANALOGICI E SENSORE DHT
// =============================================================================
void initSensori() {
  analogReadResolution(12); // Risoluzione ADC a 12 bit (0 - 4095)
  analogSetPinAttenuation(PIN_WATER_LEVEL, ADC_11db);
  analogSetPinAttenuation(PIN_SOIL_ADC,    ADC_11db);
  analogSetPinAttenuation(PIN_LDR_ADC,     ADC_11db);

  dht.begin();
  Serial.println("[SENSORI] Inizializzati ingressi ADC1 e sensore DHT11.");
}

// =============================================================================
// OVERSAMPLING ADC CON FILTRAGGIO PICCHI (MEDIA SUI CAMPIONI CENTRALI)
// =============================================================================
int leggiADCMedia(uint8_t pin) {
  int letture[CAMPIONI_MEDIA_ADC];
  int somma = 0;
  int minVal = 4095;
  int maxVal = 0;

  for (int i = 0; i < CAMPIONI_MEDIA_ADC; i++) {
    letture[i] = analogRead(pin);
    if (letture[i] < minVal) minVal = letture[i];
    if (letture[i] > maxVal) maxVal = letture[i];
    somma += letture[i];
    delay(2);
  }

  // Sottrae il picco minimo e massimo per scartare il rumore istantaneo
  somma -= (minVal + maxVal);
  return somma / (CAMPIONI_MEDIA_ADC - 2);
}

// =============================================================================
// LETTURA UMIDITÀ TERRENO (% CON FORMULA CALIBRATA)
// =============================================================================
float leggiUmiditaTerreno() {
  int v = leggiADCMedia(PIN_SOIL_ADC);
  float pct = ((v - RAW_TERRENO_ASCIUTTO) / (RAW_TERRENO_BAGNATO - RAW_TERRENO_ASCIUTTO)) * 100.0;
  return constrain(pct, 0.0f, 100.0f);
}

// =============================================================================
// LETTURA SOGLIA FOTORESISTENZA LDR (GIORNO / NOTTE)
// =============================================================================
bool leggiGiornoNotte() {
  int valoreLDR = leggiADCMedia(PIN_LDR_ADC);
  return (valoreLDR < SOGLIA_LDR_NOTTE);
}

// =============================================================================
// LETTURA ANALOGICA LIVELLO ACQUA SERBATOIO
// =============================================================================
bool leggiStatoSerbatoioRobusto() {
  int letturaIstantanea = analogRead(PIN_WATER_LEVEL);
  if (letturaIstantanea > ACQUA_NON_PRESENTE) {
    return true;  // Acqua presente nel serbatoio (OK)
  }
  return false;   // Serbatoio vuoto
}

// =============================================================================
// SUITE DI COMANDI INTERATTIVI SERIALI
// =============================================================================
void processaComandiSeriali() {
  if (!Serial.available()) return;

  char c = Serial.read();

  switch (c) {
    case 'm': case 'M':
      modalitaManualeAttiva = true;
      Serial.println("[CMD] Modalità MANUALE attivata (m/M)");
      break;

    case 'o': case 'O':
      modalitaManualeAttiva       = false; 
      comandoManualeVentola       = false;
      comandoManualePompa         = false;
      comandoManualeNebulizzatore = false;
      allarmeMancanzaAcqua        = false;
      irrigazioneManuale     = false;
      ventilazioneManuale    = false;
      nebulizzazioneManuale  = false;
      statoAttuale                = STATO_MONITORAGGIO;
      Serial.println("[CMD] Modalità AUTOMATICA (ROBOT) ripristinata (o/O)");
      break;

    case 'v': case 'V':
      if (modalitaManualeAttiva) {
        comandoManualeVentola = !comandoManualeVentola;
        Serial.printf("[CMD] Ventola: %s\n", comandoManualeVentola ? "ON" : "OFF");
      } else {
        Serial.println("[CMD] Attivare prima la modalità manuale ('m')");
      }
      break;

    case 'p': case 'P':
      if (modalitaManualeAttiva) {
        comandoManualePompa = !comandoManualePompa;
        Serial.printf("[CMD] Pompa: %s\n", comandoManualePompa ? "ON" : "OFF");
      } else {
        Serial.println("[CMD] Attivare prima la modalità manuale ('m')");
      }
      break;

    case 'u': case 'U':
      if (modalitaManualeAttiva) {
        comandoManualeNebulizzatore = !comandoManualeNebulizzatore;
        Serial.printf("[CMD] Nebulizzatore: %s\n", comandoManualeNebulizzatore ? "ON" : "OFF");
      } else {
        Serial.println("[CMD] Attivare prima la modalità manuale ('m')");
      }
      break;

    case 'g': case 'G':
      if (modalitaManualeAttiva) {
        isGiorno = true;
        Serial.println("[CMD] Ciclo forzato -> GIORNO");
      }
      break;

    case 'n': case 'N':
      if (modalitaManualeAttiva) {
        isGiorno = false;
        Serial.println("[CMD] Ciclo forzato -> NOTTE");
      }
      break;

    case 'a': case 'A':
      if (modalitaManualeAttiva) {
        allarmeMancanzaAcqua = !allarmeMancanzaAcqua;
        Serial.printf("[CMD] Allarme Acqua Simulato: %s\n", allarmeMancanzaAcqua ? "ATTIVO" : "DISATTIVATO");
      }
      break;

    case 's': case 'S':
      fermaTuttiAttuatori();
      statoAttuale                = STATO_MONITORAGGIO;
      Serial.println("[CMD] STOP GENERALE - Ripristino STATO_MONITORAGGIO");
      break;

    default:
      if (c != '\r' && c != '\n') {
        Serial.printf("[CMD] Tasto '%c' non riconosciuto. Usa: m, o, p, v, u, g, n, a, s\n", c);
      }
      break;
  }
}

// =============================================================================
// CAMPIONAMENTO PERIODICO SENSORE ED AGGIORNAMENTO OLED
// =============================================================================
void gestisciCampionamentoSensori() {
  static unsigned long ultimoCampionamento = 0;
  unsigned long ora = millis();

  if (ora - ultimoCampionamento < INTERVALLO_LETTURA_MS) return;
  ultimoCampionamento = ora;

  // Letture sensore acqua e umidità terreno 
  umiditaTerrenoPct = leggiUmiditaTerreno();
  percentualeAcqua  = leggiStatoSerbatoioRobusto();

  // Se la modalità automatica è attiva, aggiorna il ciclo giorno/notte da LDR
  if (!modalitaManualeAttiva) {
    isGiorno = leggiGiornoNotte();
  }

  // Lettura DHT11
  float tempLetta = dht.readTemperature();
  float umidLetta = dht.readHumidity();
  if (!isnan(tempLetta)) temperaturaAria = tempLetta;
  if (!isnan(umidLetta)) umiditaAria     = umidLetta;

  Serial.printf("[SENSORI REALI] Terreno: %.1f%% | Temp: %.1f°C | Umid: %.1f%% | Fase: %s | Serbatoio: %s | Mode: %s\n",
                umiditaTerrenoPct, temperaturaAria, umiditaAria,
                isGiorno ? "GIORNO" : "NOTTE",
                percentualeAcqua ? "OK" : "VUOTO",
                modalitaManualeAttiva ? "MAN" : "AUTO");

  // Aggiorna l'interfaccia sul display OLED
  aggiornaDisplayOLED();
}
