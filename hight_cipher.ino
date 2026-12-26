/*
 * HIGHT live web portal for the ESP32-S3.
 * Put your hotspot name and password in secrets.h, upload, then open the
 * address printed in the Serial Monitor (115200 baud).
 */
#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"
#include "bench.h"
#include "common.h"
#include "page.h"
#include "try_page.h"

static WebServer server(80);
static bool running = false;
static bool failed = false;
static int step = 0;
static bool ownNetwork = false;

#include "sensor.h"

static const char *levelName() {
#if defined(__OPTIMIZE_SIZE__)
  return "-Os";
#else
  return "-O2 or higher";
#endif
}

static void startWifi() {
  WiFi.mode(WIFI_STA);
  if (strcmp(HOTSPOT_NAME, "YOUR_HOTSPOT_NAME") != 0) {
    Serial.printf("Joining %s", HOTSPOT_NAME);
    WiFi.begin(HOTSPOT_NAME, HOTSPOT_PASSWORD);
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
      delay(500);
      Serial.print('.');
    }
    Serial.println();
  }
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(OWN_NAME, OWN_PASSWORD);
    ownNetwork = true;
  }
  WiFi.setSleep(false);
}

static void printAddress() {
  if (ownNetwork)
    Serial.printf("Join the Wi-Fi network \"%s\", then open http://%s\n", OWN_NAME,
                  WiFi.softAPIP().toString().c_str());
  else
    Serial.printf("On the same hotspot, open http://%s\n", WiFi.localIP().toString().c_str());
}

/* ---------- JSON ---------- */
static void addNumber(String &json, double value) { json += String(value, 2); }

static void sendState() {
  String j;
  j.reserve(3500);
  j += "{\"running\":";
  j += running ? "true" : "false";
  j += ",\"failed\":";
  j += failed ? "true" : "false";
  j += ",\"step\":" + String(step) + ",\"total\":" + String(TOTAL_STEPS);
  j += ",\"mhz\":" + String(getCpuFrequencyMhz());
  j += ",\"level\":\"" + String(levelName()) + "\"";

  j += ",\"vectors\":[";
  for (int v = 0; v < results.vectorsDone; v++) {
    if (v) j += ',';
    j += "{\"cipher\":" + String(VECTORS[v].cipher) +
         ",\"pass\":" + (results.vectorPass[v] ? "true" : "false") + "}";
  }
  j += "],\"rt\":[";
  for (int i = 0; i < NUM_CIPHERS; i++) {
    if (i) j += ',';
    j += "[" + String(results.rtSteps[i] * RT_CHUNK) + "," + String(results.rtFail[i]) + "]";
  }
  j += "],\"timing\":[";
  for (int c = 0; c < NUM_CIPHERS; c++) {
    if (c) j += ',';
    j += '[';
    for (int op = 0; op < 3; op++) {
      const Stat &s = results.timing[c][op];
      if (op) j += ',';
      j += "{\"n\":" + String(s.count) + ",\"mean\":";
      addNumber(j, s.count ? s.sum / s.count : 0);
      j += ",\"min\":";
      addNumber(j, s.low);
      j += ",\"max\":";
      addNumber(j, s.high);
      j += '}';
    }
    j += ']';
  }
  j += "],\"lengths\":[";
  for (int i = 0; i < NUM_LENGTHS; i++) {
    if (i) j += ',';
    j += String(LENGTHS[i]);
  }
  j += "],\"message\":[";
  for (int k = 0; k < 2; k++) {
    if (k) j += ',';
    j += '[';
    for (int l = 0; l < NUM_LENGTHS; l++) {
      if (l) j += ',';
      j += '[';
      for (int c = 0; c < NUM_CIPHERS; c++) {
        if (c) j += ',';
        addNumber(j, results.message[k][l][c]);
      }
      j += ']';
    }
    j += ']';
  }
  j += "],\"avalanche\":[";
  for (int c = 0; c < NUM_CIPHERS; c++) {
    if (c) j += ',';
    j += '[';
    for (int f = 0; f < 2; f++) {
      if (f) j += ',';
      int n = results.avaTrials[c][f];
      addNumber(j, n ? results.avaSum[c][f] / n : 0);
    }
    j += ']';
  }
  j += "],\"frequency\":[";
  for (int f = 0; f < NUM_FREQS; f++) {
    if (f) j += ',';
    j += "{\"mhz\":" + String(FREQS[f]) + ",\"cycles\":[";
    for (int c = 0; c < NUM_CIPHERS; c++) {
      if (c) j += ',';
      addNumber(j, results.freqCycles[f][c]);
    }
    j += "]}";
  }
  j += "],\"variation\":[";
  for (int c = 0; c < NUM_CIPHERS; c++) {
    if (c) j += ',';
    j += "{\"n\":" + String(results.varInputs[c]) + ",\"min\":" + String(results.varLow[c]) +
         ",\"max\":" + String(results.varHigh[c]) + "}";
  }
  j += "],\"firstUse\":[";
  for (int c = 0; c < NUM_CIPHERS; c++) {
    if (c) j += ',';
    j += "[" + String(firstUse[c][0]) + "," + String(firstUse[c][1]) + "]";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

static String toHex(const uint8_t *data, size_t len) {
  static const char digits[] = "0123456789abcdef";
  String s;
  s.reserve(len * 2);
  for (size_t i = 0; i < len; i++) {
    s += digits[data[i] >> 4];
    s += digits[data[i] & 15];
  }
  return s;
}

/* Encrypts the typed message with each cipher under a fresh random key. */
static void encryptDemo() {
  if (running) {
    server.send(409, "text/plain", "Benchmark is running. Try again when it finishes.");
    return;
  }
  String text = server.arg("text");
  if (text.length() == 0 || text.length() > 64) {
    server.send(400, "text/plain", "Enter 1 to 64 bytes of text.");
    return;
  }
  size_t len = text.length();
  uint8_t key[16], cipherText[64], back[64];
  fillRandom(key, 16); /* new key each time, so the zero counter is never reused */

  String j = "{\"key\":\"" + toHex(key, 16) + "\",\"results\":[";
  for (int c = 0; c < NUM_CIPHERS; c++) {
    uint32_t start = ESP.getCycleCount();
    CIPHERS[c].setKey(key);
    ctrCrypt(c, (const uint8_t *)text.c_str(), cipherText, len);
    uint32_t cycles = ESP.getCycleCount() - start;
    CIPHERS[c].setKey(key);
    ctrCrypt(c, cipherText, back, len);
    bool ok = memcmp(back, text.c_str(), len) == 0;
    if (c) j += ',';
    j += "{\"cipher\":\"" + toHex(cipherText, len) + "\",\"cycles\":" + String(cycles) +
         ",\"ok\":" + (ok ? "true" : "false") + "}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

static void startRun() {
  if (!running) {
    memset(&results, 0, sizeof(results));
    fillRandom(msgIn, sizeof(msgIn));
    step = 0;
    failed = false;
    running = true;
  }
  server.send(200, "text/plain", "started");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  measureFirstUse();
  sensorBegin();
  startWifi();
  /* Menu pages: Live sensor, Benchmarks, Try your own message. /sensor is the old address of the live page. */
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", SENSOR_PAGE); });
  server.on("/sensor", HTTP_GET, []() { server.send_P(200, "text/html", SENSOR_PAGE); });
  server.on("/bench", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/try", HTTP_GET, []() { server.send_P(200, "text/html", TRY_PAGE); });
  server.on("/app.css", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/css", APP_CSS);
  });
  server.on("/app.js", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "application/javascript", APP_JS);
  });
  /* Which network the board is on. Sends the kind, address and signal only, never the names or passwords. */
  server.on("/net", HTTP_GET, []() {
    String j = String("{\"own\":") + (ownNetwork ? "true" : "false") + ",\"ip\":\"" +
               (ownNetwork ? WiFi.softAPIP() : WiFi.localIP()).toString() + "\"";
    if (!ownNetwork) j += ",\"rssi\":" + String(WiFi.RSSI());
    j += "}";
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", j);
  });
  server.on("/reading", HTTP_GET, sendReading);
  server.on("/state", HTTP_GET, sendState);
  server.on("/run", HTTP_POST, startRun);
  server.on("/encrypt", HTTP_POST, encryptDemo);
  server.begin();
  printAddress();
}

void loop() {
  server.handleClient();
  if (running) {
    if (!runStep(step)) {
      failed = true;
      running = false;
    } else if (++step >= TOTAL_STEPS) {
      running = false;
    }
    delay(2); /* let other tasks run */
  } else {
    sensorUpdate();
    delay(5);
  }
  /* repeat the address now and then, in case the Serial Monitor opened late */
  static uint32_t lastPrint = 0;
  if (!running && millis() - lastPrint > 15000) {
    lastPrint = millis();
    printAddress();
  }
}
