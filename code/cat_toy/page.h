// Made by code/make_page.py from docs/remote/index.html. Change that file, not this one.
#pragma once
#include <Arduino.h>

static const char PAGE[] PROGMEM = R"PAGE(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="author" content="Sohaib-Z">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Cat toy remote</title>
<style>
:root { --ink: #23172f; --panel: #33244a; --soft: #c9bdd6; --hot: #fa9434; }
* { box-sizing: border-box; }
body { margin: 0; background: var(--ink); color: #f5eefa; font: 400 17px/1.5 system-ui, sans-serif; }
main { max-width: 460px; margin: 0 auto; padding: 26px 20px 40px; }
h1 { font-size: 1.55rem; line-height: 1.2; margin: 0 0 4px; min-height: 1.2em; }
p { margin: 0; color: var(--soft); }
button { font: 600 1.05rem system-ui, sans-serif; border: 0; border-radius: 26px; min-height: 52px; padding: 0 24px; background: #fff; color: var(--ink); cursor: pointer; }
button:disabled { opacity: .4; }
button.quiet { background: var(--panel); color: #fff; }
:focus-visible { outline: 3px solid var(--hot); outline-offset: 2px; }
.go { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 22px 0; }
.go button:first-child { grid-column: 1 / -1; }
dl.numbers { display: grid; grid-template-columns: repeat(4, 1fr); margin: 0 0 24px; }
dl.numbers div { display: flex; flex-direction: column-reverse; }
dt { color: var(--soft); } dd { margin: 0; }
.numbers dd { font-size: 1.4rem; font-weight: 600; font-variant-numeric: tabular-nums; }
h2 { font-size: 1.05rem; margin: 24px 0 6px; }
.likes div { display: grid; grid-template-columns: 90px 1fr; align-items: center; min-height: 26px; }
.likes dd { height: 11px; border-radius: 3px; background: var(--panel); }
.likes i { display: block; height: 100%; border-radius: 3px; background: var(--hot); width: 0; transition: width .5s; }
canvas { width: 100%; height: auto; display: block; border-radius: 8px; background: #1a0c3e; margin-top: 8px; }
[hidden] { display: none !important; }
</style>
</head>
<body><main>
<div id="join" hidden><h1>Cat toy remote</h1>
<p>For the Bluetooth version of the toy. Stand near it, press Connect and pick "Cat toy". Your phone asks for the PIN from secrets.h the first time.</p>
<div class="go"><button id="connect">Connect</button></div><p id="problem"></p></div>
<div id="toy" hidden>
<h1 id="doing">Hello</h1><p id="about"></p>
<div class="go"><button id="stop"></button><button class="quiet" id="beep">Make a sound</button><button class="quiet" id="clock">Set its clock</button></div>
<dl class="numbers"><div><dt>battery</dt><dd id="battery"></dd></div><div><dt>games</dt><dd id="rounds"></dd></div><div><dt>swats</dt><dd id="swats"></dd></div><div><dt>edges</dt><dd id="edges"></dd></div></dl>
<h2>What it thinks your cat likes</h2><dl class="likes" id="likes"></dl>
<div id="mapBox" hidden><h2>Its map of your home</h2><canvas id="map" width="512" height="512"></canvas><p style="margin-top:6px">The dock is at the bottom. Orange is a wall, yellow is a ledge, pink is where the cat likes to be.</p></div>
</div></main>
<script>
// One page, two ways to talk. When the toy itself serves it, over Wi-Fi. Anywhere else, over Bluetooth.
const $ = id => document.getElementById(id);
const NAMES = ['scurry', 'zigzag', 'creep', 'peek', 'spin', 'circle', 'tail tease', 'slow', 'medium', 'fast', 'quiet', 'chirp', 'crinkle', 'squeak'];
const ID = n => `7c0b000${n}-6d1f-4c3a-9a55-ca7704000001`;
let toy = null, stopped = false;
const wifi = {
  news: async () => (await fetch('news')).json(),
  tell: async t => { const r = await fetch('do', { method: 'POST', headers: { 'X-Cat-Toy': '1', 'Content-Type': 'text/plain' }, body: t }); if (!r.ok) throw Error(r.status); },
  map: async () => new Uint8Array(await (await fetch('map')).arrayBuffer()),
};
async function bluetooth() {
  const device = await navigator.bluetooth.requestDevice({ filters: [{ services: [ID(1)] }] });
  const service = await (await device.gatt.connect()).getPrimaryService(ID(1));
  const news = await service.getCharacteristic(ID(2)), command = await service.getCharacteristic(ID(3));
  device.addEventListener('gattserverdisconnected', () => { toy = null; $('toy').hidden = true; $('join').hidden = false; $('problem').textContent = 'It went out of range. Move closer and connect again.'; });
  let busy = Promise.resolve();                       // Bluetooth does one thing at a time
  const wait = f => busy = busy.catch(() => {}).then(f);
  return { news: () => wait(async () => JSON.parse(new TextDecoder().decode(await news.readValue()))), tell: t => wait(() => command.writeValue(new TextEncoder().encode(t))), map: null };
}
$('likes').innerHTML = NAMES.map(n => `<div><dt>${n}</dt><dd><i></i></dd></div>`).join('');
const bars = [...document.querySelectorAll('#likes i')];
function show(n) {
  $('doing').textContent = n.doing[0].toUpperCase() + n.doing.slice(1);
  $('about').textContent = n.cat ? 'It can see the cat.' : n.charging ? 'On its pad.' : 'No cat in sight.';
  for (const k of ['rounds', 'swats', 'edges']) $(k).textContent = n[k];
  $('battery').textContent = n.battery + '%';
  n.likes.forEach((v, i) => { bars[i].style.width = v + '%'; });
  stopped = !!n.stopped;
  $('stop').textContent = stopped ? 'Let it play' : 'Send it home';
}
function drawMap(b) {
  const g = $('map').getContext('2d'), s = 8;
  g.clearRect(0, 0, 512, 512);
  for (let r = 0; r < 64; r++) for (let c = 0; c < 64; c++) {
    const v = b[r * 64 + c] << 24 >> 24, cat = b[4096 + (r >> 2) * 16 + (c >> 2)] / 255, x = (63 - r) * s, y = (63 - c) * s;   // forward is up, its left is left
    if (v === 127) g.fillStyle = '#fff0aa'; else if (v > 4) g.fillStyle = '#fa9434'; else if (v < 0) g.fillStyle = cat > .05 ? `rgb(206 54 84 / ${.4 + cat * .6})` : 'rgb(130 80 160 / .55)'; else continue;
    g.fillRect(x, y, s - 1, s - 1);
  }
}
async function start(t) {
  toy = t; $('join').hidden = true; $('toy').hidden = false; $('mapBox').hidden = !t.map;
  const now = () => 'time ' + Math.floor(Date.now() / 1000);
  $('stop').onclick = async () => { await t.tell(stopped ? 'play' : 'stop'); show(await t.news()); };
  $('beep').onclick = () => t.tell('beep');
  $('clock').onclick = async () => { await t.tell(now()); $('about').textContent = 'Its clock is right now, so it knows when it\'s night.'; };
  let n = 0;
  while (toy === t) {
    try { show(await t.news()); if (t.map && n++ % 4 === 0) drawMap(await t.map()); } catch { $('about').textContent = 'It isn\'t answering. Trying again…'; }
    await new Promise(r => setTimeout(r, 1000));
  }
}
$('connect').onclick = async () => {
  if (!navigator.bluetooth) { $('problem').textContent = 'This browser can\'t use Bluetooth. Chrome on Android, Windows or a Mac can. On an iPhone, use the Wi-Fi version.'; return; }
  try { start(await bluetooth()); } catch (e) { if (e.name !== 'NotFoundError') $('problem').textContent = 'That didn\'t work. Is the toy awake and close by?'; }
};
if (/github\.io$/.test(location.hostname) || location.protocol === 'file:' || new URLSearchParams(location.search).has('bluetooth')) $('join').hidden = false; else start(wifi);
</script>
</body></html>
)PAGE";
