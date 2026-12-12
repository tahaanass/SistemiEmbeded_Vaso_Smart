/*
================================================================================
  PROGETTO: Vaso Smart Closed-Loop (Firmware Modulare per Arduino IDE)
  TARGET: ESP32 Dev Module
  PIANTA TARGET: Pianta Grassa (Generico)
================================================================================
*/

#include "config.h"

// Credenziali Rete Wi-Fi e Broker MQTT
const char* WIFI_SSID     = "WI-FI_name";               // Nome della propria rete 
const char* WIFI_PASSWORD = "Password_WI-FI_name";      // Password della rete
const char* MQTT_SERVER   = "mqtt.atrent.it";     // Broker MQTT
const int   MQTT_PORT     = 1883;                 // Porta TCP standard
const char* MQTT_CLIENT_ID = "ESP32_VasoSmart";   // Client ID per il broker MQTT

// Parametri di Timing (in millisecondi)
const unsigned long INTERVALLO_LETTURA_MS = 2000;  // Campionamento sensori ogni 2 secondi
const unsigned long INTERVALLO_MQTT_MS    = 5000;  // Invio telemetria MQTT ogni 5 secondi
const unsigned long MAX_POMPA_RUN_MS      = 6000;  // Timeout di sicurezza irrigazione: 6 secondi
const unsigned long COOLDOWN_POMPA_MS     = 60000; // Tempo di riposo obbligatorio tra irrigazioni: 60s

// Taratura Sensori Analogici
const float RAW_TERRENO_ASCIUTTO = 0.0;    // Valore ADC a terreno completamente asciutto (0%)
const float RAW_TERRENO_BAGNATO  = 2000.0; // Valore ADC a terreno totalmente bagnato (100%)
const int   ACQUA_NON_PRESENTE   = 800;    // Soglia ADC sotto la quale il serbatoio è vuoto
const int   SOGLIA_LDR_NOTTE     = 2500;   // Soglia LDR per commutazione Giorno/Notte

// Variabili Globali di Stato
StatoFSM statoAttuale     = STATO_INIT;
float umiditaTerrenoPct   = 0.0;
float temperaturaAria     = 0.0;
float umiditaAria         = 0.0;
bool  isGiorno            = true;   // true = Luce , false = Notte
bool  percentualeAcqua    = true;   // true = Acqua presente, false = Serbatoio vuoto

// Variabili Gestione Modalità e Override Manuale
bool modalitaManualeAttiva       = false; // false = AUTO (ROBOT), true = MANUALE (MAN)
bool comandoManualePompa         = false; // Flag comando manuale pompa
bool comandoManualeVentola       = false; // Flag comando manuale ventola
bool comandoManualeNebulizzatore = false; // Flag comando manuale nebulizzatore
bool allarmeMancanzaAcqua        = false; // Flag simulazione allarme mancanza acqua
bool oledOk                      = false; // Flag di controllo in caso lo schermo oled è spento

// Flag Tracciamento Origine Transizione FSM
bool irrigazioneManuale     = false;
bool ventilazioneManuale    = false;
bool nebulizzazioneManuale  = false;

// Timer di Sistema per FSM
unsigned long tempoAvvioPompa         = 0;
unsigned long ultimoSpegnimentoPompa  = 0;

// Istanze Hardware dello schermo Oled e Rete
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT              dht(PIN_DHT, DHTTYPE);
WiFiClient       espClient;
PubSubClient     mqttClient(espClient);

// =============================================================================
// SETUP PRINCIPALE
// =============================================================================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[SYSTEM] Avvio Vaso Smart Closed-Loop per Basilico...");
  // Inizializzazione controllata dei sottosistemi hardware
  initAttuatori();    // Attruatori
  initDisplay();      // Schermo Oled
  initSensori();      // Sensori
  initWiFiAndMQTT();  // MQTT + WI-FI

  // Transizione allo stato operativo iniziale
  statoAttuale = STATO_MONITORAGGIO;
  Serial.println("[FSM] Setup completato -> STATO_MONITORAGGIO");
}

// =============================================================================
// MAIN LOOP NON BLOCCANTE
// =============================================================================
void loop() {
  processaComandiSeriali();       // Comandi interattivi da Serial Monitor

  gestisciWiFiAndMQTT();          // Gestisce il ripristino connessione Wi-Fi e la gestione dei pacchetti MQTT

  gestisciCampionamentoSensori(); // Campiona periodicamente i sensori ambientali ed aggiorna il display OLED

  gestisciTelemetriaMQTT();       // Trasmette la telemetria verso il broker MQTT se connesso

  gestisciFSM();                  // Esegue la Macchina a Stati Finiti (FSM) ed applica l'isteresi/interlock

  yield();                        // Rilascia la CPU per evitare il reset del Watchdog Timer dell'ESP32
}
