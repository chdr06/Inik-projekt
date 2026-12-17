/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display

  Bauteile am I2C-Bus und ihre Adressen
  BMP280   0x77   Luftdruck und Temperatur
  AHT20    0x38   Luftfeuchte und Temperatur
  Display  0x3C   OLED, 64 x 48 Pixel

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit AHTX0, Adafruit BMP280 Library
  WiFi und WebServer gehoeren zum ESP32-Boardpaket und muessen nicht
  installiert werden.

  WLAN-Name und Passwort stehen in der Datei zugangsdaten.h, nicht hier.
  Trag dort dein WLAN ein. Damit die Datei nicht in dein Repository kommt,
  traegst du zugangsdaten.h in die Datei .gitignore deines Repositorys ein.

  Aufbau nach dem EVA-Prinzip:
  messen()          Eingabe      - Werte vom Sensor holen
  zeigeAufDisplay() Ausgabe 1    - Werte auf das Display
  sendeSeite()      Ausgabe 2    - Werte als Webseite an den Browser

  Vorgegeben ist nur die Temperatur. Luftfeuchte und Luftdruck ergaenzt
  du selbst - an den drei Stellen, die mit AUFGABE markiert sind.

  Fuer die Zusatzaufgabe (Warnung per Blinken): Die RGB-LED sitzt an
  GPIO 7 und wird mit der Bibliothek Adafruit NeoPixel angesteuert -
  wie im Sketch inikBoxBlinkTaster aus Uebungszettel 05.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"
#include <Adafruit_NeoPixel.h>


U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte - noch nicht gemessen
float druck      = 0;        // Hektopascal                  - noch nicht gemessen
const int PIN_LED = 7;

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

const int TASTER_SCHWARZ = 5;   // Menue weiter
const int TASTER_ROT     = 4;   // Menue zurueck

int menuIndex   = 0;      // aktuell geoeffnetes Menue

String nachricht = "leer";    // Auf der Website eingetippte Nachricht

Adafruit_NeoPixel led(1, PIN_LED, NEO_GRB + NEO_KHZ800);

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();
  druck = bmp.readPressure() / 100.0;

  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;  
}

// ----- Ausgabe 1: Display -----
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);

  // Menue 1
  if (menuIndex == 0) {
    display.setCursor(0, 20);
    display.print(temperatur, 1);
    display.print(" C");
  }

  // Menue 2  
  if (menuIndex == 1) {
    display.setCursor(0, 20);
    display.print(feuchte, 1);
    display.print(" %");
  }
  
  // Menue 3
  if (menuIndex == 2) {
  display.setCursor(0, 20);
  display.print(druck, 1);
  display.print(" hPa");
  }

  // Menue 4
  if (menuIndex == 3) {
    display.setCursor(0, 20);
    display.print(nachricht);
  }

  // Wlan-Anzeige
  display.setFont(u8g2_font_4x6_tf);
  display.setCursor(0, 46);

  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }

  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  // seite += "<meta http-equiv='refresh' content='10'>";

  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";

  // Anzeige Messwerte
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchte: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";

  // Anzeige Nachricht
  seite += "<p>Nachricht: " + nachricht + "</p>";

  // Warnung für Luftfeuchtigkeit ausgeben
  if (feuchte < 30) {
    seite += "<p style='color:blue;'><b>Warnung: Luftfeuchtigkeit zu niedrig!</b></p>";
  }
  if (feuchte > 60) {
    seite += "<p style='color:red;'><b>Warnung: Luftfeuchtigkeit zu hoch!</b></p>";
  }

  // Menuesteuerung
  seite += "<p><a href='/weiter'>Weiter</a></p>";
  seite += "<p><a href='/start'>Start</a></p>";
  
  // Nachricht-Anzeige
  seite += "<form action='/nachricht' method='post'>";
  seite += "<input name='text'>";
  seite += "<input type='submit' value='Senden'>";
  seite += "</form>";

  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

// Menue-Steuerung ueber Webseite
void menueWeiter() {
  menuIndex = (menuIndex + 1) % 4;
  zeigeAufDisplay();
  server.sendHeader("Location", "/"); // Zurueck zur Startseite
  server.send(303);
}

void menueStart() {
  menuIndex = 0;
  zeigeAufDisplay();
  server.sendHeader("Location", "/"); // Zurueck zur Startseite
  server.send(303);
}

void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;
  zeigeAufDisplay();

  server.sendHeader("Location", "/"); // Zurueck zur Startseite
  server.send(303);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);

  display.begin();
  display.enableUTF8Print();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  //Menue
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  led.begin();
  led.setBrightness(40);
  led.clear();
  led.show();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");

  // Mit Wlan verbinden
  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);

  Serial.print("Verbinde mit ");
  Serial.println(WLAN_NAME);
  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);         // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", menueWeiter);  // Adresse "/weiter" -> Funktion menueWeiter
  server.on("/start", menueStart);    // Adresse "/start" -> Funktion menueStart
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.begin();

  messen();
  zeigeAufDisplay();
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay();
  }
  if (digitalRead(TASTER_SCHWARZ) == LOW) {   // Menue-Wechsel
    menuIndex = (menuIndex + 1) % 4;
    zeigeAufDisplay();
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    zeigeAufDisplay();
    delay(200);
  }
}
