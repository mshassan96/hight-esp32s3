/*
 * Live sensor demo: serves DHT11 readings plain or encrypted, for viewing in Wireshark.
 * Include from hight_cipher.ino, after bench.h, secrets.h and the server definition.
 *
 * What goes over the network for each mode (the HTTP response body):
 *   none    the reading as text
 *   hight   6-byte random nonce + HIGHT-CTR ciphertext
 * The counter block is the nonce followed by a big-endian counter starting at 0.
 */
#pragma once

#include <DHT.h>
#include "sensor_page.h"

#ifndef DEMO_KEY
#define DEMO_KEY "2b7e151628aed2a6abf7158809cf4f3c" /* 32 hex characters; override in secrets.h */
#endif

#define DHT_PIN 4

static DHT dht(DHT_PIN, DHT11);
static float temperature = NAN, humidity = NAN;
static bool sensorIsReal = false;   /* true once the DHT11 has answered at least once since boot */
static uint32_t lastGoodMs = 0;     /* when the DHT11 last gave a good reading */
static uint8_t demoKey[16];

static void sensorBegin() {
  dht.begin();
  const char *hex = DEMO_KEY;
  for (int i = 0; i < 16; i++) {
    char pair[3] = { hex[2 * i], hex[2 * i + 1], 0 };
    demoKey[i] = (uint8_t)strtoul(pair, NULL, 16);
  }
}

/* Call from loop() while no benchmark is running. */
static void sensorUpdate() {
  static uint32_t lastRead = 0;
  if (lastRead != 0 && millis() - lastRead < 2500) return;
  lastRead = millis();
  static int failsInRow = 0;
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t) && !isnan(h)) {
    if (failsInRow > 0) Serial.printf("DHT11 answering again after %d failed reads.\n", failsInRow);
    failsInRow = 0;
    temperature = t;
    humidity = h;
    sensorIsReal = true;
    lastGoodMs = millis();
  } else {
    if (++failsInRow == 1 && sensorIsReal)
      Serial.println("DHT11 read failed. Keeping the last real reading.");
    if (!sensorIsReal) {
      /* the sensor has never answered: make up a slowly changing value, and say so */
      float phase = millis() / 20000.0f;
      temperature = 25.0f + 1.5f * sinf(phase);
      humidity = 58.0f + 4.0f * cosf(phase);
    }
    /* if it answered before, keep the last real values instead of inventing new ones */
  }
}

static void sendReading() {
  server.sendHeader("Cache-Control", "no-store");
  if (running) {
    server.send(503, "text/plain", "A benchmark is running. The sensor feed resumes when it finishes.");
    return;
  }

  char text[80];
  size_t len = snprintf(text, sizeof(text), "Temperature: %.1f C   Humidity: %.0f %%%s",
                        temperature, humidity, sensorIsReal ? "" : "   (simulated)");
  String mode = server.arg("mode");
  server.sendHeader("X-Source", sensorIsReal ? "DHT11" : "simulated");
  /* seconds since the last good DHT11 reading, so the page can say when a value is old */
  server.sendHeader("X-Age", String(sensorIsReal ? (millis() - lastGoodMs) / 1000 : 0));

  if (mode == "none") {
    server.sendHeader("X-Cycles", "0");
    server.send(200, "text/plain", text);
    return;
  }

  if (mode != "hight") {
    server.send(400, "text/plain", "mode must be none or hight");
    return;
  }

  const Cipher &c = CIPHERS[0]; /* index 0 is HIGHT */
  const size_t block = c.blockBytes;
  const size_t nonceLen = 6;
  uint8_t packet[nonceLen + sizeof(text)];
  uint8_t counter[16] = { 0 }, stream[16];
  fillRandom(counter, nonceLen); /* new nonce for every reading */
  memcpy(packet, counter, nonceLen);

  uint32_t start = ESP.getCycleCount();
  c.setKey(demoKey);
  for (size_t done = 0; done < len; done += block) {
    c.encrypt(counter, stream);
    size_t n = min(block, len - done);
    for (size_t i = 0; i < n; i++) packet[nonceLen + done + i] = text[done + i] ^ stream[i];
    for (int i = block - 1; i >= (int)nonceLen; i--)
      if (++counter[i]) break;
  }
  uint32_t cycles = ESP.getCycleCount() - start;

  server.sendHeader("X-Cycles", String(cycles));
  server.send_P(200, "application/octet-stream", (const char *)packet, nonceLen + len);
}
