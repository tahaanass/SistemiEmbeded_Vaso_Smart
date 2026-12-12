#include "config.h"

// =============================================================================
// INIZIALIZZAZIONE DISPLAY OLED I2C (SSD1306)
// =============================================================================
void initDisplay() {
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    Serial.println("[OLED WARNING] Display SSD1306 non trovato sul bus I2C (0x3C).");
    oledOk = false;
  } else {
    oledOk = true;
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(10, 20);
    oled.println("VASO SMART BASILICO");
    oled.setCursor(10, 40);
    oled.println("Inizializzazione...");
    oled.display();
    Serial.println("[OLED] Display SSD1306 inizializzato correttamente.");
  }
}

// =============================================================================
// SCHERMATA D'EMERGENZA ALLARME SERBATOIO VUOTO
// =============================================================================
void mostraSchermataAllarmeAcquaOLED() {
  if (!oledOk) return;
  oled.clearDisplay();

  // Cornice di allarme
  oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  oled.drawRect(2, 2, 124, 60, SSD1306_WHITE);

  // Intestazione
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(12, 6);
  oled.println("!! ALLARME ACQUA !!");

  // Icona Goccia Barrata
  oled.fillTriangle(30, 22, 22, 36, 38, 36, SSD1306_WHITE);
  oled.fillCircle(30, 36, 8, SSD1306_WHITE);
  oled.drawLine(18, 18, 42, 42, SSD1306_BLACK);
  oled.drawLine(18, 42, 42, 18, SSD1306_BLACK);

  // Testo di emergenza
  oled.setCursor(48, 20);
  oled.setTextSize(1);
  oled.println("SERBATOIO");
  oled.setCursor(54, 30);
  oled.println("VUOTO!");

  oled.setCursor(8, 46);
  oled.println(">> RIEMPIRE ACQUA <<");

  oled.display();

  // Effetto Cambio Colore Visivo: Inversione display ogni 500ms
  bool invertiColori = (millis() / 500) % 2 == 0;
  oled.invertDisplay(invertiColori);
}
// =============================================================================
// DASHBOARD DI MONITORAGGIO LOCALE OLED
// =============================================================================
void aggiornaDisplayOLED() {
  if (!oledOk) return;
  // Se la FSM è in stato d'errore, mostra la schermata d'allarme dedicata
  if (statoAttuale == STATO_ERRORE) {
    mostraSchermataAllarmeAcquaOLED();
    return;
  }

  // Ripristina l'inversione di contrasto normale
  oled.invertDisplay(false);
  oled.clearDisplay();

  // Intestazione e modalità operativa
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print("VASO SMART [");
  switch (statoAttuale) {
    case STATO_INIT:           oled.print("INIT");    break;
    case STATO_MONITORAGGIO:   oled.print("MONITOR"); break;
    case STATO_IRRIGAZIONE:    oled.print("IRRIGA");  break;
    case STATO_VENTILAZIONE:   oled.print("VENTOLA"); break;
    case STATO_NEBULIZZAZIONE: oled.print("MIST");    break;
    case STATO_ERRORE:         oled.print("ERRORE");  break;
  }
  //oled.print(modalitaManualeAttiva ? "MAN" : "AUTO");
  oled.println("]");

  // Ciclo circadiano (Giorno / Notte)
  oled.setCursor(0, 12);
  oled.print("Fase: ");
  oled.println(isGiorno ? "GIORNO [LUCE]" : "NOTTE  [BUIO]");

  // Misure ambientali
  oled.setCursor(0, 24);
  oled.print("Terreno: ");
  oled.print(umiditaTerrenoPct, 1);
  oled.println("%");

  oled.setCursor(0, 36);
  oled.print("T: ");
  oled.print(temperaturaAria, 1);
  oled.print("C | U: ");
  oled.print(umiditaAria, 0);
  oled.println("%");

  oled.setCursor(0, 48);
  oled.print("Acqua: ");
  oled.print(percentualeAcqua ? "OK" : "VUOTO");

  oled.setCursor(0, 56);
  oled.print("Modalita :")
  oled.print( modalitaManualeAttiva ? "MAN" : "ROBOT");

  oled.display();
}
