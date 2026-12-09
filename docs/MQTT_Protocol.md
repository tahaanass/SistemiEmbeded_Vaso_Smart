#  Architettura di Comunicazione e Protocollo MQTT

## 1. Panoramica dell'Infrastruttura di Rete

Il **Vaso Smart Closed-Loop** utilizza lo stack **TCP/IP su Wi-Fi** e il protocollo applicativo **MQTT** (*Message Queuing Telemetry Transport*, libreria `PubSubClient`) per pubblicare la telemetria ambientale e ricevere comandi di controllo remoti in modo asincrono.

```mermaid
%%{init: {'flowchart': {'curve': 'basis', 'nodeSpacing': 40, 'rankSpacing': 65}}}%%
flowchart LR
    classDef esp fill:#1b4332,stroke:#52b788,stroke-width:2px,color:#ffffff;
    classDef broker fill:#1e3a5f,stroke:#4da6ff,stroke-width:2px,color:#ffffff;
    classDef client fill:#3c2f1b,stroke:#f6ad55,stroke-width:2px,color:#ffffff;

    ESP["<b>ESP32 Vaso Smart</b><br/>Client ID: ESP32_VasoSmart"]:::esp
    BROKER["<b>Broker MQTT</b><br/>mqtt.atrent.it : 1883"]:::broker

    subgraph CLIENTS ["Client di Monitoraggio & Controllo"]
        direction TB
        EXP["<b>MQTT Explorer</b><br/>Dashboard Grafica"]:::client
        CLI["<b>Mosquitto CLI</b><br/>mosquitto_pub / sub"]:::client
        PY["<b>Python Logger</b><br/>CSV & Grafici Matplotlib"]:::client
    end

    ESP -->|"PUBLISH (ogni 5s)<br/>Sensori, Stato FSM, LWT"| BROKER
    BROKER -->|"SUBSCRIBE (Asincrono)<br/>mode/stato, fsm/stato, luce/stato"| ESP

    BROKER <-->|"TCP 1883"| EXP
    BROKER <-->|"TCP 1883"| CLI
    BROKER -->|"Sub Telemetria"| PY

    linkStyle default stroke:#8ab4f8,stroke-width:2px;
```


### Specifiche di Connessione (`vasoSmart1.ino` / `mqtt_wifi.ino`)
* **Broker MQTT**: `mqtt.atrent.it`
* **Porta**: `1883` (TCP standard non crittografato, senza autenticazione)
* **Client ID**: `ESP32_VasoSmart`
* **QoS (Quality of Service)**: `0` (*At most once*, leggero ed efficiente per telemetria periodica)
* **KeepAlive**: `15` secondi (`mqttClient.setKeepAlive(15)`)
* **Socket Timeout**: `5` secondi (`mqttClient.setSocketTimeout(5)`)
* **Last Will and Testament (LWT)**: alla connessione il client registra come *testamento* il topic `vasosmart/status` (QoS `0`, `retain = true`, payload `"OFFLINE"`). In caso di caduta improvvisa del dispositivo, il broker pubblica automaticamente `"OFFLINE"`.

---

## 2. Albero dei Topic e Formato dei Dati

Tutte le comunicazioni sono organizzate sotto il prefisso radice `vasosmart/`.

```text
vasosmart/
├── status                  ──► [PUBLISH]   String ("ONLINE" / "OFFLINE", retained LWT)
├── terreno/umidita         ──► [PUBLISH]   Float (%) es. "42.5"
├── aria/temperatura        ──► [PUBLISH]   Float (°C) es. "25.3"
├── aria/umidita            ──► [PUBLISH]   Float (%) es. "58.0"
├── serbatoio/stato         ──► [PUBLISH]   String ("OK" / "VUOTO")
├── pompa/stato             ──► [PUBLISH]   String ("ON" / "OFF")
├── luce/stato              ◄─► [PUB / SUB] String ("GIORNO" / "NOTTE")
├── mode/stato              ◄─► [PUB / SUB] String ("ROBOT" / "MAN")
├── fsm/stato               ◄─► [PUB / SUB] String ("INIT", "MONITORAGGIO", "IRRIGAZIONE", "VENTILAZIONE", "NEBULIZZAZIONE", "ERRORE")
└── debug/
    ├── heap                ──► [PUBLISH]   Intero (byte di memoria heap libera)
    └── uptime              ──► [PUBLISH]   Intero (secondi dall'avvio)
```

### Mappatura Dettagliata dei Topic

#### A. Topic in Uscita (Publish — ogni `INTERVALLO_MQTT_MS = 5000 ms`)

| Topic MQTT | Payload / Tipo | Esempio | Note & Descrizione |
| :--- | :--- | :--- | :--- |
| `vasosmart/status` | String (`ONLINE` / `OFFLINE`) | `ONLINE` | Stato di presenza del dispositivo (*retained*, gestito con LWT) |
| `vasosmart/terreno/umidita` | Stringa float (1 decimale) | `42.5` | Umidità del terreno in % (sonda su `GPIO 36`) |
| `vasosmart/aria/temperatura` | Stringa float (1 decimale) | `25.3` | Temperatura dell'aria in °C (DHT11 su `GPIO 4`) |
| `vasosmart/aria/umidita` | Stringa float (1 decimale) | `58.0` | Umidità relativa dell'aria in % (DHT11 su `GPIO 4`) |
| `vasosmart/serbatoio/stato` | Stringa enumerata | `OK` / `VUOTO` | Stato livello acqua (`percentualeAcqua`) |
| `vasosmart/luce/stato` | Stringa enumerata | `GIORNO` / `NOTTE` | Stato circadiano corrente (`isGiorno`) |
| `vasosmart/mode/stato` | Stringa enumerata | `ROBOT` / `MAN` | Modalità operativa (automatica o manuale) |
| `vasosmart/pompa/stato` | Stringa enumerata | `ON` / `OFF` | Stato del flag `comandoManualePompa` |
| `vasosmart/fsm/stato` | Stringa stato FSM | `MONITORAGGIO` | Stato corrente (`INIT`, `MONITORAGGIO`, `IRRIGAZIONE`, `VENTILAZIONE`, `NEBULIZZAZIONE`, `ERRORE`) |
| `vasosmart/debug/heap` | Stringa intera | `215432` | Heap libera (`ESP.getFreeHeap()`) per monitoraggio stabilità memoria |
| `vasosmart/debug/uptime` | Stringa intera | `3600` | Secondi di attività dall'ultimo avvio (`millis() / 1000`) |

#### B. Topic in Ingresso (Subscribe — ricezione asincrona in `callbackMQTT()`)

| Topic MQTT | Payload Accettati | Prerequisito | Effetto nel Firmware |
| :--- | :--- | :--- | :--- |
| `vasosmart/mode/stato` | `MAN` \| `ROBOT` | Sempre attivo | `MAN`: attiva `modalitaManualeAttiva = true`.<br>`ROBOT`: ripristina il controllo automatico, azzera i comandi manuali/allarme e riporta la FSM in `STATO_MONITORAGGIO`. |
| `vasosmart/fsm/stato` | `MONITORAGGIO` \| `IRRIGAZIONE` \| `VENTILAZIONE` \| `NEBULIZZAZIONE` \| `ERRORE` | Solo se in modalità `MAN` | Forza manualmente lo stato della FSM e i rispettivi flag (`comandoManualePompa`, `comandoManualeVentola`, `comandoManualeNebulizzatore`, `allarmeMancanzaAcqua`). |
| `vasosmart/luce/stato` | `GIORNO` \| `NOTTE` | Solo se in modalità `MAN` | Forza manualmente `isGiorno` (`true` / `false`) per testare le soglie diurne/notturne. |

> **Nota implementativa sulla callback (`mqtt_wifi.ino`)**: `callbackMQTT()` copia il payload in un buffer statico `char msg[32]` senza allocazione dinamica (prevenzione della frammentazione heap); messaggi di lunghezza $\ge 32$ byte vengono ignorati. Nel sorgente è inoltre presente, commentato, un possibile topic `vasosmart/reset` per il reset degli attuatori.

---

## 3. Gestione della Modalità Offline e Tolleranza ai Guasti

L'architettura in `mqtt_wifi.ino` garantisce la **piena autonomia locale anche in assenza di rete Wi-Fi o broker MQTT**:

1. **Inizializzazione Non Bloccante (`initWiFiAndMQTT()`)**:
   * Configura server, callback, timeout socket (5 s) e keep-alive (15 s) **prima** di tentare la connessione.
   * Attende la connessione Wi-Fi per un massimo di **5 secondi** (`5000 ms`). Se la rete non è raggiungibile, stampa un avviso su Serial Monitor e avvia comunque il controllo locale della pianta.
2. **Riconnessione Asincrona (`gestisciWiFiAndMQTT()`)**:
   * **Livello Wi-Fi**: se la connessione cade, tenta `WiFi.reconnect()` al massimo una volta ogni **10 secondi** (`10000 ms`) senza bloccare il `loop()`.
   * **Livello MQTT**: se il Wi-Fi è attivo ma il client MQTT è disconnesso, `riconnettiMQTT()` applica un *throttle* di **5 secondi** (`5000 ms`) tra un tentativo e l'altro; a connessione riuscita ripubblica `vasosmart/status = "ONLINE"` (retained) e riesegue la `subscribe()` ai 3 topic di comando.

---


## 4. Alternativa Grafica: MQTT Explorer (Consigliata)

Per monitorare i grafici storici e inviare comandi senza riga di comando:
1. Scarica e avvia **MQTT Explorer**.
2. Crea una nuova connessione con **Host**: `mqtt.atrent.it` e **Port**: `1883` (nessuna credenziale richiesta).
3. Clicca su **CONNECT** ed espandi il ramo `vasosmart/` per visualizzare in tempo reale i valori dei sensori, lo stato `ONLINE`/`OFFLINE`, i grafici di temperatura/umidità e la sezione *Publish* per inviare comandi ai topic `mode/stato`, `fsm/stato` e `luce/stato`.
