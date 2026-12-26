/*
 * Shared look and helpers for the three pages. Served once as /app.css and /app.js,
 * so every page stays small and the menu is identical everywhere.
 */
#pragma once

static const char APP_CSS[] PROGMEM = R"CSS(
:root { --bg:#f3f5f9; --card:#fff; --ink:#16202e; --dim:#5b6678; --line:#dfe4ec; --soft:#eef2f9;
        --accent:#2563eb; --good:#059669; --bad:#dc2626; --amber:#d97706;
        --shadow:0 1px 2px rgba(20,30,50,.06), 0 4px 14px rgba(20,30,50,.05); }
@media (prefers-color-scheme: dark) {
  :root:not([data-theme="light"]) { --bg:#10141b; --card:#1a202a; --ink:#e8ebf0; --dim:#9aa4b5;
          --line:#2c3441; --soft:#222a36; --shadow:none; --amber:#f59e0b; } }
:root[data-theme="dark"] { --bg:#10141b; --card:#1a202a; --ink:#e8ebf0; --dim:#9aa4b5;
          --line:#2c3441; --soft:#222a36; --shadow:none; --amber:#f59e0b; }
* { box-sizing:border-box; }
body { margin:0; background:var(--bg); color:var(--ink);
       font:17px/1.55 system-ui, -apple-system, "Segoe UI", sans-serif; }
.top { position:sticky; top:0; z-index:5; background:var(--card); border-bottom:1px solid var(--line); }
.top .in { max-width:1320px; margin:0 auto; padding:12px 24px; display:flex; flex-wrap:wrap;
           align-items:center; gap:8px 18px; }
.brand { font-weight:700; line-height:1.2; font-size:1.1rem; }
.brand small { display:block; font-weight:400; color:var(--dim); font-size:.78rem; }
nav { display:flex; gap:6px; flex-wrap:wrap; align-items:center; margin-left:auto; }
nav button { padding:6px 14px; margin-left:8px; font-size:.9rem; }
nav a { padding:8px 16px; border-radius:999px; color:var(--dim); text-decoration:none; font-weight:600; }
nav a:hover { background:var(--soft); }
nav a.on { background:var(--accent); color:#fff; }
.net { flex-basis:100%; font-size:.9rem; color:var(--dim); }
.net b { color:var(--ink); }
main { max-width:1320px; margin:0 auto; padding:20px 24px 80px; }
h1 { font-size:1.8rem; margin:6px 0 4px; }
h2 { font-size:1.25rem; margin:0 0 8px; }
p { margin:8px 0; }
.dim { color:var(--dim); }
.small { font-size:.88rem; }
.card { background:var(--card); border:1px solid var(--line); border-radius:14px; padding:16px 18px;
        margin:14px 0; box-shadow:var(--shadow); overflow-x:auto; }
.two { display:grid; grid-template-columns:repeat(auto-fit, minmax(320px, 1fr)); gap:0 14px; }
button { font:inherit; font-weight:600; padding:9px 18px; border:0; border-radius:9px;
         background:var(--accent); color:#fff; cursor:pointer; }
button.ghost { background:transparent; color:var(--accent); border:1.5px solid var(--accent); }
button:disabled { opacity:.5; cursor:default; }
input, select { font:inherit; padding:8px 10px; border:1px solid var(--line); border-radius:9px;
                background:var(--card); color:var(--ink); }
table { border-collapse:collapse; width:100%; margin-top:8px; }
th, td { padding:6px 12px 6px 0; text-align:right; border-bottom:1px solid var(--line); white-space:nowrap; }
th:first-child, td:first-child { text-align:left; }
th { color:var(--dim); font-weight:600; font-size:.85rem; }
code, .mono { font-family:Consolas, "Courier New", monospace; }
code { word-break:break-all; white-space:normal; }
.pass { color:var(--good); font-weight:700; }
.fail { color:var(--bad); font-weight:700; }
.chip { display:inline-block; padding:2px 10px; border-radius:999px; font-size:.8rem; font-weight:600;
        background:var(--soft); color:var(--dim); }
.chip.ok { background:rgba(5,150,105,.14); color:var(--good); }
.chip.warn { background:rgba(217,119,6,.16); color:var(--amber); }
.chip.no { background:rgba(220,38,38,.14); color:var(--bad); }
)CSS";

static const char APP_JS[] PROGMEM = R"JS(
const $ = id => document.getElementById(id);
const fmt = (v, d = 0) => (v === null || v === undefined || !isFinite(v)) ? "-"
  : Number(v).toLocaleString("en-US", {maximumFractionDigits: d, minimumFractionDigits: d});
const row = (cells, tag = "td") => "<tr>" + cells.map(c => "<" + tag + ">" + c + "</" + tag + ">").join("") + "</tr>";

/* Temperature colour: blue at 14 C and below, red at 30 C and above, sweeping through green and amber. */
function tempColor(t) {
  const k = Math.max(0, Math.min(1, (t - 14) / 16));
  return "hsl(" + Math.round(218 * (1 - k)) + ",78%,44%)";
}
function tempGradient() {
  const stops = [];
  for (let i = 0; i <= 8; i++) stops.push(tempColor(14 + 16 * i / 8) + " " + (i * 12.5) + "%");
  return "linear-gradient(90deg," + stops.join(",") + ")";
}
function tempWord(t) {
  return t <= 14 ? "Cold" : t < 20 ? "Cool" : t <= 26 ? "Comfortable" : t < 30 ? "Warm" : "Hot";
}

/* The menu, shared by all pages. */
(function () {
  const pages = [["/", "Live sensor"], ["/bench", "Benchmarks"], ["/try", "Try your own message"]];
  const here = location.pathname === "/sensor" ? "/" : location.pathname;
  const links = pages.map(p => '<a href="' + p[0] + '"' + (p[0] === here ? ' class="on"' : "") + ">" + p[1] + "</a>").join("");
  document.body.insertAdjacentHTML("afterbegin",
    '<header class="top"><div class="in"><div class="brand">HIGHT on ESP32-S3' +
    "<small>A lightweight cipher running on a small board</small></div><nav>" + links +
    '<button class="ghost" id="theme" title="Switch between light and dark"></button></nav>' +
    '<div class="net" id="net">Checking the network...</div></div></header>');

  /* Light or dark. Follows the computer by default; the button overrides it and is remembered. */
  const root = document.documentElement;
  const isDark = () => root.dataset.theme ? root.dataset.theme === "dark" : matchMedia("(prefers-color-scheme: dark)").matches;
  const label = () => { $("theme").textContent = isDark() ? "Light mode" : "Dark mode"; };
  label();
  $("theme").onclick = () => {
    root.dataset.theme = isDark() ? "light" : "dark";
    try { localStorage.setItem("theme", root.dataset.theme); } catch (e) {}
    label();
  };
  /* Which network is this page coming through? Asked once when the page loads. */
  fetch("/net", {cache: "no-store"}).then(r => r.json()).then(n => {
    $("net").innerHTML = n.own
      ? "<b>The board's own Wi-Fi</b> at " + n.ip + ". Your laptop is on this network, so it has no internet. That is normal."
      : "<b>Your phone hotspot</b>, board at " + n.ip + ". Signal " + n.rssi + " dBm (" +
        (n.rssi > -60 ? "strong" : n.rssi > -75 ? "fair" : "weak") + ").";
  }).catch(() => { $("net").textContent = "Network: unknown"; });
})();
)JS";
