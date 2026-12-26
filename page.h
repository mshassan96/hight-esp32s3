/* The benchmark page, stored in flash. It needs no internet connection. */
#pragma once

static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Benchmarks | HIGHT on ESP32-S3</title>
<script>try{var t=localStorage.getItem("theme");if(t)document.documentElement.dataset.theme=t}catch(e){}</script>
<link rel="stylesheet" href="/app.css">
<style>
  .runbar { display:flex; flex-wrap:wrap; gap:10px 18px; align-items:center; }
  progress { width:100%; height:12px; margin-top:12px; }
  .nb { border-left:5px solid var(--accent); }
  .nb.saved { border-left-color:var(--amber); }
  .nb .num { display:inline-block; min-width:1.9em; text-align:center; background:var(--accent); color:#fff;
             border-radius:8px; padding:1px 8px; margin-right:8px; font-weight:700; }
  .nb.saved .num { background:var(--amber); }
  .nb h2 { display:flex; align-items:center; }
  .what { color:var(--dim); margin:0 0 10px; }
  .what b { color:var(--ink); }
  #messages, #frequency, #firstuse, #avalanche, #variation { max-width:560px; }
  .plain { margin-top:12px; padding:10px 14px; background:var(--soft); border-radius:10px; font-size:.93rem; }
  .plain b { display:block; font-size:.75rem; letter-spacing:.06em; text-transform:uppercase; color:var(--dim); margin-bottom:2px; }
  .result { font-size:1.5rem; font-weight:700; font-variant-numeric:tabular-nums; }
  .stats { display:grid; grid-template-columns:repeat(auto-fit, minmax(190px, 1fr)); gap:10px; margin:6px 0; }
  .stat { background:var(--soft); border-radius:10px; padding:10px 14px; }
  .stat .k { color:var(--dim); font-size:.82rem; }
  .stat .v { font-size:1.4rem; font-weight:700; font-variant-numeric:tabular-nums; }
  .stat .s { color:var(--dim); font-size:.8rem; }
  dl.gl { display:grid; grid-template-columns:minmax(120px, auto) 1fr; gap:8px 16px; margin:8px 0 0; }
  dl.gl dt { font-weight:700; } dl.gl dd { margin:0; color:var(--dim); }
</style>
</head>
<body>
<main>
  <h1>Benchmarks, one by one</h1>
  <div class="dim" id="info">Connecting to the board...</div>

  <section class="card">
    <div class="runbar">
      <button id="run">Run benchmarks</button>
      <span id="status" class="dim"></span>
      <span style="margin-left:auto">Show times in
        <select id="unit">
          <option value="cycles">CPU cycles</option>
          <option value="us">Microseconds</option>
          <option value="kbs">Throughput (KB/s)</option>
        </select>
      </span>
    </div>
    <progress id="progress" value="0" max="1"></progress>
    <p class="dim small">Ten tests: eight run live on this board, two are numbers saved from earlier runs. While a run is going, the live sensor page pauses. Each card says what it measures, then explains the result in plain words. Words you do not know are at the bottom.</p>
  </section>

  <section class="card nb">
    <h2><span class="num">1</span>Test vectors</h2>
    <p class="what"><b>What it measures:</b> does our HIGHT give the exact answers published by its designers?</p>
    <div class="result" id="t1">Not run yet</div>
    <div class="plain"><b>In plain words</b>Like checking a calculator on sums whose answers you already know. If all of them match, our code is a true HIGHT and not a lookalike.</div>
  </section>

  <section class="card nb">
    <h2><span class="num">2</span>Random round trips</h2>
    <p class="what"><b>What it measures:</b> encrypt a random block with a random key, decrypt it, and check that the original comes back.</p>
    <div class="result" id="t2">Not run yet</div>
    <div class="plain"><b>In plain words</b>Lock and unlock thousands of times with different keys. Any single failure would mean a bug. Zero failures means locking and unlocking always agree.</div>
  </section>

  <section class="card nb">
    <h2><span class="num">3</span>Speed of one block</h2>
    <p class="what"><b>What it measures:</b> how long HIGHT takes to lock one 8-byte block, unlock one, and set up a key (1,000 repeats per run, 10 runs).</p>
    <div class="stats" id="t3"></div>
    <div id="t3extra"></div>
    <div class="plain"><b>In plain words</b>A cycle is one tick of the CPU clock, so a smaller number is faster. Key setup is the one-off work of turning your 16-byte key into the 136 bytes the 32 rounds need. Throughput is how many bytes get processed each second, so a bigger number is better.</div>
  </section>

  <section class="card nb">
    <h2><span class="num">4</span>Messages of different lengths</h2>
    <p class="what"><b>What it measures:</b> the cost of locking whole messages from 8 bytes up to 4,096 bytes in counter (CTR) mode.</p>
    <select id="keymode">
      <option value="0">Key already set up</option>
      <option value="1">New key for every message</option>
    </select>
    <div class="dim small" id="messagenote" style="margin-top:6px"></div>
    <table id="messages"></table>
    <p class="dim small"><span style="color:var(--accent)">&#9632;</span> Key already set up &nbsp; <span style="color:var(--amber)">&#9632;</span> New key for every message. Cycles per byte, lower is better.</p>
    <div id="lenchart"></div>
    <div class="dim small" id="lennote"></div>
    <div class="plain"><b>In plain words</b>A long message is just many blocks one after another, so the cost grows in a straight line. Setting up a new key adds a fixed fee. On a short message that fee is a big share. On a long one it is spread thin, so the cost per byte falls and levels out.</div>
  </section>

  <section class="card nb">
    <h2><span class="num">5</span>CPU speed: 80, 160 and 240 MHz</h2>
    <p class="what"><b>What it measures:</b> one block at three clock speeds of the board.</p>
    <div class="dim small" id="frequencynote"></div>
    <table id="frequency"></table>
    <div class="plain"><b>In plain words</b>MHz is how fast the CPU clock ticks. A faster clock does not change the number of cycles the work needs, it just makes each cycle shorter. So cycles stay about the same, while microseconds shrink and KB/s grow.</div>
  </section>

  <section class="card nb">
    <h2><span class="num">6</span>First use after reset</h2>
    <p class="what"><b>What it measures:</b> key setup plus one block, done twice right after the board starts. Press the RST button to measure it again.</p>
    <table id="firstuse"></table>
    <div class="plain"><b>In plain words</b>The first run is usually slower than the second. One likely reason is that the code is not in the CPU's fast memory yet. That is our guess and we have not proved it.</div>
  </section>

  <section class="card nb">
    <h2><span class="num">7</span>Avalanche effect</h2>
    <p class="what"><b>What it measures:</b> the percent of ciphertext bits that change when one input bit (or one key bit) is flipped. 10,000 trials each.</p>
    <table id="avalanche"></table>
    <div class="plain"><b>In plain words</b>A good cipher scrambles completely: change one tiny thing and about half of the output bits flip. The ideal answer is 50.</div>
  </section>

  <section class="card nb">
    <h2><span class="num">8</span>Does the time depend on the data?</h2>
    <p class="what"><b>What it measures:</b> encryption cycles over 1,000 random keys and blocks, best of 64 each to filter out Wi-Fi noise.</p>
    <table id="variation"></table>
    <p class="dim small">A spread near 0 means no visible dependence in this test. It does not prove resistance to side channel attacks. A spread of a few hundred cycles here is normal Wi-Fi noise: the same test over USB, with Wi-Fi off, measured 0 for HIGHT at -Os.</p>
    <div class="plain"><b>In plain words</b>If locking took longer for some keys, someone timing the board could learn something about the key. HIGHT does the same steps every time, so the spread should be tiny.</div>
  </section>

  <h2 style="margin-top:26px">Saved numbers, not live</h2>
  <div class="dim small">These were measured earlier with scripts on the laptop (19 December 2026), because the board cannot time its own Wi-Fi round trip.</div>

  <section class="card nb saved">
    <h2><span class="num">9</span>Latency of a request</h2>
    <p class="what"><b>What it measures:</b> the time from asking the board for a reading to getting the answer back at the laptop. 200 real requests, median.</p>
    <div class="stats">
      <div class="stat"><div class="k">No encryption</div><div class="v">21.6 ms</div><div class="s">median</div></div>
      <div class="stat"><div class="k">With HIGHT</div><div class="v">22.3 ms</div><div class="s">median</div></div>
    </div>
    <div class="plain"><b>In plain words</b>Latency is the waiting time for one answer. Almost all of it is the Wi-Fi trip. The encryption itself is only about 0.09 ms of it (see test 10), so the visible difference is small.</div>
  </section>

  <section class="card nb saved">
    <h2><span class="num">10</span>Cost of one sensor packet</h2>
    <p class="what"><b>What it measures:</b> the cycles the board spends encrypting one reading (36 bytes of text, 5 blocks, 6-byte nonce, 42 bytes sent), as reported by the board in real requests.</p>
    <div class="stats">
      <div class="stat"><div class="k">In a real request</div><div class="v">22,018 cycles</div><div class="s">91.7 microseconds</div></div>
      <div class="stat"><div class="k">Warm estimate</div><div class="v">14,539 cycles</div><div class="s">60.6 microseconds</div></div>
      <div class="stat"><div class="k">CPU busy with encryption</div><div class="v">0.0046%</div><div class="s">one packet every 2 seconds</div></div>
    </div>
    <div class="plain"><b>In plain words</b>Locking one reading takes under a tenth of a millisecond, and the CPU spends almost none of its time on it. The real request costs more than the warm estimate. We think the code was not yet in the CPU cache, but we have not proved that.</div>
  </section>

  <section class="card nb saved">
    <h2><span class="num">+</span>Code size and speed at -Os</h2>
    <div class="dim small">Recorded without Wi-Fi. Not live. All memory values in bytes.</div>
    <table>
      <tr><th>Level</th><th>Encrypt / decrypt, cycles per byte</th></tr>
      <tr><td>-Os</td><td>301 / 279</td></tr>
    </table>
    <table>
      <tr><th>Memory</th><th>Bytes</th></tr>
      <tr><td>Flash added by HIGHT</td><td>1,264</td></tr>
      <tr><td>Static RAM added (includes a 16-byte test buffer)</td><td>160</td></tr>
      <tr><td>Round keys</td><td>136</td></tr>
    </table>
    <table>
      <tr><th>Stack frames</th><th>Key setup</th><th>Encrypt</th><th>Decrypt</th></tr>
      <tr><td>HIGHT, -Os</td><td>64</td><td>48</td><td>48</td></tr>
    </table>
  </section>

  <section class="card">
    <h2>Words used on this page</h2>
    <dl class="gl">
      <dt>Block</dt><dd>HIGHT works on 8 bytes at a time. A longer message is cut into blocks.</dd>
      <dt>Key</dt><dd>The 16-byte secret. The same key locks and unlocks.</dd>
      <dt>Key setup</dt><dd>Turning the key into the round keys (136 bytes) used inside the 32 rounds.</dd>
      <dt>CTR mode</dt><dd>Counter mode. HIGHT locks a counter, and the result is mixed into the message. This lets it handle any length.</dd>
      <dt>Nonce</dt><dd>A number used once. A fresh, non-secret value for every packet so the same message never looks the same twice.</dd>
      <dt>Cycle</dt><dd>One tick of the CPU clock. Fewer cycles means less work.</dd>
      <dt>MHz</dt><dd>Millions of cycles per second. This board runs at 240 MHz.</dd>
      <dt>Throughput</dt><dd>How much data is processed per second, here in KB/s. Higher is better.</dd>
      <dt>Latency</dt><dd>How long you wait for one answer. Lower is better.</dd>
      <dt>-Os</dt><dd>A compiler setting that makes the program small. -O2 and -O3 make it faster instead, usually bigger.</dd>
      <dt>Test vector</dt><dd>A published input with its correct output, used to prove an implementation is right.</dd>
      <dt>Median</dt><dd>The middle value when all results are sorted. It ignores the odd slow outlier.</dd>
    </dl>
  </section>
</main>
<script src="/app.js"></script>
<script>
const OPS = ["Encrypt one block", "Decrypt one block", "Key setup"];
const BLOCK = 8;
const UNITS = {cycles: "CPU cycles", us: "microseconds", kbs: "KB/s"};
let last = null;

// Converts measured cycles to the selected unit. bytes = 0 means "not a data operation".
function show(cycles, bytes, mhz) {
  const unit = $("unit").value;
  if (!cycles) return "-";
  if (unit === "us") return fmt(cycles / mhz, 2);
  if (unit === "kbs") return bytes ? fmt(bytes * mhz * 1000 / cycles) : "n/a";
  return fmt(cycles);
}

function draw(s) {
  last = s;
  $("info").textContent = "CPU " + s.mhz + " MHz, compiled with " + s.level;
  $("run").disabled = s.running;
  $("progress").value = s.step / s.total;
  $("status").innerHTML = s.failed ? '<span class="fail">Stopped: a correctness check failed</span>'
    : s.running ? "Running: " + Math.round(100 * s.step / s.total) + "%"
    : s.step >= s.total ? "Finished" : "Ready";

  const v = s.vectors, passed = v.filter(x => x.pass).length;
  $("t1").innerHTML = v.length
    ? (passed === v.length ? '<span class="pass">' : '<span class="fail">') + passed + " of " + v.length + " passed</span>"
    : "Not run yet";
  $("t2").innerHTML = s.rt[0][0]
    ? fmt(s.rt[0][0]) + " tests, " + (s.rt[0][1] ? '<span class="fail">' + s.rt[0][1] + " failures</span>" : '<span class="pass">0 failures</span>')
    : "Not run yet";

  let html = row(["Avalanche", "Plaintext bit flipped", "Key bit flipped"], "th");
  html += row(["Bits changed (%)", fmt(s.avalanche[0][0], 2), fmt(s.avalanche[0][1], 2)]);
  $("avalanche").innerHTML = html;

  const va = s.variation[0];
  $("variation").innerHTML = row(["Inputs", "Min cycles", "Max cycles", "Spread"], "th") +
    row([fmt(va.n), fmt(va.min), fmt(va.max), va.n ? fmt(va.max - va.min) : "-"]);
  drawTables();
}

function drawTables() {
  if (!last) return;
  const s = last, unit = $("unit").value, label = UNITS[unit], kbs = unit === "kbs";

  $("t3").innerHTML = s.timing[0].map((x, op) => {
    const bytes = op === 2 ? 0 : BLOCK;
    return '<div class="stat"><div class="k">' + OPS[op] + '</div><div class="v">' + (x.n ? show(x.mean, bytes, s.mhz) : "-") +
           '</div><div class="s">' + label + (x.n ? ", mean of " + x.n + " runs" : "") + "</div></div>";
  }).join("");
  let html = row(["Operation (" + label + ")", "Runs", "Mean", kbs ? "Slowest" : "Min", kbs ? "Fastest" : "Max"], "th");
  s.timing[0].forEach((x, op) => {
    const bytes = op === 2 ? 0 : BLOCK, low = kbs ? x.max : x.min, high = kbs ? x.min : x.max;
    html += row([OPS[op], x.n, show(x.mean, bytes, s.mhz), show(low, bytes, s.mhz), show(high, bytes, s.mhz)]);
  });
  $("t3extra").innerHTML = "<table>" + html + "</table>";

  $("messagenote").textContent = "Encrypting one message, in " + label + ". " + (kbs ? "Higher" : "Lower") + " is better.";
  html = row(["Bytes", "HIGHT"], "th");
  s.message[+$("keymode").value].forEach((values, i) => {
    html += row([fmt(s.lengths[i]), show(values[0], s.lengths[i], s.mhz)]);
  });
  $("messages").innerHTML = html;

  html = row(["HIGHT (" + (kbs ? "CPU cycles" : label) + ")", "First use", "Second use"], "th");
  html += row(["Key setup + one block", ...s.firstUse[0].map(v => unit === "us" ? fmt(v / s.mhz, 2) : fmt(v))]);
  $("firstuse").innerHTML = html;

  $("frequencynote").textContent = "Encrypting one block, in " + label + "." +
    (unit === "cycles" ? " Cycles stay about the same. Switch to microseconds or KB/s to see the effect of the clock." : "");
  html = row(["Clock", "HIGHT"], "th");
  s.frequency.forEach(f => { html += row([f.mhz + " MHz", show(f.cycles[0], BLOCK, f.mhz)]); });
  $("frequency").innerHTML = html;
  drawLengthChart();
}

// Line chart of cycles per byte against message length, drawn as inline SVG.
function drawLengthChart() {
  if (!last) return;
  const s = last;
  const perByte = s.message.map(k => k.map((v, i) => v[0] > 0 ? v[0] / s.lengths[i] : null));
  const all = perByte.flat().filter(v => v);
  if (!all.length) {
    $("lenchart").innerHTML = '<div class="dim small">Run the benchmarks to see this chart.</div>';
    $("lennote").textContent = "";
    return;
  }
  const W = 640, H = 270, L = 58, R = 16, T = 14, B = 52, n = s.lengths.length;
  const top = Math.ceil(Math.max(...all) / 100) * 100;
  const x = i => L + (W - L - R) * i / (n - 1);
  const y = v => T + (H - T - B) * (1 - v / top);
  const dim = 'style="fill:var(--dim)" font-size="12"', colors = ["var(--accent)", "var(--amber)"];
  let g = "";
  for (let t = 0; t <= 4; t++) {
    const v = top * t / 4;
    g += '<line x1="' + L + '" x2="' + (W - R) + '" y1="' + y(v) + '" y2="' + y(v) + '" style="stroke:var(--line)"/>' +
         '<text x="' + (L - 6) + '" y="' + (y(v) + 4) + '" text-anchor="end" ' + dim + ">" + Math.round(v) + "</text>";
  }
  s.lengths.forEach((len, i) => {
    g += '<text x="' + x(i) + '" y="' + (H - B + 18) + '" text-anchor="middle" ' + dim + ">" + len + "</text>";
  });
  g += '<text x="' + (L + W - R) / 2 + '" y="' + (H - 8) + '" text-anchor="middle" ' + dim + ">Message length (bytes)</text>";
  g += '<text transform="translate(14 ' + (T + H - B) / 2 + ') rotate(-90)" text-anchor="middle" ' + dim + ">Cycles per byte</text>";
  perByte.forEach((series, k) => {
    const pts = series.map((v, i) => v ? [x(i), y(v)] : null).filter(Boolean);
    if (pts.length > 1)
      g += '<polyline fill="none" stroke-width="2.5" stroke="' + colors[k] + '" points="' + pts.map(p => p.join(",")).join(" ") + '"/>';
    pts.forEach(p => g += '<circle cx="' + p[0] + '" cy="' + p[1] + '" r="4" fill="' + colors[k] + '"/>');
  });
  $("lenchart").innerHTML = '<svg viewBox="0 0 ' + W + " " + H + '" style="width:100%;max-width:' + W +
                            'px" role="img" aria-label="Cycles per byte against message length">' + g + "</svg>";

  const first = s.message[0][0][0], firstNew = s.message[1][0][0], last0 = perByte[0][n - 1];
  $("lennote").textContent = (first > 0 && firstNew > 0 && last0)
    ? "Key setup adds about " + fmt(firstNew - first) + " cycles to each message. At " + s.lengths[n - 1] +
      " bytes the cost settles at about " + fmt(last0, 0) + " cycles per byte."
    : "";
}

async function poll() {
  try {
    const r = await fetch("/state", {cache: "no-store"});
    draw(await r.json());
    setTimeout(poll, last.running ? 300 : 600);
  } catch (e) {
    $("info").textContent = "Lost contact with the board. Retrying...";
    setTimeout(poll, 2000);
  }
}

$("run").onclick = async () => { $("run").disabled = true; await fetch("/run", {method: "POST"}); };
$("keymode").onchange = drawTables;
$("unit").onchange = drawTables;
poll();
</script>
</body>
</html>
)HTML";
