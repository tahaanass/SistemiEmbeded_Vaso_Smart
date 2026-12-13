# Specifiche Tecniche della Macchina a Stati Finiti (FSM) e Isteresi Dinamica

Questo documento descrive l'architettura di controllo del **Vaso Smart Closed-Loop** implementata in `fsm.ino`, `config.h` e `vasoSmart.ino`: la struttura deterministica non bloccante della Macchina a Stati Finiti (`enum StatoFSM`), le priorità di transizione tra modalità automatica (`ROBOT`) e manuale (`MAN`), la matrice delle soglie d'isteresi Giorno/Notte e i meccanismi di *Safety Interlock*.

---

## Modello Teorico di Controllo (*Closed-Loop*)

Il sistema opera secondo un modello di **controllo automatico a retroazione negativa** (*closed-loop control*). Ad ogni iterazione del `loop()`, l'ESP32 confronta la misura ambientale acquisita dai sensori (*Feedback* $y(t)$) con il riferimento desiderato (*Setpoint* $r(t)$) per calcolare l'errore di controllo $e(t)$:

$$e(t) = r(t) - y(t)$$

Anziché reagire a una soglia singola (che introdurrebbe commutazioni continue causate dal rumore dell'ADC), il controllore applica una **banda d'isteresi** con soglia di attivazione ($S_{\text{ON}}$) distinta da quella di disattivazione ($S_{\text{OFF}}$).

---

## Architettura della FSM (`enum StatoFSM`)

La funzione `gestisciFSM()` in `fsm.ino` implementa una FSM deterministica e non bloccante (basata su `millis()`, senza `delay()` bloccanti) articolata in **6 stati**:

![Architettura FSM](../img/Macchina_stati_finiti.jpg)

---

## Dettaglio degli Stati e Condizioni di Transizione

| Stato (`StatoFSM`) | Descrizione Operativa | Condizioni di Ingresso / Trigger | Condizioni di Uscita |
| :--- | :--- | :--- | :--- |
| **`STATO_INIT`** | Stato iniziale durante l'avvio (`setup()`): inizializza attuatori in sicurezza, OLED I2C, sensori ADC/DHT11 e connessione Wi-Fi/MQTT. | Reset o alimentazione dell'ESP32. | Completamento di `setup()` $\rightarrow$ `STATO_MONITORAGGIO`. |
| **`STATO_MONITORAGGIO`** | Stato di riposo attivo (*Idle*). Tutti gli attuatori vengono mantenuti spenti (`false`). Valuta priorità manuali (`MAN`) o soglie automatiche (`ROBOT`). | Fine inizializzazione, fine ciclo attuazione o rientro da `STATO_ERRORE`. | • **Errore**: `!percentualeAcqua \|\| allarmeMancanzaAcqua` $\rightarrow$ `STATO_ERRORE`<br>• **Irrigazione**: Terreno $< S_{\text{ON}}$ + Acqua OK + Cooldown scaduto (o `comandoManualePompa`)<br>• **Ventilazione**: Temp. Aria $> T_{\text{ON}}$ (o `comandoManualeVentola`)<br>• **Nebulizzazione**: Umid. Aria $< H_{\text{ON}}$ (o `comandoManualeNebulizzatore`) |
| **`STATO_IRRIGAZIONE`** | Attiva il relè Ch 1 (`PIN_RELAY_PUMP`, `GPIO 26`) per azionare la mini pompa 5V. | Trigger automatico da suolo asciutto o comando manuale. | • **Automatico**: Terreno $\ge S_{\text{OFF}}$, timer $\ge 4000\text{ ms}$ (`MAX_POMPA_RUN_MS`), oppure `!percentualeAcqua`<br>• **Manuale**: `!comandoManualePompa \|\| !modalitaManualeAttiva` |
| **`STATO_VENTILAZIONE`** | Attiva il relè Ch 2 (`PIN_RELAY_FAN`, `GPIO 25`) per il ricircolo d'aria e la dissipazione termica. | Temp. aria $> T_{\text{ON}}$ o comando manuale. | • **Automatico**: Temp. aria $\le T_{\text{OFF}}$<br>• **Manuale**: `!comandoManualeVentola \|\| !modalitaManualeAttiva` |
| **`STATO_NEBULIZZAZIONE`** | Gestisce `impostaNebulizzatore(true)` (`PIN_RELAY_MIST`, `GPIO 13`, attualmente commentato in `actuators.ino`). | Umid. aria $< H_{\text{ON}}$ o comando manuale. | • **Automatico**: Umid. aria $\ge H_{\text{OFF}}$<br>• **Manuale**: `!comandoManualeNebulizzatore \|\| !modalitaManualeAttiva` |
| **`STATO_ERRORE`** | **Safety Interlock**: esegue `fermaTuttiAttuatori()` e richiama `mostraSchermataAllarmeAcquaOLED()` su display OLED. | Priorità assoluta a inizio `gestisciFSM()`: serbatoio vuoto (`!percentualeAcqua`) o simulazione allarme (`allarmeMancanzaAcqua`). | Ripristino livello acqua (`percentualeAcqua && !allarmeMancanzaAcqua`) $\rightarrow$ `STATO_MONITORAGGIO`. |

---

## Modalità Automatica (`ROBOT`) vs Manuale (`MAN`)

Il firmware distingue l'origine di ogni attivazione tramite i flag `modalitaManualeAttiva`, `irrigazioneManuale`, `ventilazioneManuale` e `nebulizzazioneManuale`:

1. **Modalità Automatica (`ROBOT`, default)**: `modalitaManualeAttiva == false`. La FSM valuta in ordine di priorità:
   1. Sicurezza serbatoio (`STATO_ERRORE`);
   2. Irrigazione (`umiditaTerrenoPct < targetPompaON` + acqua OK + cooldown trascorso);
   3. Ventilazione (`temperaturaAria > targetVentolaON`);
   4. Nebulizzazione (`umiditaAria < targetMistON`).
2. **Modalità Manuale (`MAN`)**: attivabile da Serial Monitor (`m`) o via MQTT (`vasosmart/mode/stato = "MAN"`). Sospende le transizioni automatiche basate sui sensori e abilita il controllo diretto di pompa (`p`), ventola (`v`), nebulizzatore (`u`), stato luce (`g`/`n`) e simulazione allarme acqua (`a`), oltre al cambio stato diretto via topic `vasosmart/fsm/stato`.
   * *Nota*: l'uscita da uno stato di attuazione avviene tramite la funzione di supporto `gestisci_fms_OFF()`, che spegne l'attuatore, azzera il flag manuale e, nel caso della pompa, registra `ultimoSpegnimentoPompa = millis()` per rispettare comunque il cooldown al ritorno in automatico.

---

## Isteresi Dinamica Giorno / Notte 

Le soglie di intervento sono calcolate dinamicamente in `fsm.ino` in base al flag booleano `isGiorno` (rilevato dalla fotoresistenza LDR su `GPIO 35` rispetto a `SOGLIA_LDR_NOTTE = 2500`, oppure forzato manualmente in modalità `MAN`):

| Attuatore | Variabile Controllata | Modalità | Soglia ON ($S_{\text{ON}}$) | Soglia OFF ($S_{\text{OFF}}$) | Banda Morta (Isteresi) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Mini Pompa 5V** (`GPIO 26`) | Umidità Terreno (`umiditaTerrenoPct`) | **GIORNO** (`isGiorno == true`) | **< 10.0 %** | **$\ge$ 25.0 %** | **15.0 %** |
| | | **NOTTE** (`isGiorno == false`) | **< 5.0 %** | **$\ge$ 15.0 %** | **10.0 %** |
| **Ventola 5V** (`GPIO 25`) | Temp. Aria (`temperaturaAria`) | **GIORNO** (`isGiorno == true`) | **> 32.0 °C** | **$\le$ 28.0 °C** | **4.0 °C** |
| | | **NOTTE** (`isGiorno == false`) | **> 25.0 °C** | **$\le$ 22.0 °C** | **3.0 °C** |
| **Nebulizzatore** (`GPIO 13`) | Umidità Aria (`umiditaAria`) | **GIORNO** (`isGiorno == true`) | **< 30.0 %** | **$\ge$ 40.0 %** | **10.0 %** |
| | | **NOTTE** (`isGiorno == false`) | **< 20.0 %** | **$\ge$ 30.0 %** | **10.0 %** |


### Giustificazione Ingegneristica e Agronomica
1. **Prevenzione dei Marciumi Radicali (*Soak & Dry*)**: le piante grasse richiedono che il substrato drenante asciughi quasi completamente tra un ciclo e l'altro. Le soglie di irrigazione basse (< 10% di giorno, < 5% di notte) evitano ristagni idrici pericolosi per le radici.
2. **Gestione Termica e Umidità Controllata**: le succulente tollerano temperature diurne elevate fino a ~32 °C prima di richiedere ventilazione forzata; il nebulizzatore interviene solo quando l'aria scende sotto il 30% (20% di notte) per contrastare ambienti interni troppo secchi senza creare condensa eccessiva.
3. **Protezione dei Relè (*Anti-Chattering*)**: l'ampia banda morta (10–15% sul terreno, 3–4 °C sull'aria, 10% sull'umidità) impedisce che piccole oscillazioni del segnale analogico intorno a un singolo valore facciano scattare ripetutamente i contatti meccanici dei relè.

---

## Safety Interlock e Temporizzazioni di Sicurezza

Le costanti di protezione definite in `vasoSmart.ino` garantiscono il funzionamento sicuro anche in caso di guasti ai sensori:

1. **Prevalenza Assoluta del Serbatoio (`STATO_ERRORE`)**:
   All'inizio di ogni chiamata a `gestisciFSM()`, la condizione `if (!percentualeAcqua || allarmeMancanzaAcqua)` forza l'ingresso immediato in `STATO_ERRORE` e chiama `fermaTuttiAttuatori()`, impedendo alla pompa di girare a secco.
2. **Timeout Massimo di Irrigazione (`MAX_POMPA_RUN_MS = 4000 ms`)**:
   In modalità automatica, la pompa non può restare accesa per più di **4 secondi consecutivi**, prevenendo allagamenti del vaso anche se la sonda di umidità dovesse scollegarsi o restituire sempre `0%`.
3. **Periodo di Cooldown (`COOLDOWN_POMPA_MS = 60000 ms`)**:
   Al termine di ogni irrigazione (`gestisci_fms_OFF()`), viene salvato il timestamp `ultimoSpegnimentoPompa`. La FSM blocca qualsiasi nuova attivazione automatica della pompa per almeno **60 secondi**, dando tempo all'acqua di percolare nel terriccio fino alla sonda prima della valutazione successiva.
