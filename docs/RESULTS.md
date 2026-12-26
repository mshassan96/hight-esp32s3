# Raw results and test data

Everything measured or observed for HIGHT on the real board (ESP32-S3-N16R8, 240 MHz, compiler setting `-Os`), kept here so the project can be understood and checked without the board or the sensor. The summaries are in `README.md` (project root) and `NOTES.md` (same folder); this file is the evidence.

Changes made to the pasted or saved text, and nothing else:
- The hotspot name is replaced by `<hotspot>` and every local network address is replaced by `x.x.x.x`.
- One or more garbled boot bytes before the first ROM boot line are removed.
- Lines from the saved serial output that belong to other tests are removed, so only the HIGHT lines are shown.
- No hotspot password ever appears in the output (the sketch does not print it).

Contents:
1. Test vectors the code is checked against
2. Earlier run, 19 December 2026 (saved state file and message CSV)
3. Latest run, 27 December 2026 (copied from the Benchmarks page)
4. Request latency and sensor packet cost (19 December 2026)
5. Saved results from the `hight_test` sketch (compiler settings, size, stack)
6. Worked example: decrypting a message from the board by hand
7. Serial Monitor output and live readings, 27 December 2026
8. Wireshark capture, 27 December 2026
9. How to decrypt a live sensor packet by hand

---

## 1. Test vectors

All bytes in hex.

| # | Key | Plaintext | Ciphertext | Source |
|---|---|---|---|---|
| 1 | 00112233445566778899aabbccddeeff | 0000000000000000 | 00f418aed94f03f2 | draft-kisa-hight-00, section 5 |
| 2 | ffeeddccbbaa99887766554433221100 | 0011223344556677 | 23ce9f72e543e6d8 | draft-kisa-hight-00, section 5 |
| 3 | 000102030405060708090a0b0c0d0e0f | 0123456789abcdef | 7a6fb2a28d23f466 | additional published vector, not in the draft |
| 4 | 28dbc3bc49ffd87dcfa509b11d422be7 | b41e6be2eba84a14 | cc047a75209c1fc6 | additional published vector, not in the draft |

Result on the board, both runs: all four vectors pass for encrypt and decrypt, and 10,000 random round trips gave 0 failures. The same four vectors also pass in the JavaScript HIGHT of the portal (checked on a PC with Node.js, last on 27 December 2026).

Serial Monitor output of the correctness test, earlier run, HIGHT lines only:

```
=== Correctness test ===
HIGHT vector 1: encrypt PASS, decrypt PASS
  expected  00 f4 18 ae d9 4f 03 f2 
  got       00 f4 18 ae d9 4f 03 f2 
  decrypted 00 00 00 00 00 00 00 00 
HIGHT vector 2: encrypt PASS, decrypt PASS
  expected  23 ce 9f 72 e5 43 e6 d8 
  got       23 ce 9f 72 e5 43 e6 d8 
  decrypted 00 11 22 33 44 55 66 77 
HIGHT vector 3: encrypt PASS, decrypt PASS
  expected  7a 6f b2 a2 8d 23 f4 66 
  got       7a 6f b2 a2 8d 23 f4 66 
  decrypted 01 23 45 67 89 ab cd ef 
HIGHT vector 4: encrypt PASS, decrypt PASS
  expected  cc 04 7a 75 20 9c 1f c6 
  got       cc 04 7a 75 20 9c 1f c6 
  decrypted b4 1e 6b e2 eb a8 4a 14 

=== Round-trip stress test ===
HIGHT      iterations: 10000  failures: 0
```

---

## 2. Earlier run, 19 December 2026

Saved from the portal's state (`results/hight_state_2026-12-19_19-46-37.json`) and the message table (`results/hight_messages_2026-12-19_19-46-37.csv`). CPU 240 MHz, `-Os`, Wi-Fi on, run from the portal.

Correctness: 4 vectors PASS, 10,000 round trips, 0 failures.

Block speed, cycles per operation (mean, lowest and highest of 10 step averages, each step 1,000 operations):

| Operation | Mean | Min | Max |
|---|---|---|---|
| Encrypt | 2,428.90 | 2,407.37 | 2,590.16 |
| Decrypt | 2,231.81 | 2,228.16 | 2,245.82 |
| Key setup | 2,394.23 | 2,383.09 | 2,446.67 |

Message length in counter mode (the last three columns are for the key already set up):

| Key | Bytes | Cycles per message | Cycles per byte | KB/s (1 KB = 1,000 bytes) |
|---|---|---|---|---|
| set once | 8 | 2,584.05 | 323.0 | 743 |
| set once | 16 | 5,078.32 | 317.4 | 756 |
| set once | 32 | 10,172.82 | 317.9 | 755 |
| set once | 64 | 20,048.33 | 313.3 | 766 |
| set once | 128 | 40,000.50 | 312.5 | 768 |
| set once | 256 | 79,917.75 | 312.2 | 769 |
| set once | 1,024 | 319,403.25 | 311.9 | 769 |
| set once | 4,096 | 1,278,946.00 | 312.2 | 769 |
| new key each message | 8 | 4,950.48 | 618.8 | 388 |
| new key each message | 16 | 7,447.37 | 465.5 | 516 |
| new key each message | 32 | 12,486.55 | 390.2 | 615 |
| new key each message | 64 | 22,417.91 | 350.3 | 685 |
| new key each message | 128 | 42,352.37 | 330.9 | 725 |
| new key each message | 256 | 82,274.13 | 321.4 | 747 |
| new key each message | 1,024 | 321,757.50 | 314.2 | 764 |
| new key each message | 4,096 | 1,281,812.50 | 312.9 | 767 |

Other results of that run:

| Check | Value |
|---|---|
| Avalanche, plaintext bit flipped | 50.02 % |
| Avalanche, key bit flipped | 50.04 % |
| CPU speed, cycles per block at 80, 160, 240 MHz | 2,450.42, 2,421.58, 2,407.35 |
| Timing variation, 1,000 inputs | lowest best 2,394, highest best 2,512, spread 118 |
| First use after reset, key setup plus one block | 11,211 cycles, then 4,757 |

---

## 3. Latest run, 27 December 2026

Copied from the Benchmarks page (`/bench`) after a complete run. The page showed: CPU 240 MHz, compiled with `-Os`, status Finished, 4 of 4 test vectors passed, 10,000 random tests with 0 failures. Values are shown rounded to whole cycles, as on the page.

Block speed, cycles per operation (10 runs of 1,000):

| Operation | Runs | Mean | Min | Max |
|---|---|---|---|---|
| Encrypt one block | 10 | 2,410 | 2,407 | 2,420 |
| Decrypt one block | 10 | 2,259 | 2,228 | 2,403 |
| Key setup | 10 | 2,383 | 2,383 | 2,384 |

Message length, key already set up (CPU cycles per message):

| Bytes | Cycles |
|---|---|
| 8 | 2,584 |
| 16 | 5,316 |
| 32 | 10,151 |
| 64 | 20,046 |
| 128 | 40,007 |
| 256 | 80,540 |
| 1,024 | 319,392 |
| 4,096 | 1,330,822 |

The page note under the length chart said: "Key setup adds about 2,693 cycles to each message. At 4096 bytes the cost settles at about 325 cycles per byte." The table for a new key on every message was not copied.

Other results of that run:

| Check | Value |
|---|---|
| CPU speed, cycles per block at 80, 160, 240 MHz | 2,432, 2,413, 2,407 |
| First use after reset, key setup plus one block | 10,479 cycles, then 4,954 |
| Avalanche, plaintext bit flipped | 49.94 % |
| Avalanche, key bit flipped | 50.01 % |
| Timing variation, 1,000 inputs | lowest best 2,394, highest best 2,654, spread 260 |

---

## 4. Request latency and sensor packet cost, 19 December 2026

Measured from the laptop with `bench-latency.ps1`: 200 requests for each mode, taking turns, over the phone hotspot. Raw rows are in `results/latency_2026-12-19_19-32-17.csv` (columns Mode, Run, Ms, Bytes, Cycles). Percentiles use the nearest-rank method.

| | No encryption | HIGHT |
|---|---|---|
| Requests | 200 | 200 |
| Bytes in the answer | 36 | 42 |
| Fastest (ms) | 15.452 | 16.204 |
| Median (ms), from the two middle values | 21.604 | 22.256 |
| 90th percentile (ms) | 26.641 | 27.050 |
| 95th percentile (ms) | 30.995 | 29.505 |
| Slowest (ms) | 2,363.287 | 3,012.990 |
| Mean (ms) | 95.44 | 67.73 |

The means are pulled up by a few very slow requests, so the median is the figure to read. The 95th percentile of the plain mode is above that of HIGHT mode, so the two modes cannot be told apart in the slow tail.

Encryption cycles reported by the board in the `X-Cycles` header of the 200 HIGHT answers:

| Lowest | Median | 90th percentile | Highest |
|---|---|---|---|
| 22,018 | 22,018 | 22,312 | 34,543 |

Sensor packet cost (`results/sensor_packet_cost_2026-12-19_19-48-01.txt`), HIGHT in counter mode, 240 MHz, `-Os`:

- Packet: 36 bytes of text, 5 blocks of 8 bytes, 6-byte nonce, 42 bytes sent.
- In a real request (median): 22,018 cycles, which is 91.7 microseconds. Spread: lowest 22,018, 90th percentile 22,312, 95th percentile 23,102, highest 34,543 cycles.
- Warm estimate from the benchmark (key setup plus 5 blocks, 2,394 + 5 x 2,429): 14,539 cycles, which is 60.6 microseconds.
- CPU busy with encryption at one packet every 2 seconds: 0.0046 percent (22,018 / (240,000,000 x 2)).

Later readings on the portal (27 December, real sensor): 21,829 cycles (91.0 us) and 21,548 cycles (89.8 us).

---

## 5. Saved results from the `hight_test` sketch

A separate test sketch measured HIGHT at three compiler settings. These are the HIGHT rows copied from its saved results, not re-measured for the portal firmware. Method: mean of 10 runs of 10,000 chained blocks, Wi-Fi off. The raw board output is in the `hight_test` folder of the Arduino sketchbook (`serial_Os.txt`, `serial_O2.txt`, `serial_O3.txt`), outside this repository.

Block speed (KB means 1,000 bytes):

| Setting | Encrypt cycles per byte | Decrypt cycles per byte | Encrypt KB/s | Decrypt KB/s |
|---|---|---|---|---|
| `-Os` | 300.9 | 278.7 | 798 | 861 |
| `-O2` | 379.0 | 365.9 | 633 | 656 |
| `-O3` | 378.7 | 365.7 | 634 | 656 |

Cycles per operation:

| Setting | Encrypt | Decrypt | Key setup |
|---|---|---|---|
| `-Os` | 2,407 | 2,230 | 2,389 |
| `-O2` | 3,032 | 2,927 | 2,382 |
| `-O3` | 3,029 | 2,926 | 2,901 |

Messages in counter mode at `-Os` (cycles per message):

| Bytes | 8 | 16 | 32 | 64 | 128 | 256 | 1,024 | 4,096 |
|---|---|---|---|---|---|---|---|---|
| Key already set up | 2,655 | 5,211 | 10,324 | 20,549 | 41,000 | 81,901 | 327,296 | 1,308,828 |
| New key every message | 5,030 | 7,586 | 12,699 | 22,924 | 43,377 | 84,273 | 329,665 | 1,311,193 |

Other saved results at `-Os`:

| Check | Value |
|---|---|
| First use after reset (key setup plus one block) | 11,146 cycles, then 4,758 |
| One block at 80, 160, 240 MHz | 30.373, 15.082, 10.031 microseconds |
| Timing variation, 1,000 inputs, best of 8 | spread 0 at `-Os`, `-O2` and `-O3` |
| Avalanche, plaintext bit and key bit | 49.99 % and 50.00 %, standard deviation 6.19 % and 6.18 % (6.25 % expected for a random function) |

Size, from minimal sketches that do one key setup, one encryption and one decryption (cost is the difference from a sketch that only uses Serial):

| Setting | Flash added (bytes) | Static RAM added (bytes) | Cipher object code (bytes) |
|---|---|---|---|
| `-Os` | 1,264 | 160 | 1,148 |
| `-O2` | 1,468 | 160 | 1,344 |
| `-O3` | 2,736 | 160 | 2,370 |

The RAM includes the sketch's 16-byte test buffer. The round keys take 136 bytes. Stack frames reported by the compiler (`-fstack-usage`), including the deepest helper function:

| Setting | Key setup | Encrypt | Decrypt |
|---|---|---|---|
| `-Os` | 64 | 48 | 48 |
| `-O2` | 64 | 96 | 96 |

Not measured in that test: power and energy use, side channel resistance, and optimized implementations (table-based F0 and F1, assembly).

---

## 6. Worked example: decrypting a message from the board by hand

From the "Try your own message" page, 27 December 2026. The board made a new random key, encrypted the text in counter mode and returned the key and the ciphertext. The key has expired (a new one is made for every press), so it is safe to publish.

| Item | Value |
|---|---|
| Typed text | `HIGHT Cipher on ESP32 S3` (24 bytes) |
| Key (16 bytes) | `dd3b3db9cb28c4d39c82a1a97e7f56ff` |
| Plaintext blocks | `4849474854204369` `70686572206f6e20` `4553503332205333` |
| Ciphertext blocks | `e2ca925fc03bf9ed` `666e0ada75a14b93` `e25b4c0329e5f2ac` |
| Board time | 16,673 cycles (69.5 us), key setup plus encryption |
| Decrypts back on the board | yes |

Check by hand with the HIGHT code (for example the functions in `sensor_page.h`). The counter starts at all zero and goes up by one for each block:

| Block | Counter block | HIGHT(key, counter), the key stream | Ciphertext XOR key stream | As text |
|---|---|---|---|---|
| 0 | `0000000000000000` | `aa83d517941bba84` | `4849474854204369` | `HIGHT Ci` |
| 1 | `0000000000000001` | `16066fa855ce25b3` | `70686572206f6e20` | `pher on ` |
| 2 | `0000000000000002` | `a7081c301bc5a19f` | `4553503332205333` | `ESP32 S3` |

The key stream values were computed outside the board with the JavaScript HIGHT of the portal, and the result is the text that was typed.

The cost of 16,673 cycles is about 7,000 more than the benchmark predicts for key setup plus 3 blocks (2,383 + 3 x 2,410 = 9,613). The reason was not tested.

---

## 7. Serial Monitor output and live readings, 27 December 2026

Serial Monitor at 115200 baud after upload, with the hotspot on (one garbled byte before the first line removed, the hotspot name replaced, the address replaced):

```
ESP-ROM:esp32s3-20210327
Build:Mar 27 2021
rst:0x1 (POWERON),boot:0x8 (SPI_FAST_FLASH_BOOT)
SPIWP:0xee
mode:DIO, clock div:1
load:0x3fce2820,len:0x1050
load:0x403c8700,len:0xcf0
load:0x403cb700,len:0x30e4
entry 0x403c889c
Joining <hotspot>...
On the same hotspot, open http://x.x.x.x
On the same hotspot, open http://x.x.x.x
On the same hotspot, open http://x.x.x.x
```

The last line repeats every 15 seconds. In the pasted output it appeared 18 times, which is about 4.5 minutes, with no reset, no `rst:` line after the first and no error. There was no "Joining" dots line, so the connection came up quickly.

Live page, two snapshots (real DHT11, demo key, HIGHT mode):

| Item | Snapshot 1 | Snapshot 2 |
|---|---|---|
| Temperature | 17.2 C (Cool) | 17.0 C (Cool) |
| Humidity | 78 % | 79 % |
| Sensor | Real DHT11 | Real DHT11 |
| Bytes sent | 42 (36 message + 6 nonce) | 42 (36 message + 6 nonce) |
| Encryption time | 91.0 us, 21,829 cycles | 89.8 us, 21,548 cycles |
| Signal | not copied | -46 dBm (strong) |

The graph in the second snapshot covered about 118 seconds and stayed close to 17 C (read by eye, about 17.0 to 17.2 C). The decrypted text read `Temperature: 17.0 C   Humidity: 79 %`. The status line read LIVE with the time of the last update.

---

## 8. Wireshark capture, 27 December 2026

Wireshark on the laptop's Wi-Fi adapter, display filter on the board's address. Two captures, one in each mode.

| | No encryption | HIGHT |
|---|---|---|
| Request | `GET /reading?mode=none` | `GET /reading?mode=hight` |
| Answer | `200 OK`, `text/plain`, 90-byte frame | `200 OK`, 96-byte frame, shown as `Data (42 bytes)` |
| Reassembled TCP segments | 175 bytes (139 header + 36 body) | 199 bytes (157 header + 42 body) |
| Body | `Temperature: 16.8 C   Humidity: 80 %`, readable in the bytes pane | 6 nonce bytes then 36 ciphertext bytes, no readable text |
| Pairs captured | 3 shown, about 2 seconds apart | 8 shown, about 3 seconds apart |

The board answered within about 20 to 25 milliseconds in both captures. The longer gap between requests in HIGHT mode was not explained. Only one HIGHT packet's bytes were inspected.

---

## 9. How to decrypt a live sensor packet by hand

1. Take the key (hex) and the answer of `/reading?mode=hight`: the first 6 bytes are the nonce and the rest is the ciphertext.
2. Build the first counter block: the 6 nonce bytes followed by `00 00`.
3. Encrypt the counter block with HIGHT and the key. The result is the first 8 bytes of key stream.
4. XOR the first 8 ciphertext bytes with the key stream to get the first 8 characters of the text.
5. Add 1 to the 2-byte counter at the end of the counter block (so the second block ends in `00 01`) and repeat for each following 8 bytes. The last block may be shorter than 8 bytes: use only as many key stream bytes as there are ciphertext bytes.
6. Read the result as text: `Temperature: <value> C   Humidity: <value> %`. If it is not text, the key is wrong. This is what the page shows as garbage with a red wrong-key badge.

The JavaScript functions `hightEncrypt` and `decryptPacket` in `sensor_page.h` do exactly this and can be run in any browser or in Node.js. In the "Try your own message" example above there is no nonce: the counter block is all zero at the start and the whole 8-byte counter goes up by one.
