# HIGHT on an ESP32-S3, with a live encrypted temperature and a web portal

HIGHT is a lightweight block cipher (64-bit block, 128-bit key, 32 rounds). This project implements it in plain C, checks it against published test vectors, measures it on an ESP32-S3-N16R8 board (240 MHz, compiler setting `-Os`), and serves a web portal from the board. The portal shows a DHT11 temperature that the board encrypts with HIGHT in counter mode and the browser decrypts with a key typed in by the user. Nothing leaves the local Wi-Fi network.

| | HIGHT |
|---|---|
| Block size | 64 bits (8 bytes) |
| Key size | 128 bits (16 bytes) |
| Rounds | 32 |
| Operations used | add mod 256, XOR, rotate (no S-box) |

All numbers below were measured on the board unless a line says **saved**. Saved numbers were measured earlier with a separate test sketch or script and are copied here, not re-measured. Method, limits and the raw data are in `docs/NOTES.md` and `docs/RESULTS.md`.

Two benchmark runs of this firmware are quoted. The **latest run** is from 27 December 2026 (the firmware in this repository). The **earlier run** is from 19 December 2026 (an earlier build of the same project).

## Correctness

| Check | Result |
|---|---|
| Published test vectors (4), encrypt and decrypt | 4 of 4 PASS (both runs) |
| 10,000 random round trips, failures | 0 (both runs) |
| JavaScript HIGHT in the portal, same 4 vectors | PASS (checked on a PC with Node.js) |
| A 24-byte message encrypted by the board, then decrypted by hand from the key and ciphertext shown on the page | matches |

Vectors 1 and 2 are from draft-kisa-hight-00, section 5. Vectors 3 and 4 are additional published vectors. See `docs/RESULTS.md` section 1.

## Speed (one block of 8 bytes, mean of 10 runs of 1,000 operations, Wi-Fi on)

| Operation | Latest run (cycles) | Earlier run (cycles) | Time at 240 MHz, latest (calculated) |
|---|---|---|---|
| Encrypt | 2,410 | 2,429 | 10.0 us |
| Decrypt | 2,259 | 2,232 | 9.4 us |
| Key setup | 2,383 | 2,394 | 9.9 us |

- The two runs agree within 1.2 percent.
- Counter mode, key already set up, 1,024 bytes: 311.9 cycles per byte in both runs (about 769 KB/s at 240 MHz, with 1 KB = 1,000 bytes).
- At 4,096 bytes it was 312.2 cycles per byte in the earlier run and 324.9 in the latest run. The difference was not investigated.
- A new key for every 8-byte message costs 4,950 cycles in the earlier run, against 2,584 with the key already set up. The key setup is a fixed fee, so it matters most for short messages.

## Quality checks

| Check | Latest run | Earlier run |
|---|---|---|
| Avalanche, plaintext bit flipped (ideal 50 %) | 49.94 % | 50.02 % |
| Avalanche, key bit flipped (ideal 50 %) | 50.01 % | 50.04 % |
| Timing over 1,000 random inputs (best of 64) | 2,394 to 2,654 cycles, spread 260 | 2,394 to 2,512 cycles, spread 118 |
| Cycles per block at 80 / 160 / 240 MHz | 2,432 / 2,413 / 2,407 | 2,450 / 2,422 / 2,407 |
| First use after reset, then second use (cycles) | 10,479 then 4,954 | 11,211 then 4,757 |

- The cycles per block stay about the same at all three clock speeds, so the time per block falls as the clock rises. Saved result: 30.373, 15.082 and 10.031 microseconds per block at 80, 160 and 240 MHz.
- The timing spread was measured with Wi-Fi on. A saved test over USB with Wi-Fi off measured a spread of 0 for HIGHT at `-Os`, so the spread here is most likely Wi-Fi activity, but that was not tested further. A spread of 0 is evidence only, not a proof of constant-time code.
- The first use is slower than the second. A cold cache is a likely reason. That was not tested.

## Saved results: compiler setting, code size and stack

From the `hight_test` sketch (board output kept in `docs/RESULTS.md` section 5). No other compiler setting was run for this portal firmware.

| Compiler setting | Encrypt, cycles per byte | Decrypt, cycles per byte | Flash added (bytes) | Static RAM added (bytes) |
|---|---|---|---|---|
| `-Os` | 300.9 | 278.7 | 1,264 | 160 |
| `-O2` | 379.0 | 365.9 | 1,468 | 160 |
| `-O3` | 378.7 | 365.7 | 2,736 | 160 |

- HIGHT was faster at `-Os` than at `-O2` or `-O3` in this build. The cause was not investigated.
- The round keys take 136 bytes. Stack frames at `-Os`: key setup 64, encrypt 48, decrypt 48 bytes.

## Cost of one sensor packet, and request latency

- A sensor packet is 36 bytes of text (5 blocks), a 6-byte nonce in front, 42 bytes sent.
- Reported by the board in 200 real requests (saved, 19 December): median **22,018 cycles (91.7 us)**, 90th percentile 22,312, maximum 34,543. In the latest run the page showed 21,829 and 21,548 cycles (91.0 and 89.8 us).
- Adding up key setup and 5 blocks from the benchmark gives about 14,539 cycles (60.6 us). The real request costs about 7,000 cycles more. A cold CPU cache is one possible reason, but it was not tested.
- The CPU is busy with encryption about 0.0046 percent of the time at one packet every 2 seconds.
- Time for the laptop to get one answer (saved, 200 requests each, laptop to board over the hotspot): median **21.6 ms** with no encryption and **22.3 ms** with HIGHT. Most of that is the Wi-Fi trip, because the encryption is about 0.09 ms of it. Slow requests were rare but large (the slowest took over 2 seconds), so the median is the number to read.

## The web portal

Open the address the board prints. It has three pages, all with the same menu, a light and dark mode button, and a line that says which network the board is on.

| Page | Address | What it shows |
|---|---|---|
| Live sensor | `/` | Temperature (blue at 14 C and below, red at 30 C and above), humidity, a 2-minute graph, a switch between no encryption and HIGHT, the key box, the bytes on the wire next to the decrypted text |
| Benchmarks | `/bench` | A Run button and ten numbered cards, each with what it measures, the result and a plain-words explanation, plus a glossary |
| Try your own message | `/try` | Type up to 64 bytes, the board encrypts it with a new random key and shows the blocks, the ciphertext and whether it decrypts back |

How the live feed works:

- The board reads the DHT11 every 2.5 seconds. The page asks for a reading every 2 seconds.
- The reading is text, for example `Temperature: 17.0 C   Humidity: 79 %` (36 bytes). With HIGHT it becomes a 6-byte random nonce followed by the ciphertext (42 bytes).
- Counter mode: the counter block is the 6-byte nonce followed by a 2-byte counter that starts at 0. HIGHT encrypts the counter block and the result is XORed with the text.
- The browser decrypts with its own JavaScript HIGHT. The key is typed or pasted into the page and is never sent over Wi-Fi.
- The key is a **fixed demo key**, `2b7e151628aed2a6abf7158809cf4f3c`, set in `sensor.h`. It is public, so anything locked with it is not secret. It can be replaced with a `DEMO_KEY` line in `secrets.h`.
- If the DHT11 misses a reading after it has answered once, the board keeps the last real reading and the page says how old it is. Simulated values are used only if the sensor has never answered since the board started, and they are labelled Simulated.

Checked on the board on 27 December 2026 (laptop browser, phone hotspot): the three pages loaded; with the demo key the text decrypted and showed a right-key badge; changing one key character gave garbage and a wrong-key badge; plain mode showed readable text; the graph grew; the benchmarks finished with 4 of 4 vectors and 0 failures; the message box said it decrypts back; the sensor chip said Real DHT11; and warming the sensor moved the number and its color.

## Wireshark check

Captured on the laptop's Wi-Fi adapter (display filter `ip.addr == <board address>`), traffic between the laptop and the board only:

| Mode | Request | Answer | What Wireshark showed |
|---|---|---|---|
| No encryption | `GET /reading?mode=none` | `200 OK`, `text/plain`, 36 bytes | The text, readable in the packet bytes: `Temperature: 16.8 C   Humidity: 80 %` |
| HIGHT | `GET /reading?mode=hight` | `200 OK`, `octet-stream`, 42 bytes | Scrambled bytes, no readable text |

Eight request and answer pairs were captured in HIGHT mode. Only the bytes of one packet were inspected. Comparing two packets to show that the nonce changes was not done in a capture.

## Build and wire it

**Hardware**
- ESP32-S3-N16R8 board and a DHT11 temperature and humidity sensor.
- Unplug the board before changing any wiring. All pins are 3.3 V only.
- DHT11 DATA to GPIO 4, VCC to the 3V3 pin, GND to GND. Do not use 5 V.
- Do not use GPIO 35, 36 or 37 (used by the board's PSRAM), avoid GPIO 0, 3, 45 and 46 (strapping pins), and leave GPIO 19 and 20 (USB) alone.
- A 3-pin DHT11 module normally has its pull-up resistor built in. A bare 4-pin DHT11 normally needs a 10 kOhm resistor between DATA and 3V3 (general guidance, check your sensor's data sheet).
- Without a sensor the board still works and sends simulated readings, labelled Simulated.

**Software**
- Arduino IDE with the Espressif esp32 board package, version 4.0.0 (the version used here).
- Libraries: Adafruit "DHT sensor library" (`DHT.h`) and the Adafruit Unified Sensor library it needs. Install both from the Library Manager. WiFi and WebServer come with the board package.
- Open the folder `hight_cipher` (the file `hight_cipher.ino` with the other files beside it). The folder name must match the `.ino` name.
- At the last compile the sketch used 1,054,580 bytes of flash (33 percent of the 3 MB app partition) and 57,452 bytes of RAM (17 percent). These are compile-time figures.

**Board settings (Tools menu)**
- Board: ESP32S3 Dev Module. Port: the board's COM port (COM3 here).
- USB CDC On Boot: Disabled. CPU Frequency: 240MHz (WiFi). Core Debug Level: None. USB DFU On Boot: Disabled.
- Erase All Flash Before Sketch Upload: Disabled. Events Run On: Core 1. Arduino Runs On: Core 1.
- Flash Mode: QIO 80MHz. Flash Size: 16MB. Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS). PSRAM: OPI PSRAM.
- Upload Mode: UART0 / Hardware CDC. USB Mode: Hardware CDC and JTAG. Upload Speed: 115200.
- JTAG Adapter, USB Firmware MSC On Boot and Zigbee Mode: Disabled.
- Leave the compiler setting at its default (`-Os`).

**`secrets.h` (you create it, it is never shared)**

The sketch includes a file called `secrets.h` that is not in the repository, on purpose, so Wi-Fi details never get published. Create it in the sketch folder:

```
#define HOTSPOT_NAME     "YOUR_HOTSPOT_NAME"
#define HOTSPOT_PASSWORD "YOUR_HOTSPOT_PASSWORD"
#define OWN_NAME         "HIGHT-Bench"
#define OWN_PASSWORD     "choose-a-password"
```

| Setting | Meaning |
|---|---|
| `HOTSPOT_NAME` | Name of your phone hotspot (2.4 GHz). If left as `YOUR_HOTSPOT_NAME`, no hotspot is tried. |
| `HOTSPOT_PASSWORD` | Password of that hotspot. |
| `OWN_NAME` | Name of the network the board makes itself if it cannot join the hotspot. |
| `OWN_PASSWORD` | Password for that own network (at least 8 characters). |

The file is listed in `.gitignore`. Never commit it and never paste its contents anywhere.

**Upload and run**
1. Close the Serial Monitor, choose the settings above, and click Upload. If it says "Failed to connect": hold BOOT, tap RST, release BOOT, upload again.
2. Open the Serial Monitor at 115200 baud (opening it resets the board).
3. The board tries the hotspot for about 20 seconds. If it joins, it prints `On the same hotspot, open http://x.x.x.x`. If it cannot, it makes its own network and prints `Join the Wi-Fi network "...", then open http://192.168.4.1`.
4. Open the address in a browser on the same network. The line under the portal menu says which network you are on.
5. Unplug the board when you are not testing.

## Demo script

1. Upload, open the Serial Monitor, and open the printed address.
2. Live sensor page, HIGHT mode, demo key in the box: point at the packet bytes (the nonce is orange) and at the decrypted text and the colored temperature.
3. Click Make it wrong. The text turns to garbage, the badge turns red and the temperature shows `--`. Click Use the demo key to restore it.
4. Switch to No encryption and show that the text is readable on the wire.
5. Warm the sensor with a hand. The number rises and its color moves from blue toward red.
6. Wireshark, filter `ip.addr == <board address>`: show the plain answer (readable text) and the HIGHT answer (scrambled bytes) side by side.
7. Benchmarks page: press Run, then go through the cards.
8. Try your own message: type a sentence and show the ciphertext and "decrypts back: yes".
9. If the hotspot is not available: turn it off, reset the board, join the board's own network and open `http://192.168.4.1`.

## Not yet captured or not tested

- DHT11 values compared with another thermometer: not done.
- The board running from a power bank, away from the laptop: not done, on purpose.
- Energy use: not measured. Stack use was measured only in the separate saved test sketch.
- Other compiler settings (`-O2`, `-O3`) were not run on this portal firmware. Only the saved results are quoted.
- Why a real request costs about 7,000 more cycles than the benchmark adds up to, and why requests came about every 3 seconds in HIGHT mode against about 2 seconds in plain mode in the capture: not explained.
- The DHT11 keep-last-value path was checked only against a stand-in server and not forced on the board.
- Only the laptop browser was used. One board setup. Two benchmark runs.
- Not a security library: counter mode with no authentication, plain HTTP, a public demo key, and a 6-byte random nonce that is not checked for repeats. The 64-bit block also limits how much data one key should protect.

## Files

`hight.h`, `hight.c` (the cipher), `hight_cipher.ino` (web server, Wi-Fi, routes), `bench.h` (test vectors and benchmarks), `sensor.h` (DHT11 feed with HIGHT-CTR), `common.h` (shared page styles, menu and helpers), `sensor_page.h`, `page.h`, `try_page.h` (the three pages), `secrets.h` (private, not shared), and the folder `docs/`:

| File in `docs/` | Contents |
|---|---|
| `NOTES.md` | Full notes, method, results and limits |
| `RESULTS.md` | The raw measurements from both runs, the saved results, the worked decryption examples, and how to check a reading by hand |
| `SLIDES.md` | The slide text in plain Markdown |

You do not need the board or the sensor to follow the project: the numbers, the test vectors and the captured examples are all written down, and `docs/RESULTS.md` shows how to check a reading by hand.
