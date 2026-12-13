import csv
import os
import queue
from collections import defaultdict, deque
from datetime import datetime

import pandas as pd
import matplotlib.animation as animation
import matplotlib.dates as mdates
import matplotlib.pyplot as plt
import paho.mqtt.client as mqtt

import plot_dati  # per l'esecuzione del codice plot_terreno, plot_temperatura, plot_umidita_aria

MAX_DATA = 100
# Ponti thread-safe: MQTT (thread) → matplotlib (thread principale)
msg_queue = queue.Queue()
timestamps = defaultdict(lambda: deque(maxlen=MAX_DATA))
values = defaultdict(lambda: deque(maxlen=MAX_DATA))

# =============================================================================
# CONFIGURAZIONE DEI PARAMETRI DI RETE E TOPIC
# =============================================================================
BROKER_IP = "mqtt.atrent.it"  # Indirizzo del broker MQTT
BROKER_PORT = 1883  # Porta standard MQTT non crittografata
NOME_FILE_CSV = "telemetria_vasosmart.csv"  # Nome del file di output

dati = {}  # Salvataggio ricevuti in on_message
count = 36  # Numero di dati che verrano salvati dopo aver fatto la media
mappa_Topic = {  # Gestione del topic in come lo volgio nominare il programmatore
    "vasosmart/terreno/umidita": "umidita_terreno",
    "vasosmart/aria/temperatura": "temperatura_aria",
    "vasosmart/aria/umidita": "umidita_aria",
    "vasosmart/luce/stato": "",
    "vasosmart/serbatoio/stato": ""
}
Luce_stato = "Offline"
Stato_err = "Offline"
# =============================================================================
# FIGURA CON 3 SUBPLOT
# =============================================================================
fig, axes = plt.subplots(3, 1, figsize=(10, 8))
titolo = fig.suptitle("VasoSmart – Telemetria Giornata: " + Luce_stato + " Stato Serbatoio: " + Stato_err, fontweight="bold")

# --- 0) Umidità terreno ---
ax_terr = axes[0]
(line_terr,) = ax_terr.plot([], [], color="#1f77b4", lw=2, label="Umidità Terreno (%)")
ax_terr.axhline(10, color="#d62728", ls="--", lw=1.2, label="Soglia ON (30%)")
ax_terr.axhline(5, color="#2ca02c", ls="--", lw=1.2, label="Soglia OFF (50%)")
ax_terr.axhspan(10, 5, color="#ff7f0e", alpha=0.15, label="Banda morta")
ax_terr.set_title("Umidità Terreno (SEN0193)", fontsize=10, fontweight="bold")
ax_terr.set_ylabel("%")
ax_terr.grid(True, ls=":", alpha=0.6)
ax_terr.legend(loc="upper right", fontsize=7)

# --- 1) Temperatura aria ---
ax_temp = axes[1]
(line_temp,) = ax_temp.plot([], [], color="#d62728", lw=2, label="Temp. Aria (°C)")
ax_temp.axhline(28, color="#8c1515", ls="--", lw=1.2, label="Target Ventola (28°C)")
ax_temp.set_title("Temperatura Aria (DHT11)", fontsize=10, fontweight="bold")
ax_temp.set_ylabel("°C")
ax_temp.grid(True, ls=":", alpha=0.6)
ax_temp.legend(loc="upper right", fontsize=7)

# --- 2) Umidità aria ---
ax_umid = axes[2]
(line_umid,) = ax_umid.plot([], [], color="#2ca02c", lw=2, label="Umidità Aria (%)")
ax_umid.axhline(28, color="#005a32", ls="--", lw=1.2, label="Target Nebulizzatore (60%)")
ax_umid.set_title("Umidità Aria (DHT11)", fontsize=10, fontweight="bold")
ax_umid.set_ylabel("%")
ax_umid.set_xlabel("Orario")
ax_umid.grid(True, ls=":", alpha=0.6)
ax_umid.legend(loc="upper right", fontsize=7)


plt.tight_layout()


def on_connect(client, userdata, flags, rc):
    if rc == 0:
        # Ci iscriviamo (subscribe) a ciascun topic della lista
        for topic, _ in mappa_Topic.items():
            client.subscribe(topic, qos=0)
            print(f" -> Sottoscritto al topic: {topic}")
        print("\nIn attesa dei pacchetti dall'ESP32... Premi Ctrl+C per fermare.\n")
    else:
        print(f" Connessione fallita. Codice errore di ritorno: {rc}")


def on_message(client, userdata, msg):
    global count, dati, Luce_stato, Stato_err
    list_save = list(mappa_Topic.values())[:3]
    valore_str = msg.payload.decode("utf-8").strip()
    match msg.topic :
        case "vasosmart/luce/stato":  Luce_stato = valore_str
        case "vasosmart/serbatoio/stato": Stato_err = valore_str
        case _:
            chiave = mappa_Topic[msg.topic]
            try:
                dati[chiave] = dati.get(chiave, 0.0) + float(valore_str)
            except ValueError:
                return
            count -= 1

            if count == 0:
                ora_dt = datetime.now()
                ora_attuale = datetime.now().strftime("%Y-%m-%d %H:%M:%S") 

                media_Topic = {}
                for riga in list_save :
                    media_Topic[riga] = round(dati.get(riga, 0.0) / 12, 1)
                
                with open(NOME_FILE_CSV, mode="a", newline="", encoding="utf-8") as f:
                    writer = csv.writer(f)
                    writer.writerow([
                        ora_attuale,
                        media_Topic["umidita_terreno"],
                        media_Topic["temperatura_aria"],
                        media_Topic["umidita_aria"]
                    ])

                for chiave in list_save:
                    msg_queue.put((chiave, media_Topic[chiave], ora_dt))
                
                dati.clear()
                count = 36

def update(_frame):
    global titolo, Luce_stato, Stato_err
    
    # Aggiorna il testo del titolo
    titolo.set_text("VasoSmart – Telemetria Giornata: " + Luce_stato + " Stato Serbatoio: " + Stato_err)
    
    while not msg_queue.empty():
        colonna, valore, ts = msg_queue.get_nowait()
        timestamps[colonna].append(ts)
        values[colonna].append(valore)

    line_terr.set_data(list(timestamps["umidita_terreno"]), list(values["umidita_terreno"]))
    line_temp.set_data(list(timestamps["temperatura_aria"]), list(values["temperatura_aria"]))
    line_umid.set_data(list(timestamps["umidita_aria"]), list(values["umidita_aria"]))

    for ax in axes:
        ax.relim()
        ax.autoscale_view()

    fig.canvas.draw_idle() 

    return line_terr, line_temp, line_umid



def converti_grafico():
    df = pd.read_csv(NOME_FILE_CSV)
    if df.empty:
        return None

    righe = []
    for _, row in df.iterrows():
        for topic_full, colonna in mappa_Topic.items():
            valore = row.get(colonna)
            righe.append({
                "timestamp": row["tempo"],
                "topic": topic_full,
                "valore": valore,
            })
            
    out = pd.DataFrame(righe)
    if out.empty:
        return None
        
    out["timestamp"] = pd.to_datetime(out["timestamp"])
    out["valore"] = pd.to_numeric(out["valore"], errors="coerce")
    return out.dropna(subset=["valore"])


def salva_grafici():
    df_plot = converti_grafico()
    if df_plot is not None and not df_plot.empty:
        plot_dati.plot_terreno(df_plot)
        plot_dati.plot_temperatura(df_plot)
        plot_dati.plot_umidita_aria(df_plot)
        print("Grafici salvati con successo nella cartella img/")
    else:
        print("Nessun dato disponibile per salvare i grafici.")


def backup():
    df = pd.read_csv(NOME_FILE_CSV)
    df["tempo"] = pd.to_datetime(df["tempo"])

    for _, riga in df.iterrows():
        tempo = riga["tempo"].to_pydatetime()
        for colonna in list(mappa_Topic.values())[:3]:
            try:
                valore = float(riga[colonna])
            except (TypeError, ValueError):
                continue
            msg_queue.put((colonna, valore, tempo))


if __name__ == "__main__":
    os.makedirs(plot_dati.CARTELLA_IMG, exist_ok=True)

    if not os.path.exists(NOME_FILE_CSV) or os.path.getsize(NOME_FILE_CSV) == 0:  # Controllo che il csv c'è
        with open(NOME_FILE_CSV, mode="w", newline="", encoding="utf-8") as f:  # Se non c'è l'ho creo
            csv.writer(f).writerow(["tempo", "umidita_terreno", "temperatura_aria", "umidita_aria"])
    else :
        backup()   
    # --- Client MQTT in thread separato ---
    client = mqtt.Client(client_id="App_Data_Register")
    client.on_connect = on_connect  # subscribe topic + print
    client.on_message = on_message  # CSV + coda live
    try:
        client.connect(BROKER_IP, BROKER_PORT, keepalive=60)
    except Exception :
        print("Non conesso")
    client.loop_start()

    # --- Animazione ---
    ani = animation.FuncAnimation(fig, update, interval=300, blit=False)

    try:
        plt.show()
    except KeyboardInterrupt:
        salva_grafici()
    finally:
        client.loop_stop()
        client.disconnect()
        print("MQTT disconnesso.")
        salva_grafici()