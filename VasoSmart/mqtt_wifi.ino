#include "config.h"


// =============================================================================
// CALLBACK MQTT — PARSER DEI MESSAGGI IN INGRESSO
// =============================================================================
void callbackMQTT(char* topic, byte* payload, unsigned int length) {
  // Buffer locale per evitare allocazioni dinamiche della memoria
  char msg[32];
  if (length >= sizeof(msg)) {
    Serial.printf("[MQTT] Messaggio troppo lungo (%u bytes) - ignorato\n", length);
    return;
  }
  memcpy(msg, payload, length);
  msg[length] = '\0';

  Serial.printf("[MQTT] Comando ricevuto [%s]: %s\n", topic, msg);

  // --- TOGGLE MODALITÀ OPERATIVA (vasosmart/mode/stato) ---
  if (strcmp(topic, "vasosmart/mode/stato") == 0) {
    if (strcmp(msg, "MAN") == 0) {
      modalitaManualeAttiva = true;
      Serial.println("[MQTT] Modalità modificata -> MANUALE (MAN)");
    } else if (strcmp(msg, "ROBOT") == 0) {
      fermaTuttiAttuatori();
      Serial.println("[MQTT] Modalità modificata -> AUTOMATICA (ROBOT)");
    }
    statoAttuale = STATO_MONITORAGGIO;
    return;
  }

  // --- COMANDO STATI FSM IN MODALITÀ MANUALE (vasosmart/fsm/stato) ---
  if (strcmp(topic, "vasosmart/fsm/stato") == 0 && modalitaManualeAttiva == true) {
    if (strcmp(msg, "MONITORAGGIO") == 0) {
      fermaTuttiAttuatori();
      statoAttuale                = STATO_MONITORAGGIO;
      Serial.println("[MQTT CMD] Transizione forzata -> MONITORAGGIO");
    }
    else if (strcmp(msg, "IRRIGAZIONE") == 0) {
      fermaTuttiAttuatori();
      comandoManualePompa = true;
      Serial.println("[MQTT CMD] Transizione forzata -> IRRIGAZIONE");
    }
    else if (strcmp(msg, "VENTILAZIONE") == 0) {
      fermaTuttiAttuatori();
      comandoManualeVentola = true;
      Serial.println("[MQTT CMD] Transizione forzata -> VENTILAZIONE");
    }
    else if (strcmp(msg, "NEBULIZZAZIONE") == 0) {
      fermaTuttiAttuatori();
      comandoManualeNebulizzatore = true;
      Serial.println("[MQTT CMD] Transizione forzata -> NEBULIZZAZIONE");
    }
    else if (strcmp(msg, "ERRORE") == 0) {
      allarmeMancanzaAcqua = true;
      Serial.println("[MQTT CMD] Transizione forzata -> ERRORE");
    }
    return;
  }

  // --- OVERRIDE GIORNO / NOTTE IN MODALITÀ MANUALE (vasosmart/luce/stato) ---
  if (strcmp(topic, "vasosmart/luce/stato") == 0 && modalitaManualeAttiva == true) {
    if (strcmp(msg, "GIORNO") == 0) {
      isGiorno = true;
      Serial.println("[MQTT CMD] Ciclo forzato -> GIORNO");
    } else if (strcmp(msg, "NOTTE") == 0) {
      isGiorno = false;
      Serial.println("[MQTT CMD] Ciclo forzato -> NOTTE");
    }
    return;
  }
}

// =============================================================================
// INIZIALIZZAZIONE RETE WI-FI E CONFIGURAZIONE CLIENT MQTT
// =============================================================================
void initWiFiAndMQTT() {
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(callbackMQTT);
  mqttClient.setSocketTimeout(2);
  mqttClient.setKeepAlive(15);

  // RIDUCI LA POTENZA DEL WIFI (Aiuta molto con il Brownout)
  WiFi.setTxPower(WIFI_POWER_11dBm); 

  Serial.printf("[WiFi] Connessione in corso alla rete: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  // Attende fino a 10 secondi per verificare la connessione alla rete Wi-Fi.
  // Se la connessione viene stabilita, stampa l'indirizzo IP assegnato al dispositivo.
  if (WiFi.waitForConnectResult(10000) == WL_CONNECTED) {
    Serial.printf("[WiFi] Connesso con successo! IP Assegnato: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("[WiFi] Rete non disponibile. Il sistema continuerà in modalità OFFLINE.");
    // In caso contrario, segnala l'indisponibilità della rete e consente al sistema
    // di proseguire il funzionamento in modalità offline.
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Connesso con successo! IP Assegnato: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\n[WiFi] Rete non disponibile. Il sistema continuerà in modalità OFFLINE.");
  }
}

// =============================================================================
// RICONNESSIONE MQTT CON LWT (LAST WILL AND TESTAMENT) E SOTTOSCRIZIONI
// =============================================================================
static void riconnettiMQTT() {
  static unsigned long ultimoTentativo = 0;
  if (millis() - ultimoTentativo < 5000) return;
  ultimoTentativo = millis();

  Serial.printf("[MQTT] Tentativo di connessione al broker %s...", MQTT_SERVER);

  // Connessione con LWT (Last Will and Testament)
  if (mqttClient.connect(MQTT_CLIENT_ID, nullptr, nullptr, "vasosmart/status", 0, true, "OFFLINE")) {
    Serial.println(" CONNESSO!");

    // Notifica stato ONLINE retained
    mqttClient.publish("vasosmart/status", "ONLINE", true);

    // Sottoscrizione ai topic di comando in ingresso
    mqttClient.subscribe("vasosmart/mode/stato");
    mqttClient.subscribe("vasosmart/fsm/stato");
    mqttClient.subscribe("vasosmart/luce/stato");
    Serial.println("[MQTT] Sottoscrizione completata ai topic vasosmart/#");
  } else {
    Serial.printf(" FALLITA (rc=%d)\n", mqttClient.state());
  }
}

// =============================================================================
// GESTIONE NON BLOCCANTE DELLA CONNETTIVITÀ NEL LOOP
// =============================================================================
void gestisciWiFiAndMQTT() {
  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long ultimoTentativoWiFi = 0;
    if (millis() - ultimoTentativoWiFi > 10000) {
      ultimoTentativoWiFi = millis();
      Serial.println("[WiFi] Tentativo di riconnessione alla rete...");
      WiFi.reconnect();
    }
    return;
  }

  if (!mqttClient.connected()) {
    riconnettiMQTT();
  } else {
    mqttClient.loop();
  }
}


// =============================================================================
// PUBLISH TELEMETRIA AMBIENTALE E STATO FSM (OTTIMIZZATA PER LA MEMORIA)
// =============================================================================
void gestisciTelemetriaMQTT() {
  static unsigned long ultimoInvio = 0;
  unsigned long ora = millis();

  if (ora - ultimoInvio < INTERVALLO_MQTT_MS) return;
  ultimoInvio = ora;

  if (!mqttClient.connected()) return;

  char buf[32]; 

  // =========================================================================
  // SENSORI — misure ambientali e terreno
  // =========================================================================
  snprintf(buf, sizeof(buf), "%.1f", umiditaTerrenoPct);
  mqttClient.publish("vasosmart/terreno/umidita", buf);

  snprintf(buf, sizeof(buf), "%.1f", temperaturaAria);
  mqttClient.publish("vasosmart/aria/temperatura", buf);

  snprintf(buf, sizeof(buf), "%.1f", umiditaAria);
  mqttClient.publish("vasosmart/aria/umidita", buf);

  mqttClient.publish("vasosmart/luce/stato",       isGiorno ? "GIORNO" : "NOTTE");
  mqttClient.publish("vasosmart/serbatoio/stato",  percentualeAcqua ? "OK" : "VUOTO");

  // =========================================================================
  // ATTUATORI — stato fisico degli attuatori
  // =========================================================================
  mqttClient.publish("vasosmart/pompa/stato",
                     (statoAttuale == STATO_IRRIGAZIONE)    ? "ON" : "OFF");
  mqttClient.publish("vasosmart/ventola/stato",
                     (statoAttuale == STATO_VENTILAZIONE)   ? "ON" : "OFF");
  mqttClient.publish("vasosmart/nebulizzatore/stato",
                     (statoAttuale == STATO_NEBULIZZAZIONE) ? "ON" : "OFF");

  // =========================================================================
  // STATO SISTEMA — modalità e FSM
  // =========================================================================
  mqttClient.publish("vasosmart/mode/stato",
                     modalitaManualeAttiva ? "MAN" : "ROBOT");

  const char* nomeStato = "SCONOSCIUTO";
  switch (statoAttuale) {
    case STATO_INIT:           nomeStato = "INIT";           break;
    case STATO_MONITORAGGIO:   nomeStato = "MONITORAGGIO";   break;
    case STATO_IRRIGAZIONE:    nomeStato = "IRRIGAZIONE";    break;
    case STATO_VENTILAZIONE:   nomeStato = "VENTILAZIONE";   break;
    case STATO_NEBULIZZAZIONE: nomeStato = "NEBULIZZAZIONE"; break;
    case STATO_ERRORE:         nomeStato = "ERRORE";         break;
  }
  mqttClient.publish("vasosmart/fsm/stato", nomeStato);

  // =========================================================================
  // DEBUG — diagnostica memoria e uptime
  // =========================================================================
  // ESP.getFreeHeap() restituisce un uint32_t, formattato con %lu
  snprintf(buf, sizeof(buf), "%lu", (unsigned long)ESP.getFreeHeap());
  mqttClient.publish("vasosmart/debug/heap", buf);

  // millis() restituisce un unsigned long, formattato con %lu
  snprintf(buf, sizeof(buf), "%lu", millis() / 1000);
  mqttClient.publish("vasosmart/debug/uptime", buf);
}