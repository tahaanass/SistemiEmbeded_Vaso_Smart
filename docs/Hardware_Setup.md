# Guida al Cablaggio Fisico, Mappatura GPIO e Calibrazione Sensori

Questo documento descrive nel dettaglio l'architettura hardware del **Vaso Smart Closed-Loop**, la Bill of Materials (BOM), il pinout reale dell'ESP32 allineato a `config.h`, la distribuzione dell'alimentazione, i collegamenti dei relè e le strategie di calibrazione e filtraggio dei sensori.

---

## Indice dei Contenuti
1. [Bill of Materials (BOM) Dettagliata](#1-bill-of-materials-bom-dettagliata)
2. [Architettura Meccanica, Schemi e Foto del Prototipo](#2-architettura-meccanica-schemi-e-foto-del-prototipo)
3. [Distribuzione Alimentazione e Massa Comune (Common GND)](#3-distribuzione-alimentazione-e-massa-comune-common-gnd)
4. [Mappatura GPIO e Vincolo Silicio (ADC1 vs ADC2)](#4-mappatura-gpio-e-vincolo-silicio-adc1-vs-adc2)
5. [Guida al Cablaggio Pin-to-Pin](#5-guida-al-cablaggio-pin-to-pin)
6. [Condizionamento del Segnale e Calibrazione Sensori](#6-condizionamento-del-segnale-e-calibrazione-sensori)
7. [Logica degli Attuatori, Relè e Segnalazione Allarmi](#7-logica-degli-attuatori-relè-e-segnalazione-allarmi)
8. [Checklist Pre-Accensione & Troubleshooting](#8-checklist-pre-accensione--troubleshooting)
9. [Problemi riscontrati nel motore a pompa](#9-Problemi-riscontrati-nel-motore-a-pompa)

---

## Bill of Materials (BOM) Dettagliata

| Componente | Quantità | Modello / Specifica | Tensione Operativa | Pin / Bus ESP32 | Ruolo nel Sistema | Prezzo | Link
| :--- | :---: | :--- | :--- | :--- | :--- |  :--- |  :--- |
| **Microcontrollore** | 1 | ESP32 Dev Module (WROOM-32) + Breakout a morsetti | 5V (USB/VIN) / 3.3V Logic | — | Controllore centrale, FSM e connettività Wi-Fi/MQTT | set da 18,90€ | [Aliexpress](https://it.aliexpress.com/item/1005007309610065.html?invitationCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&srcSns=sns_WhatsApp&spreadType=socialShare&social_params=61701075745&bizType=ProductDetail&spreadCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&aff_fcid=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&tt=MG&aff_fsk=_Ey21rAE&aff_platform=default&sk=_Ey21rAE&aff_trace_key=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&shareId=61701075745&businessType=ProductDetail&platform=AE&terminal_id=597e9f89b24640f5a2b4d2a18a62cce8&afSmartRedirect=y)
| **Sensore Terreno** | 1 | Sonda umidità suolo analogica (a due rebbi) | 3.3V DC | **GPIO 36** (`ADC1_CH0`) | Misura umidità volumetrica del suolo (`PIN_SOIL_ADC`) | 4,50€ | [Futura Eletronica](https://futuranet.it/prodotto/scheda-sensore-umidita-terreno/?_gl=1*6udwhc*_up*MQ..*_ga*NjEyMDQ5NjU3LjE3OTY4MTMxNzY.*_ga_1VET62CYPB*czE3OTY4MTMxNzYkbzEkZzEkdDE3OTY4MTMzMTckajYwJGwwJGgyMDczMjc4OTU3)
| **Sensore Aria e Umidità** | 1 | DHT11 | 3.3V DC | **GPIO 4** (1-Wire) | Misura temperatura e umidità relativa dell'aria | set da 18,90€ | [Aliexpress](https://it.aliexpress.com/item/1005007309610065.html?invitationCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&srcSns=sns_WhatsApp&spreadType=socialShare&social_params=61701075745&bizType=ProductDetail&spreadCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&aff_fcid=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&tt=MG&aff_fsk=_Ey21rAE&aff_platform=default&sk=_Ey21rAE&aff_trace_key=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&shareId=61701075745&businessType=ProductDetail&platform=AE&terminal_id=597e9f89b24640f5a2b4d2a18a62cce8&afSmartRedirect=y)
| **Fotosensore** | 1 | Fotoresistenza LDR (modulo / partitore $10\text{ k}\Omega$) | 3.3V DC | **GPIO 35** (`ADC1_CH7`) | Rilevamento ciclo circadiano Giorno/Notte (`PIN_LDR_ADC`) | set da 18,90€ | [Aliexpress](https://it.aliexpress.com/item/1005007309610065.html?invitationCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&srcSns=sns_WhatsApp&spreadType=socialShare&social_params=61701075745&bizType=ProductDetail&spreadCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&aff_fcid=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&tt=MG&aff_fsk=_Ey21rAE&aff_platform=default&sk=_Ey21rAE&aff_trace_key=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&shareId=61701075745&businessType=ProductDetail&platform=AE&terminal_id=597e9f89b24640f5a2b4d2a18a62cce8&afSmartRedirect=y)
| **Sensore Acqua** | 1 | Sensore livello acqua analogico a tracce | 3.3V DC | **GPIO 33** (`ADC1_CH5`) | Safety Interlock livello serbatoio (`PIN_WATER_LEVEL`) | set da 18,90€ | [Aliexpress](https://it.aliexpress.com/item/1005007309610065.html?invitationCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&srcSns=sns_WhatsApp&spreadType=socialShare&social_params=61701075745&bizType=ProductDetail&spreadCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&aff_fcid=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&tt=MG&aff_fsk=_Ey21rAE&aff_platform=default&sk=_Ey21rAE&aff_trace_key=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&shareId=61701075745&businessType=ProductDetail&platform=AE&terminal_id=597e9f89b24640f5a2b4d2a18a62cce8&afSmartRedirect=y)
| **Display OLED** | 1 | SSD1306 0.96" I2C ($128 \times 64$ px) | 3.3V DC (`0x3C`) | **GPIO 21** (SDA), **GPIO 22** (SCL) | Interfaccia locale di telemetria e schermate allarme | set da 18,90€ | [Aliexpress](https://it.aliexpress.com/item/1005007309610065.html?invitationCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&srcSns=sns_WhatsApp&spreadType=socialShare&social_params=61701075745&bizType=ProductDetail&spreadCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&aff_fcid=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&tt=MG&aff_fsk=_Ey21rAE&aff_platform=default&sk=_Ey21rAE&aff_trace_key=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&shareId=61701075745&businessType=ProductDetail&platform=AE&terminal_id=597e9f89b24640f5a2b4d2a18a62cce8&afSmartRedirect=y)
| **Modulo Relè** | 1 | Scheda 2 Canali Optoisolata (*Active-LOW*) | 5V DC (VCC) / 3.3V Logic | **GPIO 26** (IN1), **GPIO 25** (IN2) | Isolamento conduttivo diretto tra i circuiti e pilotaggio carichi di potenza | set da 18,90€ | [Aliexpress](https://it.aliexpress.com/item/1005007309610065.html?invitationCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&srcSns=sns_WhatsApp&spreadType=socialShare&social_params=61701075745&bizType=ProductDetail&spreadCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&aff_fcid=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&tt=MG&aff_fsk=_Ey21rAE&aff_platform=default&sk=_Ey21rAE&aff_trace_key=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&shareId=61701075745&businessType=ProductDetail&platform=AE&terminal_id=597e9f89b24640f5a2b4d2a18a62cce8&afSmartRedirect=y)
| **Mini Pompa** | 1 | Pompa a immersione DC 5V | 5V DC (via Relè Ch 1) | Relè 1 (`GPIO 26`, Morsetto NO) | Irrigazione a goccia dal serbatoio al vaso | 2,80 € | [Futura Eletronica](https://futuranet.it/prodotto/mini-pompa-ad-immersione-3-vdc/?_gl=1*8vkijy*_up*MQ..*_ga*MjU0NDk3ODg0LjE3OTY4MTA5ODM.*_ga_1VET62CYPB*czE3OTY4MTA5ODMkbzEkZzEkdDE3OTY4MTA5ODkkajU0JGwwJGg4MTg3NDExNDg.)
| **Ventola Aria** | 1 | Ventola DC 5V brushless | 5V DC (via Relè Ch 2) | Relè 2 (`GPIO 25`, Morsetto NO) | Ricircolo d'aria ed estrazione calore/condensa | Free da un PC | 
| **Nebulizzatore** | 1 | Mist Maker Ultrasuoni 5V | 5V DC | **GPIO 13** *(commentato in `actuators.ino`)* | Predisposto nel firmware per umidificazione atmosferica | 
| **Alimentazione Carichi** | 2 (in serie) | 2 × Portabatterie 2×AA collegati in serie (4×AA totali) | ~4.8V–6V DC | Nodo distribuzione potenza | Alimentazione dedicata per bobine relè, pompa e ventola | Free |
| **Prototipazione** | 1 | Breakout board ESP32 + mini-breadboard + cavi Dupont | — | — | Distribuzione bus 3.3V, 5V e massa comune | set da 18,90€ | [Aliexpress](https://it.aliexpress.com/item/1005007309610065.html?invitationCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&srcSns=sns_WhatsApp&spreadType=socialShare&social_params=61701075745&bizType=ProductDetail&spreadCode=dmZ2VEROc084bm5FN2lTajNyMFVDbDduN1ZkT1cyUTZTSERnNmlNNC84R2VQemFTZUJrNWVWT0s1MU1hdTAyWg&aff_fcid=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&tt=MG&aff_fsk=_Ey21rAE&aff_platform=default&sk=_Ey21rAE&aff_trace_key=4657ca7bc9fc42929c375df06a751fda-1796812737218-07045-_Ey21rAE&shareId=61701075745&businessType=ProductDetail&platform=AE&terminal_id=597e9f89b24640f5a2b4d2a18a62cce8&afSmartRedirect=y)

---

## Architettura Meccanica, Schemi e Foto del Prototipo

Per proteggere i circuiti integrati dall'umidità e dagli schizzi d'acqua, il sistema sfrutta un **contenitore trasparente a tenuta** progettato per separare fisicamente i fluidi dall'elettronica:

* **Sezione Umida (Interna)**: Ospita sul fondo la pompa sommersa e il sensore di livello dell'acqua, mantenendo visibile a colpo d'occhio la riserva idrica residua.
* **Sezione Elettronica (Esterna)**: L'ESP32 è alloggiato su una **breakout board con morsetti a vite** fissata sopra il coperchio per garantire connessioni meccanicamente sicure anche in caso di spostamenti. Le pareti laterali esterne ospitano il modulo relè optoisolato, la mini-breadboard di distribuzione segnali, il display OLED e il pacco batterie.
* **Vano Nebulizzazione (Predisposizione)**: Modulo laterale alimentato dal serbatoio principale per l'alloggiamento del disco ad ultrasuoni, sormontato dalla ventola per la diffusione del vapore.

### Riferimenti Grafici nel Repository
* **Schema Breadboard (Fritzing)**:
 ![schema fritzing](`../img/schema_fritzing.jpg`)
* **Schema Circuitale Completo**:
 ![schema circuitale](`../img/schema_circuitale.jpg`)
* **Layout Fisico e Foto del Prototipo**:
 ![prototipo circuitale](`../img/circuito.jpg`)

---

## Distribuzione Alimentazione e Massa Comune (*Common GND*)

L'azionamento di motori DC e bobine dei relè genera picchi di corrente allo spunto (*inrush current*). Alimentare questi carichi direttamente dal pin `3.3V` dell'ESP32 provocherebbe cadute di tensione (*brown-out reset*), corruzione delle letture analogiche e perdita della connessione Wi-Fi.

Per garantire la massima stabilità, l'architettura elettrica è divisa in **due domini di potenza isolati**:
```mermaid
%%{init: {'flowchart': {'curve': 'stepAfter', 'nodeSpacing': 50, 'rankSpacing': 50}}}%%
flowchart TD
    %% Stili dei nodi
    classDef source fill:#1e3a5f,stroke:#4da6ff,stroke-width:2px,color:#ffffff;
    classDef logic fill:#1b4332,stroke:#52b788,stroke-width:2px,color:#ffffff;
    classDef power fill:#5c2b29,stroke:#f28b82,stroke-width:2px,color:#ffffff;
    classDef gnd fill:#2d3139,stroke:#9aa0a6,stroke-width:2px,stroke-dasharray: 5 5,color:#ffffff;

    %% Sorgenti in alto
    USB[" Alimentatore USB<br/>(5V DC)"]:::source
    BAT[" Pacco Batterie 4×AA<br/>(+4.8V / 6V DC)"]:::source

    %% Ramo Logico a Sinistra
    subgraph LOGICA ["Sezione Logica & Controllo (3.3V)"]
        direction TB
        ESP["<b>ESP32 DevKit V1</b><br/>Regolatore Interno 3.3V"]:::logic
        SENS["<b>Rail Sensori & UI (3.3V)</b><br/>• Sonda Terreno (GPIO 36)<br/>• DHT11 (GPIO 4) & LDR (GPIO 35)<br/>• Sensore Acqua (GPIO 33)<br/>• Display OLED (I2C)"]:::logic
    end

    %% Ramo Potenza a Destra
    subgraph POTENZA ["Sezione Potenza & Attuazione"]
        direction TB
        RAIL_P["<b>Nodo Distribuzione 5V/6V</b><br/>(Mini-Breadboard Alimentazione)"]:::power
        RELE["<b>Modulo Relè & Attuatori</b><br/>• VCC Bobine Relè<br/>• Morsetti COM (Pompa & Ventola)"]:::power
    end

    %% Massa Comune in basso
    GND["<b>COMMON GND (Massa Comune)</b><br/>Riferimento Unico 0V"]:::gnd

    %% Flusso Logica
    USB -->|"5V USB"| ESP
    ESP -->|"3.3V Logica"| SENS
    SENS -.->|"GND Sensori"| GND
    ESP -.->|"GND ESP32"| GND

    %% Flusso Potenza (ordinato senza attraversamenti)
    BAT -->|"V+ / GND"| RAIL_P
    RAIL_P -->|"Alimentazione Carichi"| RELE
    RELE -.->|"GND Potenza"| GND

    %% Segnale di controllo (ponte pulito tra i due rami)
    ESP -->|"IN1 / IN2 (GPIO 26, 25)"| RELE
```

### Regole Fondamentali di Cablaggio:
1. **Bus Logica (`3.3V`)**: Alimentato dal regolatore interno dell'ESP32. Alimenta esclusivamente **Sonda Terreno**, **DHT11**, **LDR**, **Sensore Livello Acqua** e **Display OLED SSD1306**.
2. **Bus Potenza (2 × Pacchi Batterie 2×AA in serie)**: due portabatterie da 2 celle stilo AA sono collegati **in serie** (il filo positivo del primo pacco al negativo del secondo) per ottenere una sorgente equivalente **4×AA** (~6V nominali con pile alcaline da 1.5V, oppure ~4.8V con celle ricaricabili da 1.2V). Questa linea alimenta esclusivamente il nodo di distribuzione dedicato al `VCC` del modulo relè e ai morsetti **COM / NO** di pompa e ventola.
3. **Massa Comune (*Common GND*)**: Il pin `GND` dell'ESP32, il polo negativo del pacco batterie `4×AA`, il `GND` del modulo relè e tutti i `GND` dei sensori devono convergere sullo **stesso nodo di massa**, affinché i segnali di controllo a 3.3V abbiano un riferimento comune corretto.

---

## Mappatura GPIO e Vincolo Silicio (ADC1 vs ADC2)

![Pinout ESP32 DevKit V1](../img/pinout.jpeg)

### 1. Perché usiamo solo i pin ADC1 per i sensori analogici?
L'ESP32 dispone di due convertitori Analogico-Digitali interni (**ADC1** e **ADC2**), ma non sono intercambiabili quando il Wi-Fi è acceso:

* **ADC1 (`GPIO 32, 33, 34, 35, 36, 39`) — Sempre attivo:** Funziona in modo indipendente e garantisce letture stabili anche durante la trasmissione dati MQTT.
* **ADC2 (`GPIO 0, 2, 4, 12–15, 25–27`) — Bloccato dal Wi-Fi:** Condivide i circuiti interni con l'antenna radio. Leggere un sensore analogico su questi pin a Wi-Fi attivo restituisce errori o valori nulli[cite: 15].

> **Regola di cablaggio:** Tutti i sensori analogici del Vaso Smart sono collegati esclusivamente sui pin arancioni **ADC1** posizionati sul lato sinistro della scheda.

### 2. Pinout dei Sensori Analogici nel Progetto
Nel file `sensori.ino`, l'ADC è configurato a **12 bit** (valori da `0` a `4095`) con attenuazione `ADC_11db` per leggere tensioni fino a `3.3V`[cite: 15]:

| Sensore | Pin Fisico ESP32 | Canale ADC | Costante nel Codice (`config.h`) | 
| :--- | :--- | :--- | :--- | 
| **Umidità Terreno** | **GPIO 36** (`VP`) | `ADC1_CH0` | `PIN_SOIL_ADC` | 
| **Fotoresistenza LDR** | **GPIO 35** | `ADC1_CH7` | `PIN_LDR_ADC` | 
| **Livello Acqua** | **GPIO 33** | `ADC1_CH5` | `PIN_WATER_LEVEL` | 
---

## Guida al Cablaggio Pin-to-Pin

### A. Connessioni Sensori e Interfaccia Utente (Lato Logica 3.3V)

| Periferica | Pin Modulo | Pin ESP32 | Note Elettriche |
| :--- | :--- | :--- | :--- |
| **Sonda Terreno** | `VCC` / `GND` / `AO` | `3.3V` / `GND` / **GPIO 36** | Uscita analogica $0 - 3.3\text{V}$ |
| **Sensore Livello Acqua** | `+` / `-` / `S` | `3.3V` / `GND` / **GPIO 33** | Segnale analogico proporzionale all'immersione |
| **Fotoresistenza (LDR)** | `VCC` / `GND` / `AO` | `3.3V` / `GND` / **GPIO 35** | Partitore resistivo con $R = 10\text{ k}\Omega$ |
| **Sensore DHT11** | `VCC` / `GND` / `DATA` | `3.3V` / `GND` / **GPIO 4** | Bus digitale 1-Wire (con resistore pull-up integrato) |
| **Display OLED I2C** | `VCC` / `GND` / `SDA` / `SCL` | `3.3V` / `GND` / **GPIO 21** / **GPIO 22** | Indirizzo I2C standard `0x3C` |

### Schema di Cablaggio dei Relè e Carichi Induttivi

I moduli relè fungono da interruttori elettromeccanici comandati a bassa tensione: il circuito viene interrotto esclusivamente sul **ramo positivo (`+`)**, mentre il terminale negativo (`-`) di ciascun attuatore rimane collegato direttamente alla massa comune (`GND`).

```mermaid
%%{init: {'flowchart': {'curve': 'basis', 'nodeSpacing': 40, 'rankSpacing': 75}}}%%
flowchart LR
    classDef esp fill:#1b4332,stroke:#52b788,stroke-width:2px,color:#ffffff;
    classDef relay fill:#1e3a5f,stroke:#4da6ff,stroke-width:2px,color:#ffffff;
    classDef load fill:#5c2b29,stroke:#f28b82,stroke-width:2px,color:#ffffff;
    classDef pwr fill:#3c2f1b,stroke:#f6ad55,stroke-width:2px,color:#ffffff;

    subgraph SINISTRA ["1. Controllo (3.3V) & Sorgente (4×AA)"]
        direction TB
        G26["<b>GPIO 26</b><br/>Segnale Pompa"]:::esp
        G25["<b>GPIO 25</b><br/>Segnale Ventola"]:::esp
        EGND["<b>GND ESP32</b><br/>Riferimento Logica"]:::esp
        BAT_P["<b>(+) Pacco Batterie 4×AA</b><br/>Alimentazione Potenza"]:::pwr
    end

    subgraph CENTRO ["2. Modulo Relè 2-Ch (Optoisolato)"]
        direction TB
        IN1["<b>IN1</b> (Canale 1)"]:::relay
        IN2["<b>IN2</b> (Canale 2)"]:::relay
        RVCC["<b>VCC & GND</b><br/>Alimentazione Bobine"]:::relay
        CH1["<b>Morsetti Ch 1</b><br/>COM1 / NO1"]:::relay
        CH2["<b>Morsetti Ch 2</b><br/>COM2 / NO2"]:::relay
    end

    subgraph DESTRA ["3. Attuatori (Carichi 5V)"]
        direction TB
        POMPA["<b>Mini Pompa 5V</b><br/>(+) NO1 ──► (-) GND"]:::load
        VENTOLA["<b>Ventola 5V</b><br/>(+) NO2 ──► (-) GND"]:::load
    end

    %% Segnali di controllo ESP32 -> Relè
    G26 -->|"Active-LOW"| IN1
    G25 -->|"Active-LOW"| IN2
    EGND -.->|"GND Comune"| RVCC

    %% Alimentazione dal pacco batterie -> Relè
    BAT_P -->|"VCC Bobine"| RVCC
    BAT_P -->|"Ingresso COM1"| CH1
    BAT_P -->|"Ingresso COM2"| CH2

    %% Uscite commutate -> Carichi
    CH1 -->|"Uscita NO1 (+)"| POMPA
    CH2 -->|"Uscita NO2 (+)"| VENTOLA

    %% Aumenta visibilità delle linee su sfondo scuro
    linkStyle default stroke:#8ab4f8,stroke-width:2px;
```

* **Lato Controllo (`IN1` / `IN2` / `GND`):** L'ESP32 pilota gli ingressi `IN1` (`GPIO 26`) e `IN2` (`GPIO 25`) con segnali digitali a `3.3V` in logica *Active-LOW*. Il collegamento `GND ESP32` garantisce che microcontrollore e scheda relè condividano lo stesso riferimento di tensione.
* **COM (Common):** Ingresso positivo (`+`) proveniente dal pacco batterie `4×AA` (ponticellato su `COM1` e `COM2` insieme al `VCC` delle bobine), mantenendo la potenza separata dal regolatore dell'ESP32.
* **NO (Normally Open):** Uscita collegata al terminale positivo dell'attuatore (**Mini Pompa** su `NO1`, **Ventola** su `NO2`, con i rispettivi negativi chiusi verso `GND`). Rimane fisicamente aperta (circuito interrotto) finché il firmware non porta il relativo pin a `LOW` eccitando la bobina.
* **NC (Normally Closed):** Non collegato (lasciare libero per sicurezza, evitando attivazioni involontarie allo spegnimento o al riavvio della scheda).
---

## Condizionamento del Segnale e Calibrazione Sensori

### A. Sonda Umidità Terreno (`PIN_SOIL_ADC` — GPIO 36)
I convertitori ADC dei microcontrollori sono soggetti a rumore ad alta frequenza indotto dalle commutazioni radio Wi-Fi. Per ottenere una lettura stabile senza introdurre ritardi eccessivi, la funzione `leggiADCMedia()` in `sensori.ino` implementa un filtro **Trimmed Mean (Media Spuntata)**:

1. Acquisisce `CAMPIONI_MEDIA_ADC = 10` letture consecutive intervallate da `3 ms`.
2. Individua ed elimina il campione con valore **minimo** e quello con valore **massimo** (rigetto degli outlier/picchi spuri).
3. Calcola la media aritmetica sugli **8 campioni centrali**.

La conversione in percentuale applica una scalatura lineare vincolata nell'intervallo `0% – 100%` utilizzando le costanti definite in `vasoSmart1.ino` (`RAW_TERRENO_ASCIUTTO = 0.0`, `RAW_TERRENO_BAGNATO = 2000.0`):

```cpp
float pct = ((v - RAW_TERRENO_ASCIUTTO) / (RAW_TERRENO_BAGNATO - RAW_TERRENO_ASCIUTTO)) * 100.0;
return constrain(pct, 0.0f, 100.0f);
```

> **Procedura di Taratura Sul Campo**:
> 1. Apri il Serial Monitor a `115200 baud` con la sonda inserita nel terriccio completamente asciutto e annota il valore grezzo `RAW`. Imposta tale valore come `RAW_TERRENO_ASCIUTTO`.
> 2. Bagna il terriccio fino a saturazione ottimale, annota il nuovo valore grezzo e aggiornalo nella costante `RAW_TERRENO_BAGNATO`.

### B. Fotoresistenza LDR (`PIN_LDR_ADC` — GPIO 35)
La funzione `leggiGiornoNotte()` acquisisce il valore analogico sul partitore resistivo e lo confronta con la soglia `SOGLIA_LDR_NOTTE = 2500`:

```cpp
bool leggiGiornoNotte() {
  int ldrValue = analogRead(PIN_LDR_ADC);
  return (ldrValue < SOGLIA_LDR_NOTTE);
}
```
*(In base al cablaggio del partitore, una variazione di illuminazione modifica la tensione sul pin analogico determinando lo stato circadiano diurno o notturno.)*

### C. Sensore Livello Acqua (`PIN_WATER_LEVEL` — GPIO 33)
In `sensori.ino`, la funzione `leggiStatoSerbatoioRobusto()` monitora l'uscita analogica del sensore a tracce immerse nel serbatoio confrontandola con la soglia critica `ACQUA_NON_PRESENTE = 800`:

* `letturaIstantanea > 800` $\implies$ restituisce `true` (acqua presente, serbatoio **OK**).
* `letturaIstantanea <= 800` $\implies$ restituisce `false` (serbatoio **VUOTO**, innesca immediatamente `STATO_ERRORE` e disattiva tutti gli attuatori).

*(Nel sorgente `sensori.ino` è inoltre presente, commentata, una variante digitale per eventuale switch magnetico a galleggiante dotata di filtro antirimbalzo temporale `TEMPO_STABILITA_MS = 1000 ms`.)*

---

## Logica degli Attuatori, Relè e Segnalazione Allarmi

### Pilotaggio *Active-LOW* Anti-Glitch
I moduli relè optoisolati si attivano portando il pin di ingresso a livello logico basso:
* `RELAY_ON = LOW` ($0\text{V}$) $\implies$ LED di stato sul modulo acceso, contatto `COM-NO` chiuso (attuatore attivo).
* `RELAY_OFF = HIGH` ($3.3\text{V}$) $\implies$ LED spento, contatto `COM-NO` aperto (attuatore spento).

**Protezione all'Avvio (`initAttuatori()`)**: Durante il boot dell'ESP32, i pin GPIO possono trovarsi temporaneamente in stato flottante. Per evitare che la pompa scatti per una frazione di secondo all'accensione, il codice imposta preventivamente lo stato logico di spegnimento **prima** di configurare il pin come uscita:
```cpp
digitalWrite(PIN_RELE_POMPA, RELAY_OFF);
pinMode(PIN_RELE_POMPA, OUTPUT);
```

### Segnalazione Visiva d'Allarme su OLED
Il progetto privilegia una segnalazione visiva chiara ed esente da inquinamento acustico domestico (nessun buzzer esterno collegato). Quando la FSM entra in `STATO_ERRORE` per mancanza d'acqua, il modulo `display.ino` richiama `mostraSchermataAllarmeAcquaOLED()`, che visualizza un avviso ad alto contrasto (`!! ALLARME ACQUA !! — SERBATOIO VUOTO!`) fino al ripristino del livello idrico.

---

## Checklist Pre-Accensione & Troubleshooting

Prima di alimentare il circuito, verifica i seguenti punti:
- [ ] **Continuità di Massa**: Verifica con un multimetro (o visivamente) che il `GND` dell'ESP32 e il polo `-` del pacco batterie `4×AA` siano collegati insieme.
- [ ] **Isolamento dei Bus**: Assicurati che il polo `+` del pacco batterie `4×AA` **non** sia collegato al pin `3.3V` dell'ESP32 (rischio danneggiamento irreversibile del microcontrollore).
- [ ] **Sonde analogiche su ADC1**: Controlla che i cavi segnale di terreno, acqua e LDR siano attestati sui pin `36`, `33` e `35`.
- [ ] **Stato Batterie**: Verifica che le 4 batterie AA siano cariche; batterie scariche causano il mancato scatto della bobina dei relè (si sente il "click" debole ma la pompa non parte).

| Sintomo Riscontrato | Causa Probabile | Soluzione |
| :--- | :--- | :--- |
| L'ESP32 si riavvia non appena parte la pompa | Alimentazione condivisa o massa comune scollegata | Verificare che la pompa sia alimentata solo dal pacco `4×AA` e che i `GND` siano uniti |
| Lettura umidità sempre ferma a `0%` o `100%` | Cavo segnale scollegato o costanti `RAW` non tarate | Verificare il collegamento su `GPIO 36` e calibrare `RAW_TERRENO_ASCIUTTO/BAGNATO` |
| Il relè accende il LED rosso ma la pompa non gira | Pacco batterie `4×AA` scarico o cavo `COM/NO` invertito | Sostituire le 4 pile AA e verificare che il carico sia sul morsetto `NO` (*Normally Open*) |
| Display OLED nero | Indirizzo I2C errato o cavi `SDA`/`SCL` invertiti | Controllare `SDA -> GPIO 21` e `SCL -> GPIO 22` |

## Problemi riscontrati nel motore a pompa
Volevamo utilizzare un motore DC a spazzole con magneti permanenti, recuperato da una calcolatrice scrivente Casio HR-150TM, per realizzare il sistema di irrigazione. Purtroppo, a causa del poco tempo a disposizione e della mancanza degli strumenti necessari, come una stampante 3D, non siamo riusciti a portare a termine il progetto. Per questo motivo, abbiamo deciso di acquistare una mini pompa a immersione.