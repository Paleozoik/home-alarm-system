#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include "secrets.h"
#include "telegram_cert.h"

// Pin and threshold configuration
const int DODIR_PIN = 4;          // Capacitive touch pin used as the arm/disarm button
const int DODIR_GRANICA = 40;     // Touch threshold (untouched ~70, touched ~10)
const int LED_PIN = 2;            // On-board LED
const int DEBOUNCE_DELAY = 100;   // Touch debounce in milliseconds
const int BUZZER_PIN = 13;        // Active buzzer

// Network timeouts. The local buzzer never waits on these succeeding.
const unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000;
const unsigned long WIFI_RETRY_TIMEOUT_MS = 5000;
const unsigned long TELEGRAM_HTTP_TIMEOUT_MS = 8000;
const unsigned long ALARM_BUZZER_INTERVAL_MS = 2000;
const unsigned long TELEGRAM_MIN_INTERVAL_MS = 30000;

// Runtime state
bool dodir = false;
bool securityMode = false;
bool vrataOtvorenaNaPocetku = false;
unsigned long lastTouchMillis = 0;
unsigned long lastBuzzerMillis = 0;
unsigned long lastTelegramMillis = 0;

int vrijednost;

int prosjek_otvorenih, odstupanje_otvorenih;
int prosjek_zatvorenih, odstupanje_zatvorenih;
int dozvoljena_greska;

void zabiljezi_dodir()
{
  unsigned long currentMillis = millis();
  if (currentMillis - lastTouchMillis > DEBOUNCE_DELAY) {
    dodir = true;
    lastTouchMillis = currentMillis;
  }
}

void trepni(int broj_treptaja, int diley)
{
  for (int i = 0; i < broj_treptaja; i++)
  {
     digitalWrite(LED_PIN, HIGH);
     delay(diley);
     digitalWrite(LED_PIN, LOW);
     delay(diley);
  }
}

// Hall readings jump around, so average 10 samples to reduce noise
int ocitaj_hall_senzor()
{
  int suma = 0;
  for (int i = 0; i < 10; i++)
  {
    suma += hallRead();
  }
  return suma / 10;
}

int odredi_prosjek()
{
  int suma = 0;
  for (int i = 0; i < 100; i++)
  {
    vrijednost = hallRead();
    suma += vrijednost;
    delay(1);
  }
  return suma / 100;
}

int odredi_odstupanje(int prosjek)
{
  int max_odstupanje = 0;
  int trenutno_odstupanje;
  for (int i = 0; i < 100; i++)
  {
    vrijednost = ocitaj_hall_senzor();
    trenutno_odstupanje = abs(vrijednost - prosjek);
    if (trenutno_odstupanje > max_odstupanje)
    {
      max_odstupanje = trenutno_odstupanje;
    }
  }
  return max_odstupanje;
}

bool vrata_zatvorena()
{
  vrijednost = ocitaj_hall_senzor();
  return abs(vrijednost - prosjek_zatvorenih) < dozvoljena_greska;
}

void cekaj_dodir() {
  dodir = false;
  while (!dodir) {
    delay(1);
  }
  trepni(1, 330);
  dodir = false;
}

void izmjeri_vrijednosti_zatvorenih_vrata() {
  prosjek_zatvorenih = odredi_prosjek();
  odstupanje_zatvorenih = odredi_odstupanje(prosjek_zatvorenih);

  Serial.print("Average hall reading with the door closed: ");
  Serial.println(prosjek_zatvorenih);
  Serial.print("Deviation with the door closed: ");
  Serial.println(odstupanje_zatvorenih);
  trepni(2, 150);
}

void izmjeri_vrijednosti_otvorenih_vrata() {
  prosjek_otvorenih = odredi_prosjek();
  odstupanje_otvorenih = odredi_odstupanje(prosjek_otvorenih);

  Serial.print("Average hall reading with the door open: ");
  Serial.println(prosjek_otvorenih);
  Serial.print("Deviation with the door open: ");
  Serial.println(odstupanje_otvorenih);
  trepni(2, 150);
}

void svirajAlarm()
{
  for (int i = 0; i < 3; i++)
  {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

bool ensureWiFi(unsigned long timeoutMs)
{
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  Serial.println("Connecting to Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected, IP ");
    Serial.println(WiFi.localIP());
    return true;
  }

  Serial.println("Wi-Fi not available; continuing without it");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  return false;
}

String jsonEscape(const String& input)
{
  String out;
  out.reserve(input.length() + 8);
  for (size_t i = 0; i < input.length(); i++) {
    const char c = input[i];
    if (c == '\\' || c == '"') {
      out += '\\';
    }
    if (c == '\n') {
      out += "\\n";
    } else if (c != '\r') {
      out += c;
    }
  }
  return out;
}

// Sends a Telegram message over HTTPS. Never logs the bot token or full URL.
// Returns false on Wi-Fi or HTTP failure; the caller still has the local alarm.
bool sendTelegramAlert(const String& text)
{
  if (!ensureWiFi(WIFI_RETRY_TIMEOUT_MS)) {
    Serial.println("Telegram skipped: Wi-Fi is down");
    return false;
  }

  WiFiClientSecure client;
  client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  client.setTimeout(10);

  HTTPClient https;
  https.setTimeout(TELEGRAM_HTTP_TIMEOUT_MS);

  const String url = String("https://api.telegram.org/bot") + TELEGRAM_BOT_TOKEN + "/sendMessage";
  if (!https.begin(client, url)) {
    Serial.println("Telegram skipped: could not start HTTPS");
    return false;
  }

  https.addHeader("Content-Type", "application/json");
  const String body = String("{\"chat_id\":\"") + TELEGRAM_CHAT_ID +
                      "\",\"text\":\"" + jsonEscape(text) + "\"}";
  const int code = https.POST(body);
  https.end();

  if (code == 200) {
    Serial.println("Telegram alert sent");
    return true;
  }

  Serial.print("Telegram send failed, HTTP ");
  Serial.println(code);
  return false;
}

void alarm() {
  const unsigned long now = millis();

  // Keep the buzzer going if the door stays open, but do not retrigger every loop.
  if (lastBuzzerMillis == 0 || (now - lastBuzzerMillis) >= ALARM_BUZZER_INTERVAL_MS) {
    lastBuzzerMillis = now;
    svirajAlarm();
  }

  // Rate-limit Telegram so a stuck-open door cannot flood the chat or block the loop.
  if (lastTelegramMillis == 0 || (now - lastTelegramMillis) >= TELEGRAM_MIN_INTERVAL_MS) {
    lastTelegramMillis = now;
    sendTelegramAlert("ALARM: door opened");
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  touchAttachInterrupt(DODIR_PIN, zabiljezi_dodir, DODIR_GRANICA);
  Serial.begin(115200);

  Serial.println("Close the door and touch the button");
  Serial.println("(pin D4 is a capacitive touch input)");
  cekaj_dodir();
  izmjeri_vrijednosti_zatvorenih_vrata();

  delay(600);

  Serial.println("Open the door and touch the button");
  cekaj_dodir();
  izmjeri_vrijednosti_otvorenih_vrata();

  int ukupno_odstupanje = odstupanje_zatvorenih + odstupanje_otvorenih;
  if (abs(prosjek_otvorenih - prosjek_zatvorenih) < ukupno_odstupanje) {
    Serial.println("!!!ERROR!!!");
    Serial.println("ESP32 does not see a large enough difference between open and closed");
    while (true) {
      trepni(1, 500);
    }
  }

  Serial.println("ESP32 can tell open from closed.");
  Serial.println("Entering loop(): the LED lights when the door is treated as closed.");
  Serial.println("Touch pin D4 to arm or disarm the alarm.");

  dozvoljena_greska = abs(prosjek_otvorenih - prosjek_zatvorenih) - ukupno_odstupanje;

  // Best-effort Wi-Fi for Telegram. Calibration and the local alarm do not depend on it.
  ensureWiFi(WIFI_CONNECT_TIMEOUT_MS);
}

void loop() {
  if (dodir) {
    dodir = false;
    securityMode = !securityMode;
    if (securityMode) {
      Serial.println("Security mode ON");
      vrataOtvorenaNaPocetku = !vrata_zatvorena();
      if (vrataOtvorenaNaPocetku) {
        Serial.println("Waiting for the door to close...");
      } else {
        Serial.println("Watching the door...");
      }
    } else {
      Serial.println("Security mode OFF");
    }
  }

  if (securityMode) {
    if (vrataOtvorenaNaPocetku) {
      if (vrata_zatvorena()) {
        vrataOtvorenaNaPocetku = false;
        Serial.println("Door closed. Watching the door...");
      }
    } else {
      if (!vrata_zatvorena()) {
        Serial.println("ALARM: door opened!");
        alarm();
      }
    }
  }
}
