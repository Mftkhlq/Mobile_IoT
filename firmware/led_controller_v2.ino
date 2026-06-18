/**
 * ╔═════════════════════════════════════════════════════════════╗
 * ║         LED CONTROLLER + BLYNK + PIR + NTP + LCD            ║
 * ║                     by Ghani — ESP32                        ║
 * ╠═════════════════════════════════════════════════════════════╣
 * ║  HARDWARE:                                                  ║
 * ║    - ESP32 DevKit C V4                                      ║
 * ║    - PIR Motion Sensor (HC-SR501)  → GPIO 13                ║
 * ║    - LED Merah (+ resistor 220Ω)   → GPIO 0                 ║
 * ║    - LED Hijau (+ resistor 220Ω)   → GPIO 4                 ║
 * ║    - LED Biru  (+ resistor 220Ω)   → GPIO 2                 ║
 * ║    - LCD 1602 I2C (0x27)           → SDA=21, SCL=22         ║
 * ╠═════════════════════════════════════════════════════════════╣
 * ║  BLYNK VIRTUAL PIN:                                         ║
 * ║    V0 → Switch       : Ganti mode AUTO(0) / MANUAL(1)       ║
 * ║    V1 → Button       : Kontrol LED Merah (hanya di MANUAL)  ║
 * ║    V2 → LED widget   : Indikator PIR aktif/tidak            ║
 * ║    V3 → Labeled Value: Status LED — "LED: ON" / "LED: OFF"  ║
 * ╠═════════════════════════════════════════════════════════════╣
 * ║  STATUS DISPLAY V3:                                         ║
 * ║    LED Merah ON  → "LED: ON"                                ║
 * ║    LED Hijau ON  → "LED: OFF"                               ║
 * ║    Semua OFF     → "LED: OFF"                               ║
 * ║    Mode AUTO     → "Mode: AUTO"                             ║
 * ║    Mode MANUAL   → "Mode: MANUAL"                           ║
 * ║    Ada gerak     → "GERAK TERDETEKSI!"                      ║
 * ║    Aman          → "Aman"                                   ║
 * ╠═════════════════════════════════════════════════════════════╣
 * ║  LOGIKA MODE AUTO:                                          ║
 * ║    - LED Biru ON (indikator mode AUTO aktif)                ║
 * ║    - Ada gerak → LED Merah ON, LCD scroll                   ║
 * ║      "GERAKAN TERDETEKSI !" terus selama ada gerak          ║
 * ║    - Gerak berhenti → scroll tetap 3 detik                  ║
 * ║    - Setelah 3 detik → countdown 10 detik di LCD            ║
 * ║    - Countdown habis → LED Hijau ON, baris 2 kosong         ║
 * ║                                                             ║
 * ║  LOGIKA MODE MANUAL:                                        ║
 * ║    - LED Biru OFF                                           ║
 * ║    - Masuk MANUAL → semua LED reset OFF                     ║
 * ║    - RED ON  → Merah ON,  Hijau OFF                         ║
 * ║    - RED OFF → Merah OFF, Hijau ON                          ║
 * ║    - ALL OFF → semua LED OFF                                ║
 * ╠═════════════════════════════════════════════════════════════╣
 * ║  LCD:                                                       ║
 * ║    Baris 1 : Mode + jam 1-12 tanpa AM/PM                    ║
 * ║              contoh: "MODE: AUTO   3:45"                    ║
 * ║    Baris 2 : Kosong / GERAKAN TERDETEKSI ! (scroll) /       ║
 * ║              Tdk ada gerak 10s (countdown)                  ║
 * ╠═════════════════════════════════════════════════════════════╣
 * ║  SAPAAN:                                                    ║
 * ║    - Jika nama <= 6 karakter → teks diam                    ║
 * ║    - Jika nama > 6 karakter  → baris 1 scroll ke kiri       ║
 * ╠═════════════════════════════════════════════════════════════╣
 * ║  SERIAL COMMAND (baud 115200):                              ║
 * ║    AUTO     → Mode otomatis (PIR)                           ║
 * ║    MANUAL   → Mode manual                                   ║
 * ║    RED ON   → LED Merah ON  (MANUAL)                        ║
 * ║    RED OFF  → LED Merah OFF (MANUAL)                        ║
 * ║    ALL OFF  → Semua LED OFF (MANUAL)                        ║
 * ║    STATUS   → Cek status saat ini                           ║
 * ║    HELP     → Tampilkan daftar perintah                     ║
 * ╚═════════════════════════════════════════════════════════════╝
 */

// ─────────────────────────────────────────────────────────────────
// BLYNK CONFIG 
// ─────────────────────────────────────────────────────────────────
#define BLYNK_TEMPLATE_ID "TMPL6eiaI9i-4"
#define BLYNK_TEMPLATE_NAME "LED CONTROLLER"
#define BLYNK_AUTH_TOKEN "SiqoCuWS09o1_sDDtDauj68SG6zTqAmy"
#define BLYNK_PRINT         Serial

// ─────────────────────────────────────────────────────────────────
// LIBRARY
// ─────────────────────────────────────────────────────────────────
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ─────────────────────────────────────────────────────────────────
// PIN CONFIG
// ─────────────────────────────────────────────────────────────────
#define PIR_PIN    13
#define LED_RED     0
#define LED_YELLOW   4
#define LED_BLUE    2

// ─────────────────────────────────────────────────────────────────
// WIFI — ganti ke hotspot 2.4GHz saat pakai real device
// ─────────────────────────────────────────────────────────────────
char ssid[] = "Yunani kuno";
char pass[] = "1sampai8";

// ─────────────────────────────────────────────────────────────────
// NTP CONFIG — WIB (UTC+7)
// ─────────────────────────────────────────────────────────────────
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset = 25200;
const int   dstOffset = 0;

// ─────────────────────────────────────────────────────────────────
// SERVER CONFIG — ganti IP sesuai IP komputer XAMPP di jaringan
// ─────────────────────────────────────────────────────────────────
const char* serverURL = "http://10.225.141.38:8080/iot/api/data.php";

// ── INTERVAL kirim data ke database (ms) ──────────────────────────
const unsigned long DB_INTERVAL = 5000; // kirim tiap 5 detik
unsigned long lastDBSend = 0;

// ─────────────────────────────────────────────────────────────────
// LCD I2C
// ─────────────────────────────────────────────────────────────────
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ─────────────────────────────────────────────────────────────────
// BLYNK VIRTUAL PIN
// ─────────────────────────────────────────────────────────────────
#define VPIN_MODE     V0
#define VPIN_LED_RED  V1
#define VPIN_PIR      V2
#define VPIN_STATUS   V3

// ─────────────────────────────────────────────────────────────────
// NAMA SAPAAN — ubah sesuai keinginan
// Jika > 6 karakter, teks sapaan akan scroll otomatis
// ─────────────────────────────────────────────────────────────────
#define NAMA_SAPAAN "Semuanya"

// ─────────────────────────────────────────────────────────────────
// TIMING CONSTANTS
// ─────────────────────────────────────────────────────────────────
const unsigned long PIR_TIMEOUT     = 10000;
const unsigned long COUNTDOWN_DELAY = 3000;
const unsigned long BLYNK_INTERVAL  = 1000;
const unsigned long SCROLL_SPEED    = 300;
const unsigned long CLOCK_INTERVAL  = 30000;
const unsigned long COUNT_INTERVAL  = 1000;
const unsigned long GREET_SCROLL    = 350;
const unsigned long GREET_DURATION  = 3000;

// ─────────────────────────────────────────────────────────────────
// VARIABEL GLOBAL
// ─────────────────────────────────────────────────────────────────
int  mode          = 0;
bool ledRedState   = false;
bool ledYellowState = false;
bool ledBlueState  = false;
bool lastPIR       = false;

// State baris 2 LCD: 0=kosong, 1=scroll GERAK, 2=countdown
int lcdRow2State = 0;

bool          countdownStarted = false;
unsigned long motionStopTime   = 0;
unsigned long countdownStart   = 0;
unsigned long lastTrigger      = 0;
unsigned long lastBlynkUpdate  = 0;
unsigned long lastScrollTime   = 0;
unsigned long lastClockUpdate  = 0;
unsigned long lastCountUpdate  = 0;

// Scroll variabel (baris 2 — GERAK)
String scrollText  = "";
int    scrollPos   = 0;
bool   needsScroll = false;

// ─────────────────────────────────────────────────────────────────
// FORWARD DECLARATION
// ─────────────────────────────────────────────────────────────────
void setMode(int m);
void setLED(bool red, bool Yellow, bool blue);
void showGreeting();
void scrollRow(int row, String text, int delayMs, int durationMs);
void updateRow1();
void clearRow2();
void setScrollText(String text);
void tickScroll();
String getTime12();
String getLEDStatus();
String getPIRStatus();
String getBlynkStatus();
void handleCommand(String cmd);
void printStatus();
void printHelp();
void sendToDatabase();

// ─────────────────────────────────────────────────────────────────
// BLYNK CONNECTED — sync virtual pin saat pertama konek
// ─────────────────────────────────────────────────────────────────
BLYNK_CONNECTED() {
  Blynk.syncVirtual(VPIN_MODE);
  Blynk.syncVirtual(VPIN_LED_RED);
  Serial.println("[BLYNK] Terhubung, sync data...");
}

// ─────────────────────────────────────────────────────────────────
// BLYNK WRITE V0 — Switch Mode AUTO / MANUAL
// ─────────────────────────────────────────────────────────────────
BLYNK_WRITE(V0) {
  setMode(param.asInt());
}

// ─────────────────────────────────────────────────────────────────
// BLYNK WRITE V1 — Tombol LED Merah (hanya aktif di MANUAL)
// V3 menampilkan "LED: ON" saat Merah ON, "LED: OFF" saat Hijau ON
// ─────────────────────────────────────────────────────────────────
BLYNK_WRITE(V1) {
  if (mode == 1) {
    int val = param.asInt();
    if (val == 1) {
      setLED(true, false, false);  // Merah ON → Hijau OFF
      Blynk.virtualWrite(VPIN_STATUS, "LED: ON");
      Serial.println("[MANUAL] LED Merah ON -> LED: ON");
    } else {
      setLED(false, true, false);  // Merah OFF → Hijau ON
      Blynk.virtualWrite(VPIN_STATUS, "LED: OFF");
      Serial.println("[MANUAL] LED Merah OFF -> LED: OFF");
    }
  } else {
    Blynk.virtualWrite(VPIN_LED_RED, 0);
    Serial.println("[BLYNK] Ganti ke MANUAL dulu!");
  }
}

// ─────────────────────────────────────────────────────────────────
// SETUP
// ─────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(PIR_PIN,   INPUT);
  pinMode(LED_RED,   OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_BLUE,  OUTPUT);
  setLED(false, false, false);

  Wire.begin(21, 22);
  delay(100);
  lcd.init();
  lcd.backlight();

  // Splash awal
  lcd.setCursor(0, 0);
  lcd.print("  LED CONTROLLER");
  lcd.setCursor(0, 1);
  lcd.print("  Sistem siap...");
  delay(2000);
  lcd.clear();

  // Connecting
  lcd.setCursor(2, 0);
  lcd.print("Connecting...");
  lcd.setCursor(0, 1);
  lcd.print("Please wait...");

  // Koneksi WiFi + Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Init NTP
  configTime(gmtOffset, dstOffset, ntpServer);
  delay(1000);

  // Tampilkan sapaan
  lcd.clear();
  showGreeting();
  lcd.clear();

  setMode(0);
  Serial.println("LED Controller siap!");
  printHelp();
}

// ─────────────────────────────────────────────────────────────────
// LOOP
// ─────────────────────────────────────────────────────────────────
void loop() {
  Blynk.run();

  // Kirim data ke database tiap DB_INTERVAL
  if (millis() - lastDBSend > DB_INTERVAL) {
    lastDBSend = millis();
    sendToDatabase();
  }

  // Cek perintah Serial
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    handleCommand(cmd);
  }

  // ── Logika AUTO ────────────────────────────────────────────────
  if (mode == 0) {
    bool pir = digitalRead(PIR_PIN);

    // Ada gerakan → LED Merah nyala terus
    if (pir) {
      lastTrigger      = millis();
      countdownStarted = false;

      if (!ledRedState) {
        setLED(true, false, true); // Merah ON, Hijau OFF, Biru ON
        Serial.println("[AUTO] Gerak terdeteksi!");
        Blynk.logEvent("motion_detected", "Gerak terdeteksi!");
        Blynk.virtualWrite(VPIN_PIR, 1);
        Blynk.virtualWrite(VPIN_STATUS, "GERAK TERDETEKSI!");
      }

      if (lcdRow2State != 1) {
        lcdRow2State = 1;
        setScrollText("GERAKAN TERDETEKSI !");
      }
    }

    // Gerak baru berhenti → scroll tetap 3 detik
    if (!pir && lastPIR) {
      motionStopTime = millis();
      Blynk.virtualWrite(VPIN_PIR, 0);
      Serial.println("[AUTO] Gerak berhenti, jeda 3 detik...");
    }

    // Setelah 3 detik → mulai countdown
    if (!pir && ledRedState && !countdownStarted &&
        (millis() - motionStopTime > COUNTDOWN_DELAY)) {
      countdownStarted = true;
      countdownStart   = millis();
      lcdRow2State     = 2;
      clearRow2();
      Serial.println("[AUTO] Countdown dimulai...");
    }

    // Update countdown tiap 1 detik
    if (!pir && ledRedState && countdownStarted && lcdRow2State == 2 &&
        millis() - lastCountUpdate > COUNT_INTERVAL) {
      lastCountUpdate = millis();

      int elapsed = (int)(millis() - countdownStart);
      int sisa    = PIR_TIMEOUT - elapsed;
      if (sisa < 0) sisa = 0;
      int detik   = (sisa / 1000) + 1;

      lcd.setCursor(0, 1);
      String cdText = "Tdk ada gerak " + String(detik) + "s";
      while (cdText.length() < 16) cdText += " ";
      lcd.print(cdText.substring(0, 16));
    }

    // Countdown habis → kembali aman
    if (!pir && ledRedState && countdownStarted &&
        (millis() - countdownStart > PIR_TIMEOUT)) {
      setLED(false, true, true); // Kuning ON, Biru ON
      lcdRow2State     = 0;
      countdownStarted = false;
      clearRow2();
      Blynk.virtualWrite(VPIN_STATUS, "Aman");
      Serial.println("[AUTO] Aman -> LED Kuning ON");
    }

    lastPIR = pir;
  }

  // Scroll baris 2 saat GERAK
  if (lcdRow2State == 1 && millis() - lastScrollTime > SCROLL_SPEED) {
    lastScrollTime = millis();
    tickScroll();
  }

  // Update jam baris 1 tiap 30 detik
  if (millis() - lastClockUpdate > CLOCK_INTERVAL) {
    lastClockUpdate = millis();
    updateRow1();
  }

  // Update Blynk tiap 1 detik
  if (millis() - lastBlynkUpdate > BLYNK_INTERVAL) {
    lastBlynkUpdate = millis();
    Blynk.virtualWrite(VPIN_PIR, digitalRead(PIR_PIN));
  }
}

// ─────────────────────────────────────────────────────────────────
// SHOW GREETING — tampilkan sapaan
// Baris 1: "  Halo, [Nama]!" → scroll jika > 16 karakter
// Baris 2: "  Selamat datang" → selalu diam
// ─────────────────────────────────────────────────────────────────
void showGreeting() {
  String greet = "  Halo, " + String(NAMA_SAPAAN) + "!";
  String sub   = "  Selamat datang";

  lcd.setCursor(0, 1);
  lcd.print(sub.substring(0, 16));

  if (greet.length() <= 16) {
    String padded = greet;
    while (padded.length() < 16) padded += " ";
    lcd.setCursor(0, 0);
    lcd.print(padded.substring(0, 16));
    delay(GREET_DURATION);
  } else {
    scrollRow(0, greet, GREET_SCROLL, GREET_DURATION);
  }
}

// ─────────────────────────────────────────────────────────────────
// SCROLL ROW — scroll teks pada baris tertentu selama durationMs
// ─────────────────────────────────────────────────────────────────
void scrollRow(int row, String text, int delayMs, int durationMs) {
  String fullText = text + "     ";
  int    pos      = 0;
  unsigned long start = millis();

  while (millis() - start < (unsigned long)durationMs) {
    lcd.setCursor(0, row);
    String display = "";
    for (int i = 0; i < 16; i++) {
      int idx = (pos + i) % fullText.length();
      display += fullText[idx];
    }
    lcd.print(display);
    pos++;
    if (pos >= (int)fullText.length()) pos = 0;
    delay(delayMs);
  }
}

// ─────────────────────────────────────────────────────────────────
// SET MODE
// ─────────────────────────────────────────────────────────────────
void setMode(int m) {
  mode             = m;
  lcdRow2State     = 0;
  countdownStarted = false;

  if (mode == 0) {
    setLED(false, true, true); // Hijau ON, Biru ON (AUTO)
    updateRow1();
    clearRow2();
    Blynk.virtualWrite(VPIN_MODE, 0);
    Blynk.virtualWrite(VPIN_STATUS, "Mode: AUTO");
    Serial.println("[MODE] Beralih ke AUTO");
  } else {
    setLED(false, false, false); // semua OFF, Biru OFF (MANUAL)
    updateRow1();
    clearRow2();
    Blynk.virtualWrite(VPIN_MODE, 1);
    Blynk.virtualWrite(VPIN_LED_RED, 0);
    Blynk.virtualWrite(VPIN_STATUS, "LED: OFF");
    Serial.println("[MODE] Beralih ke MANUAL - semua LED reset OFF");
  }
}

// ─────────────────────────────────────────────────────────────────
// HANDLE SERIAL COMMAND
// ─────────────────────────────────────────────────────────────────
void handleCommand(String cmd) {
  if (cmd == "AUTO") {
    setMode(0);
  } else if (cmd == "MANUAL") {
    setMode(1);
  } else if (cmd == "RED ON" && mode == 1) {
    setLED(true, false, false);  // Merah ON → Hijau OFF
    Blynk.virtualWrite(VPIN_LED_RED, 1);
    Blynk.virtualWrite(VPIN_STATUS, "LED: ON");
    Serial.println("[MANUAL] LED Merah ON -> LED: ON");
  } else if (cmd == "RED OFF" && mode == 1) {
    setLED(false, true, false);  // Merah OFF → Hijau ON
    Blynk.virtualWrite(VPIN_LED_RED, 0);
    Blynk.virtualWrite(VPIN_STATUS, "LED: OFF");
    Serial.println("[MANUAL] LED Merah OFF -> LED: OFF");
  } else if (cmd == "ALL OFF" && mode == 1) {
    setLED(false, false, false); // semua OFF
    Blynk.virtualWrite(VPIN_LED_RED, 0);
    Blynk.virtualWrite(VPIN_STATUS, "LED: OFF");
    Serial.println("[MANUAL] Semua LED OFF -> LED: OFF");
  } else if (cmd == "STATUS") {
    printStatus();
  } else if (cmd == "HELP") {
    printHelp();
  } else if (mode != 1 && (cmd == "RED ON" || cmd == "RED OFF" || cmd == "ALL OFF")) {
    Serial.println("Perintah LED hanya aktif di MANUAL. Ketik MANUAL dulu.");
  } else {
    Serial.println("Perintah tidak dikenal. Ketik HELP.");
  }
}

// ─────────────────────────────────────────────────────────────────
// SET LED
// ─────────────────────────────────────────────────────────────────
void setLED(bool red, bool yellow, bool blue) {
  ledRedState   = red;
  ledYellowState = yellow;
  ledBlueState  = blue;
  digitalWrite(LED_RED,   red   ? HIGH : LOW);
  digitalWrite(LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(LED_BLUE,  blue  ? HIGH : LOW);
}

// ─────────────────────────────────────────────────────────────────
// GET TIME — format jam 1-12 tanpa AM/PM, contoh: 3:45
// ─────────────────────────────────────────────────────────────────
String getTime12() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "--:--";
  char buf[6];
  strftime(buf, sizeof(buf), "%I:%M", &timeinfo);
  String t = String(buf);
  if (t.charAt(0) == '0') t = t.substring(1);
  return t;
}

// ─────────────────────────────────────────────────────────────────
// UPDATE ROW 1 — mode di kiri, jam di kanan
// Contoh: "MODE: AUTO   3:45"
// ─────────────────────────────────────────────────────────────────
void updateRow1() {
  String modeText = (mode == 0) ? "MODE: AUTO" : "MODE:MANUAL";
  String jam      = getTime12();

  String row1 = modeText;
  int spaces  = 16 - modeText.length() - jam.length();
  for (int i = 0; i < spaces; i++) row1 += " ";
  row1 += jam;

  lcd.setCursor(0, 0);
  lcd.print(row1.substring(0, 16));
}

// ─────────────────────────────────────────────────────────────────
// CLEAR ROW 2 — kosongkan baris 2 LCD
// ─────────────────────────────────────────────────────────────────
void clearRow2() {
  lcd.setCursor(0, 1);
  lcd.print("                ");
}

// ─────────────────────────────────────────────────────────────────
// SET SCROLL TEXT — set teks dan reset posisi scroll (baris 2 GERAK)
// ─────────────────────────────────────────────────────────────────
void setScrollText(String text) {
  scrollText  = text + "     ";
  scrollPos   = 0;
  needsScroll = (text.length() > 16);
}

// ─────────────────────────────────────────────────────────────────
// TICK SCROLL — geser teks baris 2 satu karakter ke kiri
// ─────────────────────────────────────────────────────────────────
void tickScroll() {
  lcd.setCursor(0, 1);

  if (!needsScroll) {
    String padded = scrollText;
    while (padded.length() < 16) padded += " ";
    lcd.print(padded.substring(0, 16));
    return;
  }

  String display = "";
  for (int i = 0; i < 16; i++) {
    int idx = (scrollPos + i) % scrollText.length();
    display += scrollText[idx];
  }
  lcd.print(display);

  scrollPos++;
  if (scrollPos >= (int)scrollText.length()) scrollPos = 0;
}

// ─────────────────────────────────────────────────────────────────
// GET LED STATUS — untuk Serial Monitor
// ─────────────────────────────────────────────────────────────────
String getLEDStatus() {
  if (ledRedState && ledYellowState) return "Merah+Kuning ON";
  if (ledRedState)                  return "Merah ON";
  if (ledYellowState)                return "Kuning ON";
  return "Semua OFF";
}

// ─────────────────────────────────────────────────────────────────
// GET PIR STATUS
// ─────────────────────────────────────────────────────────────────
String getPIRStatus() {
  return digitalRead(PIR_PIN) ? "Ada Gerak" : "Aman";
}

// ─────────────────────────────────────────────────────────────────
// GET BLYNK STATUS
// ─────────────────────────────────────────────────────────────────
String getBlynkStatus() {
  return Blynk.connected() ? "OK" : "Offline";
}

// ─────────────────────────────────────────────────────────────────
// PRINT STATUS
// ─────────────────────────────────────────────────────────────────
void printStatus() {
  Serial.println("========= STATUS =========");
  Serial.print("Mode      : "); Serial.println(mode == 0 ? "AUTO" : "MANUAL");
  Serial.print("LED Merah : "); Serial.println(ledRedState   ? "ON" : "OFF");
  Serial.print("LED Kuning : "); Serial.println(ledYellowState ? "ON" : "OFF");
  Serial.print("LED Biru  : "); Serial.println(ledBlueState  ? "ON" : "OFF");
  Serial.print("PIR       : "); Serial.println(getPIRStatus());
  Serial.print("Jam       : "); Serial.println(getTime12());
  Serial.print("WiFi      : "); Serial.println(WiFi.isConnected() ? "Terhubung" : "Terputus");
  Serial.print("Blynk     : "); Serial.println(getBlynkStatus());
  Serial.println("==========================");
}

// ─────────────────────────────────────────────────────────────────
// SEND TO DATABASE — kirim data sensor & LED ke server via HTTP POST
// ─────────────────────────────────────────────────────────────────
void sendToDatabase() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(serverURL);
  http.addHeader("Content-Type", "application/json");

  // Buat JSON payload
  StaticJsonDocument<256> doc;
  doc["mode"]      = (mode == 0) ? "AUTO" : "MANUAL";
  doc["pir"]       = digitalRead(PIR_PIN) ? 1 : 0;
  doc["led_red"]   = ledRedState   ? 1 : 0;
  doc["led_yellow"] = ledYellowState ? 1 : 0;
  doc["led_blue"]  = ledBlueState  ? 1 : 0;
  doc["jam"]       = getTime12();

  String payload;
  serializeJson(doc, payload);

  int code = http.POST(payload);
  if (code == 200) {
    Serial.println("[DB] Data terkirim: " + payload);
  } else {
    Serial.println("[DB] Gagal kirim, HTTP code: " + String(code));
  }
  http.end();
}

// ─────────────────────────────────────────────────────────────────
// PRINT HELP
// ─────────────────────────────────────────────────────────────────
void printHelp() {
  Serial.println("======= LED CONTROLLER =======");
  Serial.println("  AUTO     -> Mode otomatis (PIR)");
  Serial.println("  MANUAL   -> Mode manual");
  Serial.println("  RED ON   -> LED Merah ON  *");
  Serial.println("  RED OFF  -> LED Merah OFF *");
  Serial.println("  ALL OFF  -> Semua LED OFF *");
  Serial.println("  STATUS   -> Cek status");
  Serial.println("  HELP     -> Tampilkan ini");
  Serial.println("  * Hanya aktif di mode MANUAL");
  Serial.println("==============================");
}
