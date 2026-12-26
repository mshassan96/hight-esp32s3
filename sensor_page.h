/* The live sensor page. Decryption happens here in the browser; the key is never sent. */
#pragma once

static const char SENSOR_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Live sensor | HIGHT on ESP32-S3</title>
<script>try{var t=localStorage.getItem("theme");if(t)document.documentElement.dataset.theme=t}catch(e){}</script>
<link rel="stylesheet" href="/app.css">
<style>
  .panel { display:grid; grid-template-columns:minmax(280px, 1.2fr) minmax(260px, 1fr); gap:0 14px; }
  .label { color:var(--dim); font-size:.8rem; font-weight:700; letter-spacing:.06em; text-transform:uppercase; }
  .hero .temp { font-size:5.2rem; font-weight:700; line-height:1.05; font-variant-numeric:tabular-nums; }
  .hero .unit { font-size:1.8rem; font-weight:600; margin-left:4px; }
  .hero .word { font-size:1.25rem; font-weight:600; min-height:1.6em; }
  .scale { margin-top:14px; }
  .scale .track { position:relative; height:10px; border-radius:6px;
                  background:#888; }
  .scale .mark { position:absolute; top:-5px; width:6px; height:20px; border-radius:3px; background:var(--ink);
                 border:2px solid var(--card); transform:translateX(-50%); transition:left .4s; }
  .scale .ends { display:flex; justify-content:space-between; color:var(--dim); font-size:.78rem; margin-top:6px; }
  .tiles { display:grid; grid-template-columns:1fr 1fr; gap:14px; margin:14px 0; align-content:start; }
  .tiles .card { margin:0; padding:14px 16px; }
  .tile .v { font-size:1.6rem; font-weight:700; font-variant-numeric:tabular-nums; margin-top:2px; }
  .tile .s { color:var(--dim); font-size:.82rem; }
  .seg { display:inline-flex; border:1.5px solid var(--accent); border-radius:10px; overflow:hidden; }
  .seg button { border-radius:0; background:transparent; color:var(--accent); padding:9px 20px; }
  .seg button.on { background:var(--accent); color:#fff; }
  .keyrow { display:flex; flex-wrap:wrap; gap:8px; align-items:center; margin-top:8px; }
  #key { font-family:Consolas, monospace; width:min(100%, 340px); }
  .big { font:600 1.3rem Consolas, monospace; min-height:3.2em; overflow-wrap:anywhere; margin:8px 0; }
  .hex { font:15px/1.7 Consolas, monospace; color:var(--dim); overflow-wrap:anywhere; }
  .hex .nn { color:var(--amber); font-weight:700; }
  .good { color:var(--good); } .bad { color:var(--bad); }
  .empty { padding:40px 0; text-align:center; color:var(--dim); }
  .steps { display:grid; grid-template-columns:repeat(auto-fit, minmax(200px, 1fr)); gap:10px; margin-top:8px; }
  .steps div { background:var(--soft); border-radius:10px; padding:10px 12px; font-size:.9rem; }
  .steps b { display:block; margin-bottom:2px; }
  @media (max-width:700px) { .panel { grid-template-columns:1fr; } .hero .temp { font-size:4rem; } }
</style>
</head>
<body>
<main>
  <h1>Live sensor</h1>
  <div class="dim">The board reads its sensor, locks the reading with HIGHT, and sends it over Wi-Fi. This page unlocks it with the key.</div>

  <div class="panel">
    <section class="card hero" style="margin-bottom:0">
      <div class="label">Temperature</div>
      <div><span class="temp" id="temp">--</span><span class="unit" id="unit">&deg;C</span></div>
      <div class="word" id="word">Waiting for the board...</div>
      <div class="scale">
        <div class="track"><div class="mark" id="mark" style="left:50%"></div></div>
        <div class="ends"><span>14&deg;C and below: blue</span><span>30&deg;C and above: red</span></div>
      </div>
    </section>
    <div class="tiles">
      <div class="card tile"><div class="label">Humidity</div><div class="v" id="hum">--</div><div class="s">relative humidity</div></div>
      <div class="card tile"><div class="label">Sensor</div><div class="v" style="font-size:1.1rem" id="source">-</div><div class="s">DHT11 on GPIO 4</div></div>
      <div class="card tile"><div class="label">Bytes sent</div><div class="v" id="size">--</div><div class="s" id="sizenote">per reading</div></div>
      <div class="card tile"><div class="label">Encryption time</div><div class="v" id="time">--</div><div class="s" id="timenote">on the board</div></div>
    </div>
  </div>

  <section class="card">
    <h2>Temperature and humidity over the last 2 minutes</h2>
    <div class="dim small">One point every 2 seconds, taken from the readings this page has decoded. The colored line is temperature (left axis). The thin dashed grey line is humidity (right axis). The DHT11 is a coarse sensor, so the lines move in small steps.</div>
    <div id="graph"></div>
    <p><button class="ghost" id="clear">Clear graph</button></p>
  </section>

  <section class="card">
    <h2>How should the board send the reading?</h2>
    <div class="seg" id="modes">
      <button data-mode="none">No encryption</button>
      <button data-mode="hight" class="on">HIGHT</button>
    </div>
    <h2 style="margin-top:18px">Your key</h2>
    <div class="dim small">The key is used only inside this browser to unlock the packet. It is never sent over the network. This is a fixed demo key.</div>
    <div class="keyrow">
      <input id="key" autocomplete="off" spellcheck="false" maxlength="32" aria-label="Key, 32 hex characters">
      <button class="ghost" id="good">Use the demo key</button>
      <button class="ghost" id="break">Make it wrong</button>
      <span class="chip" id="keychip"></span>
    </div>
  </section>

  <div class="two">
    <section class="card">
      <h2>What travels over Wi-Fi</h2>
      <div class="dim small">This is what Wireshark, or anyone listening, sees.</div>
      <p class="big" id="wire">waiting...</p>
      <div class="hex" id="hex"></div>
      <div class="dim small" id="legend" style="margin-top:6px"></div>
    </section>
    <section class="card">
      <h2>What you read with the key</h2>
      <div class="dim small" id="readnote">&nbsp;</div>
      <p class="big" id="plain">waiting...</p>
      <div class="dim small" id="status">connecting...</div>
    </section>
  </div>

  <section class="card">
    <h2>What happens each time</h2>
    <div class="steps">
      <div><b>1. Read</b>The board asks the DHT11 for the temperature and humidity.</div>
      <div><b>2. Lock</b>HIGHT turns the text into scrambled bytes. A new 6-byte nonce makes every packet different.</div>
      <div><b>3. Send</b>The packet crosses the Wi-Fi hotspot. Nothing goes to the internet.</div>
      <div><b>4. Unlock</b>Your browser uses the key and the nonce to turn the bytes back into text.</div>
    </div>
  </section>
</main>
<script src="/app.js"></script>
<script>
/* ----- HIGHT, one block. CTR mode needs only the encrypt direction. ----- */
function hightEncrypt(key, block) {
  const rol = (x, n) => ((x << n) | (x >> (8 - n))) & 255;
  const f0 = x => rol(x, 1) ^ rol(x, 2) ^ rol(x, 7);
  const f1 = x => rol(x, 3) ^ rol(x, 4) ^ rol(x, 6);
  const k = Array.from(key).reverse();
  const wk = [k[12], k[13], k[14], k[15], k[0], k[1], k[2], k[3]];
  const sk = [];
  let d = 0x5a;
  for (let i = 0; i < 8; i++)
    for (let j = 0; j < 16; j++) {
      sk.push((k[(j & 8) + ((j - i) & 7)] + d) & 255);
      d = (d >> 1) | (((d ^ (d >> 3)) & 1) << 6);
    }
  let x = Array.from(block).reverse();
  x[0] = (x[0] + wk[0]) & 255; x[2] ^= wk[1]; x[4] = (x[4] + wk[2]) & 255; x[6] ^= wk[3];
  for (let i = 0; i < 31; i++)
    x = [ x[7] ^ ((f0(x[6]) + sk[4*i+3]) & 255), x[0],
          (x[1] + (f1(x[0]) ^ sk[4*i])) & 255,   x[2],
          x[3] ^ ((f0(x[2]) + sk[4*i+1]) & 255), x[4],
          (x[5] + (f1(x[4]) ^ sk[4*i+2])) & 255, x[6] ];
  x[1] = (x[1] + (f1(x[0]) ^ sk[124])) & 255;
  x[3] ^= (f0(x[2]) + sk[125]) & 255;
  x[5] = (x[5] + (f1(x[4]) ^ sk[126])) & 255;
  x[7] ^= (f0(x[6]) + sk[127]) & 255;
  x[0] = (x[0] + wk[4]) & 255; x[2] ^= wk[5]; x[4] = (x[4] + wk[6]) & 255; x[6] ^= wk[7];
  return x.reverse();
}

/* ----- Counter mode, matching sensor.h on the board ----- */
function decryptPacket(key, packet) {
  const size = 8, nonceLen = 6; /* HIGHT: 8-byte block, 6-byte nonce */
  const counter = new Array(size).fill(0);
  for (let i = 0; i < nonceLen; i++) counter[i] = packet[i];
  const data = packet.slice(nonceLen), out = [];
  for (let done = 0; done < data.length; done += size) {
    const stream = hightEncrypt(key, counter);
    for (let i = 0; i < size && done + i < data.length; i++) out.push(data[done + i] ^ stream[i]);
    for (let i = size - 1; i >= nonceLen; i--) {
      counter[i] = (counter[i] + 1) & 255;
      if (counter[i]) break;
    }
  }
  return out;
}

/* ----- Page ----- */
const DEMO_KEY = "2b7e151628aed2a6abf7158809cf4f3c";
const MAXN = 60; /* 60 readings = 2 minutes */
const printable = bytes => bytes.map(b => b >= 32 && b < 127 ? String.fromCharCode(b) : "\u00b7").join("");
let mode = "hight", packet = null, packetMode = null, hist = [], stale = false;

function readKey() {
  const v = $("key").value.trim();
  return /^[0-9a-fA-F]{32}$/.test(v) ? v.match(/../g).map(h => parseInt(h, 16)) : null;
}

/* Turns the latest packet into text and numbers, or says why it cannot. */
function decode() {
  if (!packet) return null;
  let text, note, cls = "";
  if (packetMode === "none") {
    text = printable(packet); note = "No key needed. It was never locked.";
  } else if (!readKey()) {
    return {text: "locked", note: "Type a 32 character key to unlock.", cls: "bad", reading: null};
  } else {
    text = printable(decryptPacket(readKey(), packet));
    note = "Unlocked in your browser.";
  }
  const m = /Temperature:\s*(-?\d+(?:\.\d+)?) C\s+Humidity:\s*(\d+)/.exec(text);
  if (!m) return {text, note: "Wrong key: unlocking gives garbage.", cls: "bad", reading: null};
  return {text, note, cls: "good", reading: {t: parseFloat(m[1]), h: parseInt(m[2], 10)}};
}

function render() {
  const keyOk = !!readKey(), len = $("key").value.trim().length;
  const chip = $("keychip");
  if (!keyOk) { chip.className = "chip warn"; chip.textContent = "needs 32 characters, you have " + len; }
  else { chip.className = "chip"; chip.textContent = "32 characters"; }
  if (!packet) return;

  $("wire").textContent = printable(packet);
  $("hex").innerHTML = packet.map((b, i) =>
    '<span class="' + (packetMode === "hight" && i < 6 ? "nn" : "") + '">' + b.toString(16).padStart(2, "0") + "</span>").join(" ");
  $("legend").textContent = packetMode === "hight"
    ? "Orange: the 6-byte nonce, sent in the open. The rest is the ciphertext."
    : "Plain text: every byte is readable.";

  const d = decode();
  $("plain").textContent = d.text;
  $("plain").className = "big " + d.cls;
  $("readnote").textContent = d.note;
  if (keyOk && packetMode === "hight") {
    chip.className = "chip " + (d.cls === "bad" ? "no" : "ok");
    chip.textContent = d.cls === "bad" ? "wrong key" : "right key";
  } else if (keyOk) {
    chip.textContent = "not used in this mode";
  }

  if (d.reading) {
    const t = d.reading.t, c = tempColor(t);
    $("temp").textContent = t.toFixed(1);
    $("temp").style.color = c;
    $("unit").style.color = c;
    $("word").textContent = tempWord(t);
    $("word").style.color = c;
    $("mark").style.left = Math.max(0, Math.min(100, (t - 14) / 16 * 100)) + "%";
    $("hum").textContent = d.reading.h + "%";
  } else {
    ["temp", "unit", "word"].forEach(i => $(i).style.color = "var(--dim)");
    $("temp").textContent = "--";
    $("word").textContent = "Locked: the browser cannot read this packet";
    $("hum").textContent = "--";
  }
}

function drawGraph() {
  const el = $("graph");
  if (hist.length < 2) { el.innerHTML = '<div class="empty">Collecting readings. A line appears after two.</div>'; return; }
  const W = 1100, H = 320, L = 50, R = 54, T = 16, B = 36, n = hist.length;
  let lo = Math.floor(Math.min(...hist.map(p => p.t)) - 1), hi = Math.ceil(Math.max(...hist.map(p => p.t)) + 1);
  if (hi - lo < 6) { lo = Math.floor((hi + lo) / 2 - 3); hi = lo + 6; }
  let hlo = Math.floor(Math.min(...hist.map(p => p.h)) - 2), hhi = Math.ceil(Math.max(...hist.map(p => p.h)) + 2);
  if (hhi - hlo < 10) { hlo = Math.floor((hhi + hlo) / 2 - 5); hhi = hlo + 10; }
  const yh = v => T + (H - T - B) * (1 - (v - hlo) / (hhi - hlo));
  const x = i => L + (W - L - R) * (i + MAXN - n) / (MAXN - 1);
  const y = v => T + (H - T - B) * (1 - (v - lo) / (hi - lo));
  const dim = 'style="fill:var(--dim)" font-size="12"';
  let g = "";
  for (let k = 0; k <= 4; k++) {
    const v = lo + (hi - lo) * k / 4;
    g += '<line x1="' + L + '" x2="' + (W - R) + '" y1="' + y(v) + '" y2="' + y(v) + '" style="stroke:var(--line)"/>' +
         '<text x="' + (L - 6) + '" y="' + (y(v) + 4) + '" text-anchor="end" ' + dim + ">" + v.toFixed(1) + "</text>";
    const hv = hlo + (hhi - hlo) * k / 4;
    g += '<text x="' + (W - R + 6) + '" y="' + (y(v) + 4) + '" ' + dim + ' opacity=".8">' + hv.toFixed(0) + "%</text>";
  }
  [[14, "14\u00b0C"], [30, "30\u00b0C"]].forEach(r => {
    if (r[0] > lo && r[0] < hi)
      g += '<line x1="' + L + '" x2="' + (W - R) + '" y1="' + y(r[0]) + '" y2="' + y(r[0]) + '" stroke="' + tempColor(r[0]) +
           '" stroke-dasharray="5 5" opacity=".6"/><text x="' + (W - R - 4) + '" y="' + (y(r[0]) - 4) + '" text-anchor="end" ' + dim + ">" + r[1] + "</text>";
  });
  g += '<text x="' + x(0) + '" y="' + (H - 10) + '" ' + dim + ">" + Math.round((n - 1) * 2) + " s ago</text>" +
       '<text x="' + (W - R) + '" y="' + (H - 10) + '" text-anchor="end" ' + dim + ">now</text>" +
       '<text transform="translate(12 ' + (T + H - B) / 2 + ') rotate(-90)" text-anchor="middle" ' + dim + ">Temperature (&deg;C)</text>" +
       '<text transform="translate(' + (W - 6) + ' ' + (T + H - B) / 2 + ') rotate(90)" text-anchor="middle" ' + dim + ">Humidity (%)</text>";
  for (let i = 1; i < n; i++)
    g += '<line x1="' + x(i - 1) + '" y1="' + y(hist[i - 1].t) + '" x2="' + x(i) + '" y2="' + y(hist[i].t) +
         '" stroke-width="3" stroke-linecap="round" stroke="' + tempColor(hist[i].t) + '"/>';
  let hp = "";
  for (let i = 0; i < n; i++) hp += (i ? "L" : "M") + x(i).toFixed(1) + " " + yh(hist[i].h).toFixed(1);
  g += '<path d="' + hp + '" fill="none" stroke-width="1.5" stroke-dasharray="6 4" stroke-linejoin="round" style="stroke:var(--dim)" opacity=".7"/>';
  const p = hist[n - 1];
  g += '<circle cx="' + x(n - 1) + '" cy="' + y(p.t) + '" r="5.5" fill="' + tempColor(p.t) + '"/>';
  el.innerHTML = '<svg viewBox="0 0 ' + W + " " + H + '" style="width:100%" role="img" aria-label="Temperature and humidity over the last 2 minutes">' + g + "</svg>";
}

/* Status line: a coloured word (LIVE, PAUSED or OFFLINE) followed by the details. */
function setStatus(word, kind, text) {
  const s = $("status"), c = document.createElement("span");
  s.textContent = "";
  c.className = "chip " + kind;
  c.textContent = word;
  s.append(c, " " + text);
}

let timer = null, request = 0;
async function poll() {
  clearTimeout(timer);
  const mine = ++request, asked = mode;
  try {
    const r = await fetch("/reading?mode=" + asked, {cache: "no-store"});
    const body = Array.from(new Uint8Array(await r.arrayBuffer()));
    if (mine !== request) return;
    if (r.ok) {
      packet = body; packetMode = asked;
      const cycles = +r.headers.get("X-Cycles");
      const real = r.headers.get("X-Source") === "DHT11";
      const age = +r.headers.get("X-Age") || 0;
      stale = real && age >= 6; /* the sensor missed its last few reads: this value is old */
      $("source").innerHTML = !real ? '<span class="chip warn">Simulated</span>'
        : stale ? '<span class="chip warn">Real DHT11, last reading ' + age + " s ago</span>"
        : '<span class="chip ok">Real DHT11</span>';
      $("size").textContent = body.length;
      $("sizenote").textContent = asked === "none" ? body.length + " message bytes, no nonce"
                                                   : (body.length - 6) + " message + 6 nonce";
      $("time").textContent = cycles ? fmt(cycles / 240, 1) + " \u00b5s" : "none";
      $("timenote").textContent = cycles ? fmt(cycles) + " cycles at 240 MHz" : "nothing is encrypted";
      setStatus("LIVE", "ok", "Last updated " + new Date().toLocaleTimeString());
      const d = decode();
      if (d && d.reading && !stale) { /* an old value is not new data, so it stays off the graph */
        hist.push({t: d.reading.t, h: d.reading.h});
        if (hist.length > MAXN) hist.shift();
      }
      render();
      drawGraph();
    } else {
      setStatus("PAUSED", "warn", printable(body));
    }
  } catch (e) {
    if (mine !== request) return;
    setStatus("OFFLINE", "no", "Lost contact with the board, retrying...");
  }
  timer = setTimeout(poll, 2000);
}

document.querySelectorAll("button[data-mode]").forEach(b => b.onclick = () => {
  mode = b.dataset.mode;
  document.querySelectorAll("button[data-mode]").forEach(x => x.classList.toggle("on", x === b));
  packet = null;
  poll();
});
document.querySelector(".scale .track").style.background = tempGradient();
$("key").value = DEMO_KEY;
$("key").oninput = render;
$("good").onclick = () => { $("key").value = DEMO_KEY; render(); };
$("break").onclick = () => {
  const v = $("key").value.trim() || DEMO_KEY;
  $("key").value = v.slice(0, -1) + (v.slice(-1) === "0" ? "1" : "0");
  render();
};
$("clear").onclick = () => { hist = []; drawGraph(); };
render();
drawGraph();
poll();
</script>
</body>
</html>
)HTML";
