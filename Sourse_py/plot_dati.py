import os
import numpy as np
import matplotlib.pyplot as plt

# Cartella di output per i PNG
CARTELLA_IMG = "img"

def disegna_cambi_giorno(df, ax):
    """Disegna una linea verticale per ogni cambio di data."""
    # Estrae solo la data (senza ora) per confrontarla
    date_serie = df["timestamp"].dt.date
    
    # Trova gli indici dove la data cambia rispetto alla riga precedente
    cambi = date_serie[date_serie != date_serie.shift(1)].index
    
    for idx in cambi:
        if idx > 0: # Ignora il primo elemento (l'inizio del grafico)
            ax.axvline(x=idx, color='gray', linestyle='-.', linewidth=1.5, alpha=0.8)

def formatta_asse_x(df, ax):
    """Imposta le etichette dell'asse X (indici) con le date corrispondenti."""
    num_punti = len(df)
    if num_punti == 0:
        return

    # Scegliamo circa 8-10 etichette per non affollare l'asse
    num_etichette = min(10, num_punti)
    indici = np.linspace(0, num_punti - 1, num_etichette, dtype=int)
    
    # Estraiamo le date e le formattiamo per la visualizzazione
    date_str = df["timestamp"].iloc[indici].dt.strftime("%d/%m %H:%M")
    
    # Impostiamo i tick e le etichette sull'asse specifico (ax)
    ax.set_xticks(indici)
    ax.set_xticklabels(date_str, rotation=45, ha="right")


# =============================================================================
# 1. GRAFICO UMIDITÀ TERRENO
# =============================================================================
def plot_terreno(df):
    df_terreno = df[df["topic"] == "vasosmart/terreno/umidita"].reset_index(drop=True)
    if df_terreno.empty:
        print("Nessun dato trovato per vasosmart/terreno/umidita.")
        return

    # USIAMO SUBPLOTS per creare fig e ax
    fig, ax = plt.subplots(figsize=(9, 4.5), dpi=300)

    x_indici = range(len(df_terreno))

    ax.plot(
        x_indici,
        df_terreno["valore"],
        color="#1f77b4",
        linewidth=2,
        label="Umidita' Terreno (%)",
    )
    
    ax.axhline(y=30.0, color="#d62728", linestyle="--", linewidth=1.2, label="Soglia ON (30%)")
    ax.axhline(y=50.0, color="#2ca02c", linestyle="--", linewidth=1.2, label="Soglia OFF (50%)")
    ax.axhspan(30.0, 50.0, color="#ff7f0e", alpha=0.15, label="Banda Morta Isteresi (20%)")

    ax.set_title("Dinamica Isteresi Terreno - Sensore SEN0193", fontsize=12, fontweight="bold")
    ax.set_xlabel("Orario", fontsize=10)
    ax.set_ylabel("Umidita' (%)", fontsize=10)
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.legend(loc="upper right", fontsize=8)

    # Chiamate corrette passando df_terreno e ax
    disegna_cambi_giorno(df_terreno, ax) 
    formatta_asse_x(df_terreno, ax)

    os.makedirs(CARTELLA_IMG, exist_ok=True)
    percorso_file = os.path.join(CARTELLA_IMG, "grafico_terreno.png")
    plt.tight_layout()
    plt.savefig(percorso_file)
    plt.close()
    print(f"Salvato: {percorso_file}")


# =============================================================================
# 2. GRAFICO TEMPERATURA ARIA
# =============================================================================
def plot_temperatura(df):
    df_temp = df[df["topic"] == "vasosmart/aria/temperatura"].reset_index(drop=True)
    if df_temp.empty:
        print("Nessun dato trovato per vasosmart/aria/temperatura.")
        return

    fig, ax = plt.subplots(figsize=(9, 4.5), dpi=300)

    x_indici = range(len(df_temp))

    ax.plot(
        x_indici,
        df_temp["valore"],
        color="#d62728",
        linewidth=2,
        label="Temp. Aria (°C)",
    )
    ax.axhline(y=28.0, color="#8c1515", linestyle="--", linewidth=1.2, label="Target Attivazione Ventola (28°C)")

    ax.set_title("Temperatura Atmosferica - Sensore DHT11", fontsize=12, fontweight="bold")
    ax.set_xlabel("Orario", fontsize=10)
    ax.set_ylabel("Temperatura (°C)", fontsize=10)
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.legend(loc="upper right", fontsize=8)

    # Chiamate corrette passando df_temp e ax
    disegna_cambi_giorno(df_temp, ax) 
    formatta_asse_x(df_temp, ax)

    os.makedirs(CARTELLA_IMG, exist_ok=True)
    percorso_file = os.path.join(CARTELLA_IMG, "grafico_temperatura.png")
    plt.tight_layout()
    plt.savefig(percorso_file)
    plt.close()
    print(f"Salvato: {percorso_file}")


# =============================================================================
# 3. GRAFICO UMIDITÀ RELATIVA ARIA
# =============================================================================
def plot_umidita_aria(df):
    df_umid = df[df["topic"] == "vasosmart/aria/umidita"].reset_index(drop=True)
    if df_umid.empty:
        print("Nessun dato trovato per vasosmart/aria/umidita.")
        return

    fig, ax = plt.subplots(figsize=(9, 4.5), dpi=300)

    x_indici = range(len(df_umid))

    ax.plot(
        x_indici,
        df_umid["valore"],
        color="#2ca02c",
        linewidth=2,
        label="Umidita' Aria (%)",
    )
    ax.axhline(y=60.0, color="#005a32", linestyle="--", linewidth=1.2, label="Target Attivazione Nebulizzatore (60%)")

    ax.set_title("Umidita' Relativa Atmosferica - Sensore DHT11", fontsize=12, fontweight="bold")
    ax.set_xlabel("Orario", fontsize=10)
    ax.set_ylabel("Umidita' Relativa (%)", fontsize=10)
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.legend(loc="upper right", fontsize=8)

    # Chiamate corrette passando df_umid e ax
    disegna_cambi_giorno(df_umid, ax) 
    formatta_asse_x(df_umid, ax)

    os.makedirs(CARTELLA_IMG, exist_ok=True)
    percorso_file = os.path.join(CARTELLA_IMG, "grafico_umidita_aria.png")
    plt.tight_layout()
    plt.savefig(percorso_file)
    plt.close()
    print(f"Salvato: {percorso_file}")