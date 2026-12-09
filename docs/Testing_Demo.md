# Guida al Collaudo, Testing a Banco e Modalità Demo

Questo documento descrive le procedure di verifica, collaudo a banco e dimostrazione dal vivo per il **Vaso Smart Closed-Loop**, allineate all'implementazione reale di `sensori.ino`, `fsm.ino`, `display.ino`, `mqtt_wifi.ino` e `vasoSmart.ino`.

---

## Strategia di Collaudo: Modalità `ROBOT` vs `MAN`

Durante lo sviluppo e la dimostrazione all'esame è fondamentale poter testare sia il **funzionamento autonomo (*closed-loop*)** sia i **singoli attuatori e gli stati di emergenza** senza dover attendere l'asciugatura naturale del terriccio o rischiare di allagare la pianta.

Il firmware integra due modalità operative complementari:
* **Modalità Automatica (`ROBOT`)**: modalità predefinita all'avvio. La FSM legge i sensori ogni `2000 ms` (`INTERVALLO_LETTURA_MS`) e valuta autonomamente le soglie d'isteresi Giorno/Notte e i timer di sicurezza.
* **Modalità Manuale (`MAN`)**: attivabile in qualsiasi momento da **Serial Monitor** (`115200 baud`) o da **MQTT**. Sospende le transizioni automatiche e abilita il controllo diretto di pompa, ventola, ciclo giorno/notte e simulazione allarme acqua.


---

## Comandi Interattivi da Serial Monitor (`115200 baud`)

Apri il **Serial Monitor** di Arduino IDE impostando **115200 baud** e invia uno dei seguenti comandi (maiuscolo o minuscolo):

| Tasto | Prerequisito | Azione Eseguita | Reazione Attesa del Sistema |
|---|---|---|---|
| **`m` / `M`** | Sempre attivo | **Attiva Modalità Manuale (`MAN`)** | Imposta `modalitaManualeAttiva = true` e sospende le transizioni automatiche da sensore. |
| **`o` / `O`** | Sempre attivo | **Ripristina Modalità Automatica (`ROBOT`)** | Azzera tutti i comandi manuali e l'allarme simulato, riportando il controllo alla FSM automatica. |
| **`p` / `P`** | Solo in `MAN` | **Toggle Pompa** | Attiva/disattiva `comandoManualePompa` portando la FSM in `STATO_IRRIGAZIONE` (Relè Ch 1 su GPIO 26). |
| **`v` / `V`** | Solo in `MAN` | **Toggle Ventola** | Attiva/disattiva `comandoManualeVentola` portando la FSM in `STATO_VENTILAZIONE` (Relè Ch 2 su GPIO 25). |
| **`u` / `U`** | Solo in `MAN` | **Toggle Nebulizzatore** | Attiva/disattiva `comandoManualeNebulizzatore` (`STATO_NEBULIZZAZIONE`). *Nota: `PIN_RELAY_MIST` (GPIO 13) è commentato in `actuators.ino` nella configurazione a 2 relè.* |
| **`g` / `G`** | Solo in `MAN` | **Forza `GIORNO`** | Imposta `isGiorno = true` (visibile su OLED e telemetria MQTT). |
| **`n` / `N`** | Solo in `MAN` | **Forza `NOTTE`** | Imposta `isGiorno = false` (visibile su OLED e telemetria MQTT). |
| **`a` / `A`** | Solo in `MAN` | **Toggle Allarme Acqua** | Simula `allarmeMancanzaAcqua`: la FSM salta subito in `STATO_ERRORE`, ferma tutti i relè e mostra `!! ALLARME ACQUA !!` lampeggiante sull'OLED. |
| **`s` / `S`** | Sempre attivo | **STOP GENERALE** | Azzera i flag manuali e `allarmeMancanzaAcqua`, riportando la FSM in `STATO_MONITORAGGIO`. |

> **Comportamento in `STATO_ERRORE`**: finché l'allarme acqua è attivo (reale o simulato con `a`), la priorità assoluta in `gestisciFSM()` mantiene il sistema bloccato in `STATO_ERRORE`. Per uscire dall'allarme simulato, premi nuovamente **`a`**, oppure **`o`** (o **`s`**).

---

## Matrice dei Test Case (Validazione Funzionale)

| ID | Scenario di Test | Procedura / Input | Risultato Atteso |
|---|---|---|---|
| **TC-01** | **Boot & Fallback Offline** | Avvia l'ESP32 con Wi-Fi non raggiungibile. | L'OLED mostra `VASO SMART / Avvio sensori...`; dopo il timeout Wi-Fi (5 s) la seriale stampa `Modalita OFFLINE` e la FSM entra regolarmente in `STATO_MONITORAGGIO`. |
| **TC-02** | **Safety Interlock Reale (Acqua)** | Estrai il sensore livello acqua (`GPIO 33`) dal serbatoio (`analogRead <= 800`). | Passaggio immediato a `STATO_ERRORE`, tutti i relè spenti, OLED con schermata `!! ALLARME ACQUA !!` a colori invertiti ogni 500 ms. Reinserendo il sensore torna in `STATO_MONITORAGGIO`. |
| **TC-03** | **Irrigazione Auto & Timeout 4 s** | In modalità `ROBOT`, con serbatoio `OK`, lascia la sonda terreno all'aria (`0.0% < 30%`). | La FSM entra in `STATO_IRRIGAZIONE`, il relè Ch 1 (`GPIO 26`) si attiva e si spegne automaticamente allo scadere di `MAX_POMPA_RUN_MS` (`4000 ms`). |
| **TC-04** | **Cooldown Obbligatorio 60 s** | Subito dopo `TC-03`, mantieni la sonda asciutta (`0.0%`). | La pompa **non** riparte finché non sono trascorsi `60000 ms` (`COOLDOWN_POMPA_MS`) da `ultimoSpegnimentoPompa`. |
| **TC-05** | **Commutazione Giorno / Notte** | Copri la fotoresistenza LDR (`GPIO 35`) superando `SOGLIA_LDR_NOTTE` (`2500`). | Il flag `isGiorno` passa a `false`, l'OLED mostra `Mode: NOTTE [BUIO]` e si applicano le soglie notturne (`Pompa < 20%`, `Ventola > 24 °C`). |
| **TC-06** | **Override Manuale & Stop** | Invia `m`, poi `v` da Serial Monitor (o `MAN` + `VENTILAZIONE` via MQTT), poi `s` o `o`. | La ventola (`GPIO 25`) si accende su comando; con `s` o `o` si arresta immediatamente e la FSM torna in `STATO_MONITORAGGIO`. |

## Matrice dei Test Case (Validazione Funzionale)

| ID | Scenario di Test | Procedura / Input | Risultato Atteso | Evidenza (Foto / GIF / Video) |
|---|---|---|---|---|
| **TC-01** | **Boot & Fallback Offline** | Avvia l'ESP32 con Wi-Fi non raggiungibile. | L'OLED mostra `VASO SMART / Avvio sensori...`; dopo il timeout Wi-Fi (5 s) la seriale stampa `Modalita OFFLINE` e la FSM entra in `STATO_MONITORAGGIO`. | <img src="../img/tc01_boot_offline.jpg" width="220" alt="TC-01 Boot Offline" /> |
| **TC-02** | **Safety Interlock Reale (Acqua)** | Estrai il sensore livello acqua (`GPIO 33`) dal serbatoio (`analogRead <= 800`). | Passaggio immediato a `STATO_ERRORE`, tutti i relè spenti, OLED con schermata `!! ALLARME ACQUA !!` a colori invertiti ogni 500 ms. | [Video completo](../img/tc02_allarme_acqua.mp4) |
| **TC-03** | **Irrigazione Auto & Timeout 4 s** | In modalità `ROBOT`, con serbatoio `OK`, lascia la sonda terreno all'aria (`0.0% < 30%`). | La FSM entra in `STATO_IRRIGAZIONE`, il relè Ch 1 (`GPIO 26`) si attiva e si spegne automaticamente allo scadere di `MAX_POMPA_RUN_MS` (`4000 ms`). | [Video completo](../img/tc03_irrigazione_timeout.mp4) |
| **TC-04** | **Cooldown Obbligatorio 60 s** | Subito dopo `TC-03`, mantieni la sonda asciutta (`0.0%`). | La pompa **non** riparte finché non sono trascorsi `60000 ms` (`COOLDOWN_POMPA_MS`) da `ultimoSpegnimentoPompa`. | <img src="../img/tc04_cooldown_seriale.jpg" width="220" alt="TC-04 Log Cooldown" /> |
| **TC-05** | **Commutazione Giorno / Notte** | Copri la fotoresistenza LDR (`GPIO 35`) superando `SOGLIA_LDR_NOTTE` (`2500`). | Il flag `isGiorno` passa a `false`, l'OLED mostra `Mode: NOTTE [BUIO]` e si applicano le soglie notturne (`Pompa < 20%`, `Ventola > 24 °C`). | [Video completo](../img/tc05_ldr.mp4) |
| **TC-06** | **Override Manuale & Stop** | Invia `m`, poi `v` da Serial Monitor (o `MAN` + `VENTILAZIONE` via MQTT), poi `s` o `o`. | La ventola (`GPIO 25`) si accende su comando; con `s` o `o` si arresta immediatamente e la FSM torna in `STATO_MONITORAGGIO`. | [Video completo](../img/tc06_manuale_mqtt.mp4) |

---
