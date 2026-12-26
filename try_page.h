/* The "try your own message" page. The board encrypts what you type with a fresh random key. */
#pragma once

static const char TRY_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Try your own message | HIGHT on ESP32-S3</title>
<script>try{var t=localStorage.getItem("theme");if(t)document.documentElement.dataset.theme=t}catch(e){}</script>
<link rel="stylesheet" href="/app.css">
<style>
  #text { width:min(100%, 480px); }
  .row2 { display:flex; flex-wrap:wrap; gap:8px; align-items:center; margin:10px 0; }
  .blocks { display:flex; flex-wrap:wrap; gap:6px; margin:6px 0; }
  .blocks span { font:15px Consolas, monospace; background:var(--soft); padding:4px 8px; border-radius:7px; }
  .lab { color:var(--dim); font-size:.8rem; font-weight:700; letter-spacing:.06em; text-transform:uppercase; margin-top:14px; }
  .stats { display:flex; flex-wrap:wrap; gap:10px; margin-top:14px; }
  .stat { background:var(--soft); border-radius:10px; padding:8px 14px; }
  .stat .k { color:var(--dim); font-size:.8rem; }
  .stat .v { font-size:1.2rem; font-weight:700; }
</style>
</head>
<body>
<main>
  <h1>Try your own message</h1>
  <div class="dim">Type something and the board locks it with HIGHT. This is a demo over plain HTTP, so do not type anything secret.</div>

  <section class="card">
    <div class="row2">
      <input type="text" id="text" maxlength="64" value="HIGHT Cipher on ESP32 S3" aria-label="Message to encrypt">
      <button id="go">Encrypt on the board</button>
    </div>
    <div class="dim small">1 to 64 bytes. A new random key is made for every press, so the counter can safely start at zero each time.</div>
  </section>

  <section class="card" id="out" style="display:none">
    <h2>What the board did</h2>
    <div class="lab">Your message, in 8-byte blocks</div>
    <div class="blocks" id="plainBlocks"></div>
    <div class="lab">Random key it used (16 bytes)</div>
    <code id="key"></code>
    <div class="lab">Ciphertext, in 8-byte blocks</div>
    <div class="blocks" id="cipherBlocks"></div>
    <div class="stats">
      <div class="stat"><div class="k">Message size</div><div class="v" id="size"></div></div>
      <div class="stat"><div class="k">Board time</div><div class="v" id="cycles"></div></div>
      <div class="stat"><div class="k">Decrypts back to the original</div><div class="v" id="ok"></div></div>
    </div>
    <p class="dim small" id="note"></p>
  </section>

  <section class="card">
    <h2>Try this</h2>
    <ul class="dim">
      <li>Press the button twice with the same text. The key and the ciphertext both change.</li>
      <li>Type one letter. The ciphertext is one byte long, because counter mode does not pad.</li>
      <li>Change a single letter and press again. Nothing about the output looks related, because the key is new each time.</li>
    </ul>
  </section>
</main>
<script src="/app.js"></script>
<script>
const hexOf = s => Array.from(new TextEncoder().encode(s)).map(b => b.toString(16).padStart(2, "0")).join("");
const blocks = h => (h.match(/.{1,16}/g) || []).map(b => "<span>" + b + "</span>").join("");

async function encrypt() {
  const text = $("text").value;
  $("go").disabled = true;
  try {
    const r = await fetch("/encrypt", {method: "POST", body: new URLSearchParams({text})});
    if (!r.ok) { alert(await r.text()); return; }
    const d = await r.json(), x = d.results[0];
    $("out").style.display = "";
    $("plainBlocks").innerHTML = blocks(hexOf(text));
    $("key").textContent = d.key;
    $("cipherBlocks").innerHTML = blocks(x.cipher);
    $("size").textContent = x.cipher.length / 2 + " bytes";
    $("cycles").textContent = fmt(x.cycles) + " cycles (" + fmt(x.cycles / 240, 1) + " \u00b5s)";
    $("ok").innerHTML = x.ok ? '<span class="pass">yes</span>' : '<span class="fail">no</span>';
    $("note").textContent = "The time includes setting up the key. The message was decrypted on the board to check it comes back exactly.";
  } catch (e) {
    alert("Lost contact with the board.");
  } finally {
    $("go").disabled = false;
  }
}
$("go").onclick = encrypt;
</script>
</body>
</html>
)HTML";
