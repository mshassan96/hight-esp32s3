/*
 * Benchmarks cut into short steps, so the web server can answer between them
 * and the page can show results as they arrive. Include from one file only.
 */
#pragma once

#include <Arduino.h>
#include <esp_random.h>
#include "hight.h"

#define NUM_CIPHERS    1
#define RT_STEPS      20    /* 20 steps x 500 = 10,000 round trips */
#define RT_CHUNK       500
#define TIMING_RUNS    10
#define TIMED_OPS      1000
#define WARMUP_BLOCKS  50
#define NUM_LENGTHS    8
#define AVA_STEPS      10    /* 10 steps x 1000 = 10,000 trials */
#define AVA_CHUNK      1000
#define NUM_FREQS      3
#define VAR_CHUNKS     10    /* 10 steps x 100 = 1,000 random keys and blocks */
#define VAR_CHUNK      100

/* ---------- Ciphers ---------- */
struct Cipher {
  const char *name;
  int blockBytes;
  void (*setKey)(const uint8_t *key);
  void (*encrypt)(const uint8_t *in, uint8_t *out);
  void (*decrypt)(const uint8_t *in, uint8_t *out);
};

static const Cipher CIPHERS[NUM_CIPHERS] = {
  { "HIGHT", 8, hight_set_key, hight_encrypt, hight_decrypt },
};

/* ---------- Test vectors ---------- */
struct TestVector {
  int cipher;
  uint8_t key[16], plain[16], expected[16];
};

static const TestVector VECTORS[] = {
  { 0, {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff},
       {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
       {0x00,0xf4,0x18,0xae,0xd9,0x4f,0x03,0xf2} },
  { 0, {0xff,0xee,0xdd,0xcc,0xbb,0xaa,0x99,0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11,0x00},
       {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77},
       {0x23,0xce,0x9f,0x72,0xe5,0x43,0xe6,0xd8} },
  { 0, {0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f},
       {0x01,0x23,0x45,0x67,0x89,0xab,0xcd,0xef},
       {0x7a,0x6f,0xb2,0xa2,0x8d,0x23,0xf4,0x66} },
  { 0, {0x28,0xdb,0xc3,0xbc,0x49,0xff,0xd8,0x7d,0xcf,0xa5,0x09,0xb1,0x1d,0x42,0x2b,0xe7},
       {0xb4,0x1e,0x6b,0xe2,0xeb,0xa8,0x4a,0x14},
       {0xcc,0x04,0x7a,0x75,0x20,0x9c,0x1f,0xc6} },
};
#define NUM_VECTORS ((int)(sizeof(VECTORS) / sizeof(VECTORS[0])))

/* ---------- Results ---------- */
struct Stat {
  double sum, low, high;
  int count;
};

static const int LENGTHS[NUM_LENGTHS] = { 8, 16, 32, 64, 128, 256, 1024, 4096 };

struct Results {
  int vectorsDone;
  bool vectorPass[8];
  int rtSteps[NUM_CIPHERS];
  uint32_t rtFail[NUM_CIPHERS];
  Stat timing[NUM_CIPHERS][3];        /* encrypt, decrypt, key setup (cycles) */
  double message[2][NUM_LENGTHS][NUM_CIPHERS]; /* [new key][length][cipher] */
  double avaSum[NUM_CIPHERS][2];      /* [cipher][plain or key bit] */
  int avaTrials[NUM_CIPHERS][2];
  double freqCycles[NUM_FREQS][NUM_CIPHERS]; /* cycles per block at each clock */
  uint32_t varLow[NUM_CIPHERS], varHigh[NUM_CIPHERS];
  int varInputs[NUM_CIPHERS];
};

static const int FREQS[NUM_FREQS] = { 80, 160, 240 };
static uint32_t firstUse[NUM_CIPHERS][2]; /* measured once per reset */

static Results results;
static volatile uint8_t sink;
static uint8_t msgIn[4096], msgOut[4096];

#define VECTOR_STEPS 1
#define ROUND_STEPS  (NUM_CIPHERS * RT_STEPS)
#define TIMING_STEPS (NUM_CIPHERS * 3 * TIMING_RUNS)
#define MSG_STEPS    (2 * NUM_LENGTHS * NUM_CIPHERS)
#define AVAL_STEPS   (NUM_CIPHERS * 2 * AVA_STEPS) /* each cipher: plain-bit and key-bit flips */
#define FREQ_STEPS   (NUM_FREQS * NUM_CIPHERS)
#define VAR_STEPS    (NUM_CIPHERS * VAR_CHUNKS)
#define TOTAL_STEPS  (VECTOR_STEPS + ROUND_STEPS + TIMING_STEPS + MSG_STEPS + AVAL_STEPS + \
                      FREQ_STEPS + VAR_STEPS)

static void fillRandom(uint8_t *buf, int len) { esp_fill_random(buf, len); }

/* Counter mode: any message length, starting from a zero counter. */
static void ctrCrypt(int which, const uint8_t *in, uint8_t *out, size_t len) {
  const Cipher &c = CIPHERS[which];
  uint8_t counter[16] = { 0 }, stream[16];
  for (size_t done = 0; done < len; done += c.blockBytes) {
    c.encrypt(counter, stream);
    size_t n = min((size_t)c.blockBytes, len - done);
    for (size_t i = 0; i < n; i++) out[done + i] = in[done + i] ^ stream[i];
    for (int i = c.blockBytes - 1; i >= 0; i--)
      if (++counter[i]) break;
  }
}

static void vectorStep() {
  for (int v = 0; v < NUM_VECTORS; v++) {
    const TestVector &t = VECTORS[v];
    const Cipher &c = CIPHERS[t.cipher];
    uint8_t ct[16], pt[16];
    c.setKey(t.key);
    c.encrypt(t.plain, ct);
    c.decrypt(t.expected, pt);
    results.vectorPass[v] = memcmp(ct, t.expected, c.blockBytes) == 0 &&
                            memcmp(pt, t.plain, c.blockBytes) == 0;
  }
  results.vectorsDone = NUM_VECTORS;
}

static void roundTripStep(int which) {
  for (int i = 0; i < RT_CHUNK; i++) {
    uint8_t key[16], pt[16], a[16], b[16];
    fillRandom(key, 16);
    fillRandom(pt, 16);
    const Cipher &c = CIPHERS[which];
    c.setKey(key);
    c.encrypt(pt, a);
    c.decrypt(a, b);
    if (memcmp(pt, b, c.blockBytes) != 0) results.rtFail[which]++;
  }
  results.rtSteps[which]++;
}

static void timingStep(int which, int op) {
  const Cipher &c = CIPHERS[which];
  uint8_t key[16], block[16];
  fillRandom(key, 16);
  fillRandom(block, 16);
  c.setKey(key);
  for (int i = 0; i < WARMUP_BLOCKS; i++) {
    c.encrypt(block, block);
    c.decrypt(block, block);
  }

  uint32_t start = ESP.getCycleCount();
  if (op == 0) {
    for (int i = 0; i < TIMED_OPS; i++) c.encrypt(block, block);
  } else if (op == 1) {
    for (int i = 0; i < TIMED_OPS; i++) c.decrypt(block, block);
  } else {
    for (int i = 0; i < TIMED_OPS; i++) {
      key[i & 15] ^= (uint8_t)i;
      c.setKey(key);
    }
  }
  double cycles = (double)(ESP.getCycleCount() - start) / TIMED_OPS;

  if (op == 2) c.encrypt(block, block);
  sink ^= block[0];

  Stat &s = results.timing[which][op];
  if (s.count == 0 || cycles < s.low) s.low = cycles;
  if (s.count == 0 || cycles > s.high) s.high = cycles;
  s.sum += cycles;
  s.count++;
}

static void messageStep(int newKey, int length, int which) {
  size_t len = LENGTHS[length];
  uint8_t key[16];
  fillRandom(key, 16);
  CIPHERS[which].setKey(key);
  ctrCrypt(which, msgIn, msgOut, len); /* warm up */

  int messages = max(4, (int)(4096 / len));
  uint32_t start = ESP.getCycleCount();
  for (int m = 0; m < messages; m++) {
    if (newKey) CIPHERS[which].setKey(key);
    ctrCrypt(which, msgIn, msgOut, len);
  }
  results.message[newKey][length][which] = (double)(ESP.getCycleCount() - start) / messages;
  sink ^= msgOut[0];
}

static void avalancheStep(int which, int flipKey) {
  const Cipher &c = CIPHERS[which];
  int bits = c.blockBytes * 8;
  for (int n = 0; n < AVA_CHUNK; n++) {
    uint8_t key[16], in[16], a[16], b[16];
    fillRandom(key, 16);
    fillRandom(in, 16);
    c.setKey(key);
    c.encrypt(in, a);
    int bit = esp_random() % (flipKey ? 128 : bits);
    if (flipKey) {
      key[bit / 8] ^= 1 << (bit % 8);
      c.setKey(key);
    } else {
      in[bit / 8] ^= 1 << (bit % 8);
    }
    c.encrypt(in, b);
    int changed = 0;
    for (int k = 0; k < c.blockBytes; k++) changed += __builtin_popcount(a[k] ^ b[k]);
    results.avaSum[which][flipKey] += 100.0 * changed / bits;
  }
  results.avaTrials[which][flipKey] += AVA_CHUNK;
}

/* One block encryption at another clock speed. Restores the speed afterwards. */
static void frequencyStep(int freq, int which) {
  const Cipher &c = CIPHERS[which];
  uint8_t key[16], block[16];
  fillRandom(key, 16);
  fillRandom(block, 16);
  uint32_t normal = getCpuFrequencyMhz();
  setCpuFrequencyMhz(FREQS[freq]);
  c.setKey(key);
  for (int i = 0; i < WARMUP_BLOCKS; i++) c.encrypt(block, block);
  uint32_t start = ESP.getCycleCount();
  for (int i = 0; i < TIMED_OPS; i++) c.encrypt(block, block);
  uint32_t cycles = ESP.getCycleCount() - start;
  setCpuFrequencyMhz(normal);
  sink ^= block[0];
  results.freqCycles[freq][which] = (double)cycles / TIMED_OPS;
}

/* Encryption cycles for random keys and blocks, best of 64 to drop interrupts and Wi-Fi noise. */
static void variationStep(int which) {
  const Cipher &c = CIPHERS[which];
  for (int n = 0; n < VAR_CHUNK; n++) {
    uint8_t key[16], in[16], out[16];
    fillRandom(key, 16);
    fillRandom(in, 16);
    c.setKey(key);
    c.encrypt(in, out);
    uint32_t best = UINT32_MAX;
    for (int r = 0; r < 64; r++) {
      uint32_t start = ESP.getCycleCount();
      c.encrypt(in, out);
      best = min(best, (uint32_t)(ESP.getCycleCount() - start));
    }
    sink ^= out[0];
    if (results.varInputs[which] == 0 || best < results.varLow[which]) results.varLow[which] = best;
    if (best > results.varHigh[which]) results.varHigh[which] = best;
    results.varInputs[which]++;
  }
}

/* Key setup plus one block, twice. Call once, before the ciphers are used. */
static void measureFirstUse() {
  for (int i = 0; i < NUM_CIPHERS; i++) {
    uint8_t key[16] = { 3 }, block[16] = { 4 };
    for (int n = 0; n < 2; n++) {
      uint32_t start = ESP.getCycleCount();
      CIPHERS[i].setKey(key);
      CIPHERS[i].encrypt(block, block);
      firstUse[i][n] = ESP.getCycleCount() - start;
    }
    sink ^= block[0];
  }
}

/* Runs step number `step`. Returns false if a correctness check has failed. */
static bool runStep(int step) {
  if (step < VECTOR_STEPS) {
    vectorStep();
    for (int v = 0; v < NUM_VECTORS; v++)
      if (!results.vectorPass[v]) return false;
    return true;
  }
  step -= VECTOR_STEPS;
  if (step < ROUND_STEPS) {
    int which = step / RT_STEPS;
    roundTripStep(which);
    return results.rtFail[which] == 0;
  }
  step -= ROUND_STEPS;
  if (step < TIMING_STEPS) {
    int group = step / TIMING_RUNS;
    timingStep(group / 3, group % 3);
    return true;
  }
  step -= TIMING_STEPS;
  if (step < MSG_STEPS) {
    int perKeyMode = NUM_LENGTHS * NUM_CIPHERS;
    int rest = step % perKeyMode;
    messageStep(step / perKeyMode, rest / NUM_CIPHERS, rest % NUM_CIPHERS);
    return true;
  }
  step -= MSG_STEPS;
  if (step < AVAL_STEPS) {
    int group = step / AVA_STEPS;
    avalancheStep(group / 2, group % 2);
    return true;
  }
  step -= AVAL_STEPS;
  if (step < FREQ_STEPS) {
    frequencyStep(step / NUM_CIPHERS, step % NUM_CIPHERS);
    return true;
  }
  step -= FREQ_STEPS;
  variationStep(step / VAR_CHUNKS);
  return true;
}
