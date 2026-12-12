#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>

// =============================================================================
// MAPPATURA PIN GPIO ESP32
// =============================================================================
#define PIN_SOIL_ADC     36    // Sensore Umidità Terreno (ADC1_CH0)
#define PIN_LDR_ADC      35    // Fotoresistenza LDR (ADC1_CH7)
#define PIN_DHT           4    // Sensore DHT11 Temperatura/Umidità
#define PIN_WATER_LEVEL  33    // Livello acqua serbatoio (ADC1_CH5)

#define PIN_RELAY_PUMP   26    // Relè 1: Mini Pompa d'acqua
#define PIN_RELAY_FAN    25    // Relè 2: Ventola di ricircolo
#define PIN_RELAY_MIST   27    // Relè 3: Nebulizzatore Mist

// OLED I2C
#define SCREEN_WIDTH    128    // Larghezza display OLED in pixel
#define SCREEN_HEIGHT    64    // Altezza display OLED in pixel
#define OLED_RESET       -1    // Pin di reset (non usato, -1)
#define OLED_I2C_ADDR  0x3C    // Indirizzo I2C standard del display SSD1306

// Sensore DHT
#define DHTTYPE       DHT11    // Modello del sensore di temperatura/umidità

// Logica Relè (Active-LOW per moduli relè 5V)
#define RELAY_ON        LOW    // Segnale LOW accende il relè
#define RELAY_OFF      HIGH    // Segnale HIGH spegne il relè

// =============================================================================
// STATI DELLA MACCHINA A STATI FINITI (FSM)
// =============================================================================
enum StatoFSM {
  STATO_INIT,            // Inizializzazione hardware e connessioni
  STATO_MONITORAGGIO,    // Stato IDLE: campionamento e attesa soglie
  STATO_IRRIGAZIONE,     // Pompa attiva per irrigazione
  STATO_VENTILAZIONE,    // Ventola attiva per raffreddamento/ricircolo
  STATO_NEBULIZZAZIONE,  // Nebulizzatore attivo per umidificazione aria
  STATO_ERRORE           // Allarme mancanza acqua nel serbatoio
};

// =============================================================================
// PARAMETRI DI TIMING E CALIBRAZIONE (COSTANTI)
// =============================================================================
extern const unsigned long INTERVALLO_LETTURA_MS;
extern const unsigned long INTERVALLO_MQTT_MS;
extern const unsigned long MAX_POMPA_RUN_MS;
extern const unsigned long COOLDOWN_POMPA_MS;

extern const float RAW_TERRENO_ASCIUTTO;
extern const float RAW_TERRENO_BAGNATO;
extern const int   ACQUA_NON_PRESENTE;
extern const int   SOGLIA_LDR_NOTTE;

// =============================================================================
// RETE E BROKER MQTT
// =============================================================================
extern const char* WIFI_SSID;
extern const char* WIFI_PASSWORD;
extern const char* MQTT_SERVER;
extern const int   MQTT_PORT;
extern const char* MQTT_CLIENT_ID;

// =============================================================================
// VARIABILI GLOBALI DI STATO DEL SISTEMA
// =============================================================================
extern StatoFSM     statoAttuale;            // Stato corrente della FSM
extern float        umiditaTerrenoPct;       // Percentuale umidità terreno (0.0% - 100.0%)
extern float        temperaturaAria;         // Temperatura ambiente (°C)
extern float        umiditaAria;             // Umidità relativa aria (%)
extern bool         isGiorno;                // true = Giorno (Luce), false = Notte (Buio)
extern bool         percentualeAcqua;        // true = Acqua presente (OK), false = Serbatoio vuoto

// Variabili per la modalità manuale ed override
extern bool         modalitaManualeAttiva;   // true = MANUALE, false = ROBOT
extern bool         comandoManualePompa;     // Comando manuale pompa
extern bool         comandoManualeVentola;   // Comando manuale ventola
extern bool         comandoManualeNebulizzatore; // Comando manuale nebulizzatore
extern bool         allarmeMancanzaAcqua;    // Flag simulazione allarme mancanza acqua
extern bool         oledOk;

// Flag di tracciamento dell'origine della transizione FSM
extern bool         irrigazioneManuale;
extern bool         ventilazioneManuale;
extern bool         nebulizzazioneManuale;

// Timer FSM
extern unsigned long tempoAvvioPompa;
extern unsigned long ultimoSpegnimentoPompa;

// =============================================================================
// 6. ISTANZE OGGETTI
// =============================================================================
extern Adafruit_SSD1306 oled;
extern DHT              dht;
extern WiFiClient       espClient;
extern PubSubClient     mqttClient;

// =============================================================================
// FUNZIONI ASTRATTE
// =============================================================================
// Modulo Sensori
void  initSensori();
float leggiUmiditaTerreno();
int   leggiADCMedia(uint8_t pin);
bool  leggiGiornoNotte();
bool  leggiStatoSerbatoioRobusto();
void  gestisciCampionamentoSensori();
void  processaComandiSeriali();


// Modulo Attuatori
void  initAttuatori();
void  fermaTuttiAttuatori();
void  impostaPompa(bool stato);
void  impostaVentola(bool stato);
void  impostaNebulizzatore(bool stato);

// Modulo FSM
void  gestisciFSM();

// Modulo Rete e MQTT
void  initWiFiAndMQTT();
void  gestisciWiFiAndMQTT();
void  gestisciTelemetriaMQTT();

// Modulo Display OLED
void  initDisplay();
void  mostraSchermataAllarmeAcquaOLED();
void  aggiornaDisplayOLED();

#endif // CONFIG_H
