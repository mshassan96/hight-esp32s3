# HIGHT on ESP32-S3: notes

## What this is

A plain, readable C implementation of the HIGHT lightweight block cipher (64-bit block, 128-bit key, 32 rounds), with tests and benchmarks that run on the board, a web portal served by the board, and a live encrypted DHT11 temperature that the portal decrypts in the browser. It was run on an ESP32-S3-N16R8 board (16 MB flash, 8 MB PSRAM) at 240 MHz with the default compiler setting `-Os`. HIGHT is measured on its own. No comparison with another cipher has been done yet.

Files:

| File | Purpose |
|---|---|
| `hight.h`, `hight.c` | The cipher: key setup, encrypt, decrypt. F0 and F1 are computed with rotations, not looked up in tables. No S-box. |
| `bench.h` | The four test vectors and the benchmarks, cut into short steps so the web server can answer between them. |
| `sensor.h` | DHT11 reading every 2.5 seconds, and the `/reading` answer: plain text, or a 6-byte nonce plus HIGHT-CTR ciphertext. |
| `hight_cipher.ino` | Wi-Fi setup, web server, routes, the encrypt-your-own-message handler. Serial Monitor at 115200 baud. |
| `common.h` | Shared page styles (`/app.css`) and helpers (`/app.js`): menu, light and dark mode button, temperature colors, network line. |
| `sensor_page.h` | Live sensor page, with a JavaScript HIGHT that decrypts in the browser. |
| `page.h` | Benchmarks page: ten numbered cards and a glossary. Works offline, no outside files. |
| `try_page.h` | The encrypt-your-own-message page. |
| `secrets.h` | PRIVATE. Hotspot name and password typed by the owner. Listed in `.gitignore`, must never be committed or shared. |
| `.gitignore` | Ignores `secrets.h` and `build_opt.h`. |
| `README.md` | Summary, setup and demo script (project root). |
| `docs/` | This file, `RESULTS.md` (raw data) and `SLIDES.md` (slide text). |

## Where the cipher's values came from

- The implementation follows draft-kisa-hight-00 (stated in the header of `hight.c`).
- Structure, as written in the code: an initial transformation using four of the eight whitening keys; 32 rounds that use F0 and F1 with four subkeys each (rounds 0 to 30 are each followed by a byte rotation, round 31 has none); a final transformation using the other four whitening keys.
- F0(x) = rotate-left 1 XOR rotate-left 2 XOR rotate-left 7. F1(x) = rotate-left 3 XOR rotate-left 4 XOR rotate-left 6. Only add mod 256, XOR and rotate are used.
- Key schedule: 8 whitening keys and 128 subkeys. The constants (delta) come from a 7-bit shift register that starts at `0x5A` (binary 1011010). Each subkey is a key byte plus a delta.
- Byte order (from `hight.h`): arrays are written as the specification prints them, most significant byte first. `key[0]` is K15 and `key[15]` is K0. `block[0]` is P7 and `block[7]` is P0.
- Passing the test vectors confirms the rotations, the constants and the byte order. A wrong F0, F1 or delta cannot give the right ciphertext.

## Test vectors

All bytes in hex.

| # | Key | Plaintext | Ciphertext | Source |
|---|---|---|---|---|
| 1 | 00112233445566778899aabbccddeeff | 0000000000000000 | 00f418aed94f03f2 | draft-kisa-hight-00, section 5 |
| 2 | ffeeddccbbaa99887766554433221100 | 0011223344556677 | 23ce9f72e543e6d8 | draft-kisa-hight-00, section 5 |
| 3 | 000102030405060708090a0b0c0d0e0f | 0123456789abcdef | 7a6fb2a28d23f466 | additional published vector, not in the draft |
| 4 | 28dbc3bc49ffd87dcfa509b11d422be7 | b41e6be2eba84a14 | cc047a75209c1fc6 | additional published vector, not in the draft |

The source of vectors 3 and 4 is not recorded in this repository. The official paper was not compared with the code text.

## What was checked, and how

1. The four vectors are checked for both encrypt and decrypt, and 10,000 random round trips (random key, random block) are run by the benchmark. If a check fails the run stops and the portal says so.
2. The JavaScript HIGHT in the portal was tested on a PC with Node.js against the same four vectors (all pass), most recently on 27 December 2026.
3. The sketch was compiled with arduino-cli (compile only, which does not test anything on the board), then uploaded and tested by the owner on the board.
4. On the board (27 December 2026, laptop browser, phone hotspot): the three pages load; the benchmark finished with 4 of 4 vectors and 0 failures in 10,000; the live page decrypted correctly with the demo key and showed garbage with a one-character wrong key; plain mode showed readable text; the graph grew; the sensor was recognised as real; warming it moved the number and the color; the message box said the text decrypts back.
5. A message encrypted by the board was decrypted by hand (outside the board, with the HIGHT code of the page): the key `dd3b3db9cb28c4d39c82a1a97e7f56ff` and the 24 ciphertext bytes shown on the page gave back `HIGHT Cipher on ESP32 S3`. See `RESULTS.md` section 6.
6. Wireshark on the laptop showed the plain answer readable and the HIGHT answer as 42 scrambled bytes.

## Setup used

- Board ESP32S3 Dev Module, ESP32-S3-N16R8, esp32 core 4.0.0, port COM3, 115200 baud.
- Tools: USB CDC On Boot Disabled, CPU 240MHz (WiFi), Core Debug Level None, Flash Mode QIO 80MHz, Flash Size 16MB, Partition Scheme 16M Flash (3MB APP/9.9MB FATFS), PSRAM OPI PSRAM, Upload Mode UART0 / Hardware CDC, USB Mode Hardware CDC and JTAG, Upload Speed 115200.
- Compiler setting: the default `-Os`. No other level was built or run for this firmware.
- Libraries: WiFi and WebServer (included with the esp32 core), Adafruit "DHT sensor library" and Adafruit Unified Sensor.
- Compile size at the last compile: 1,054,580 bytes of flash (33 percent of the 3 MB app partition) and 57,452 bytes of RAM (17 percent). These are compile-time figures.
- Hardware: DHT11 with DATA on GPIO 4, VCC on 3V3, GND on GND. All pins are 3.3 V only.

## Timing method

The benchmark in `bench.h`:

- Cycles come from the processor cycle counter (`ESP.getCycleCount()`).
- **Block speed:** for each operation (encrypt, decrypt, key setup) one step does 1,000 operations after 50 untimed warm-up blocks, with a random key and block. There are 10 steps per operation. The table shows the mean, the lowest and the highest of the 10 step averages. In the key setup loop one key byte changes each call.
- **Message length:** counter mode with messages of 8, 16, 32, 64, 128, 256, 1,024 and 4,096 bytes. Each length is repeated so that at least 4 messages and about 4 KB are processed. With "new key", the key setup is repeated for every message and its cost is included.
- **Avalanche:** 10 steps of 1,000 trials for each kind of flip. In each trial a random key and block are used, one random bit of the plaintext (64 choices) or of the key (128 choices) is flipped, and the percent of the 64 ciphertext bits that change is recorded.
- **CPU speed:** the CPU is set to 80, then 160, then 240 MHz, one block is encrypted 1,000 times after 50 warm-up blocks, and the clock is restored.
- **Timing variation:** 1,000 random keys and blocks, each timed 64 times for one block, keeping the best of the 64. The lowest and the highest best are reported.
- **First use:** measured once at boot, before Wi-Fi: key setup plus one block, twice, with a fixed key and block.
- Interrupts stay on and Wi-Fi is on while the benchmark runs from the portal. That adds noise.

The saved results come from other tools:

- `hight_test` (a separate sketch): mean of 10 runs of 10,000 chained blocks; the timing variation used the best of 8; Wi-Fi off. Sizes come from minimal sketches and stack sizes from the compiler's `-fstack-usage`.
- `bench-latency.ps1` (a PowerShell script on the laptop): 200 requests for each mode, taking turns, timing each answer at the laptop. The board reports its own encryption cycles in the `X-Cycles` header of each answer.

## Results (-Os, 240 MHz)

The **latest run** (27 December 2026) was copied from the portal's Benchmarks page. The **earlier run** (19 December 2026) is the saved state file of an earlier build. Full tables are in `RESULTS.md`.

Correctness (both runs): 4 of 4 vectors PASS, 10,000 round trips, 0 failures.

Block speed, cycles per operation (mean of 10 runs of 1,000):

| Operation | Latest mean (min to max) | Earlier mean (min to max) |
|---|---|---|
| Encrypt | 2,410 (2,407 to 2,420) | 2,428.90 (2,407.37 to 2,590.16) |
| Decrypt | 2,259 (2,228 to 2,403) | 2,231.81 (2,228.16 to 2,245.82) |
| Key setup | 2,383 (2,383 to 2,384) | 2,394.23 (2,383.09 to 2,446.67) |

The runs agree within 1.2 percent. The latest run is rounded to whole cycles, as the page shows it.

Message length, key already set up (cycles per message):

| Bytes | 8 | 16 | 32 | 64 | 128 | 256 | 1,024 | 4,096 |
|---|---|---|---|---|---|---|---|---|
| Latest run | 2,584 | 5,316 | 10,151 | 20,046 | 40,007 | 80,540 | 319,392 | 1,330,822 |
| Earlier run | 2,584 | 5,078 | 10,173 | 20,048 | 40,001 | 79,918 | 319,403 | 1,278,946 |

At 1,024 bytes both runs are 311.9 cycles per byte. At 4,096 bytes the earlier run is 312.2 and the latest run is 324.9 cycles per byte. In the earlier run, a new key for every message costs 4,950 cycles at 8 bytes (about 2,366 more than with the key set), falling to 312.9 cycles per byte at 4,096 bytes. The page note of the latest run said the key setup adds about 2,693 cycles to each message.

Other checks:

| Check | Latest run | Earlier run |
|---|---|---|
| Avalanche, plaintext bit (ideal 50 %) | 49.94 % | 50.02 % |
| Avalanche, key bit (ideal 50 %) | 50.01 % | 50.04 % |
| Timing variation, lowest and highest best | 2,394 and 2,654, spread 260 | 2,394 and 2,512, spread 118 |
| CPU speed, cycles per block at 80, 160, 240 MHz | 2,432, 2,413, 2,407 | 2,450.42, 2,421.58, 2,407.35 |
| First use, then second use (cycles) | 10,479, 4,954 | 11,211, 4,757 |

Saved results (not re-measured here):

- Compiler setting, encrypt and decrypt cycles per byte: `-Os` 300.9 and 278.7, `-O2` 379.0 and 365.9, `-O3` 378.7 and 365.7. HIGHT was fastest at `-Os`. The cause was not investigated.
- Code size added: 1,264 bytes at `-Os`, 1,468 at `-O2`, 2,736 at `-O3`. Static RAM added: 160 bytes at each level, which includes a 16-byte test buffer. Round keys: 136 bytes. Stack frames at `-Os`: key setup 64, encrypt 48, decrypt 48 bytes.
- Timing variation: a spread of 0 at all three compiler settings (best of 8, Wi-Fi off).
- Avalanche: 49.99 percent (plaintext bit) and 50.00 percent (key bit), standard deviation 6.19 and 6.18 percent, against 6.25 percent expected for a random function.
- Request latency (200 requests each): median 21.6 ms with no encryption and 22.3 ms with HIGHT. 90th percentile 26.6 and 27.1 ms. The slowest requests took 2,363 and 3,013 ms, which is why the median, not the mean, is quoted.
- Sensor packet cost: median 22,018 cycles (91.7 us) in 200 real requests, 90th percentile 22,312, maximum 34,543. Warm estimate (key setup plus 5 blocks from the benchmark): 14,539 cycles (60.6 us). CPU busy with encryption: 0.0046 percent at one packet every 2 seconds.

## Live encrypted temperature

How it works:

- Every 2.5 seconds the board reads the DHT11. If the sensor has never answered since the board started, it uses a slow simulated wave and labels it Simulated. If it answered before and then misses a reading, the board keeps the last real values and sends how old they are in the `X-Age` header. The page labels a value that is 6 seconds old or more and keeps it off the graph.
- The reading is text, `Temperature: 17.0 C   Humidity: 79 %` (36 bytes; 50 bytes when `   (simulated)` is added).
- Counter mode: the counter block is a fresh random 6-byte nonce followed by a 2-byte big-endian counter that starts at 0. HIGHT encrypts the counter block, and the result is XORed with the text. One block of key stream covers 8 bytes, so a 36-byte reading needs 5 blocks.
- `/reading?mode=none` returns the text. `/reading?mode=hight` returns the nonce and the ciphertext only (42 bytes for a 36-byte reading).
- The key is a fixed demo key, `2b7e151628aed2a6abf7158809cf4f3c`, set in `sensor.h`. It can be replaced by a `DEMO_KEY` line in `secrets.h`. The key is typed into the page and is never sent over Wi-Fi.
- The page decrypts in the browser with its own JavaScript HIGHT. A wrong key gives text that does not match the expected format, so the page shows garbage, a red badge and `--` for the temperature.
- The temperature color runs from blue (14 C and below) through green and amber to red (30 C and above).
- The encrypt-your-own-message page sends the typed text to the board, which makes a new random key, encrypts in counter mode with an all-zero start counter, decrypts it again to check, and returns the key, the ciphertext and the cycles for key setup plus encryption. It returns the key, so it shows that the cipher works, not network protection.

Tested on the board (27 December 2026): see "What was checked, and how", item 4. Typical readings seen: 17.2 C and 78 percent, 17.0 C and 79 percent, from the real DHT11, 42 bytes sent (36 message plus 6 nonce), encryption 91.0 and 89.8 us (21,829 and 21,548 cycles). Signal strength shown by the portal: -46 and -48 dBm (both labelled strong).

Not tested:

- The DHT11 against another thermometer.
- The keep-last-value path on the board (it was checked only against a stand-in server for the page).
- Other browsers or a phone.

## How to read these results

- The cipher is plain and readable on purpose, not fast. F0 and F1 are computed, not table lookups.
- The two runs agree closely for encrypt, decrypt and key setup. They differ at 4,096 bytes (312.2 against 324.9 cycles per byte) and in the timing spread (118 against 260 cycles). Neither difference was investigated. The spread is measured with Wi-Fi on and takes only the best of 64 per input, so one slow outlier changes it.
- Cycles per block stay about the same at 80, 160 and 240 MHz, so time per block scales with the clock. That is what a CPU-bound cipher should do.
- Avalanche is close to the ideal 50 percent for both plaintext and key bits.
- A timing spread of 0 (saved test, Wi-Fi off) is evidence that the speed does not depend on the data in that test. It is not a proof of constant-time behavior.
- **Real requests cost more than the benchmark adds up to.** Key setup plus 5 blocks is about 14,539 cycles, but the board reported about 22,000 in real requests (median 22,018), and the message page measured 16,673 cycles for a 24-byte message where the benchmark predicts about 9,600. The extra is about 7,000 cycles each time. A cold CPU cache is one possible reason, because the benchmark runs the same few lines repeatedly. That was not tested. A test that encrypts twice and times the second run would check it.
- The first use after reset is also slower than the second (10,479 against 4,954 cycles in the latest run), which points the same way, but it is not a proof.
- In the Wireshark capture, requests came about every 3 seconds in HIGHT mode and about every 2 seconds in plain mode, although the board answered in about 20 ms each time. The cause is not known. A background browser tab is a guess.
- The slowest requests (over 2 seconds) are rare, but they make the mean latency much larger than the median.

## What was not done or not measured

- Optimization levels other than `-Os` on this firmware: not run. Only the saved results are quoted.
- Energy, and stack depth of the final firmware: not measured. Stack sizes are from the separate saved test.
- Comparison with another cipher: not done. A cipher for the comparison has not been chosen yet.
- Running from a power bank, away from the laptop: not done, on purpose.
- DHT11 accuracy: not checked against another thermometer.
- Only two benchmark runs, one board setup, the laptop browser only.
- Wireshark: only one packet's bytes were inspected, so the nonce changing from packet to packet was not compared in a capture.
- Security: counter mode here has no authentication, so a changed packet is not detected. The page and the board use plain HTTP, so anyone on the same network can see the page and the ciphertext. The demo key is public. The 6-byte random nonce is not checked for repeats (a repeat becomes likely after about 16 million packets, an estimate from the birthday bound). A 64-bit block limits how much data one key should protect: collisions between blocks become likely near 2^32 blocks (about 32 GB). The message page returns its key with the ciphertext. This is not a security library.
