// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
import { THREE, loadModel, meshFor, makeStage, heatColour, still, fixRepoLinks } from './kit.js';
import { loadBrain, MOTIONS, PACES, NOISES } from './brain.js';
import { buildHouse, buildCat } from './house.js';

const $ = id => document.getElementById(id);
fixRepoLinks();

const stage = makeStage($('house'), { fov: 30, background: '#b9d4c9', shadow: 1400 });
const { renderer, scene, camera, sun, resize } = stage;
scene.fog = new THREE.Fog('#b9d4c9', 7000, 17000);
const orbit = new THREE.OrbitControls(camera, renderer.domElement);
Object.assign(orbit, { enableDamping: true, dampingFactor: 0.08, minDistance: 420, maxDistance: 13000, maxPolarAngle: 1.42, zoomSpeed: 0.8 });
orbit.touches = { ONE: THREE.TOUCH.ROTATE, TWO: THREE.TOUCH.DOLLY_PAN };

const [brain, parts] = await Promise.all([loadBrain(), loadModel()]);

// ---------------------------------------------------------------- the toy and its dock, from the real 3D files
const toy = new THREE.Group(), toyBody = new THREE.Group(), wheels = [], tail = new THREE.Group();
toy.add(toyBody);
toyBody.rotation.z = Math.PI / 2;                         // the 3D files face -y, the program faces +x
const HIDDEN = /insert|screws|deck|battery|pods|motors|main_board|charger|boost|amplifier|motion|driver|speaker|servo|drop_|belly|socket|nut|switch|base/;
const dock = new THREE.Group(), dockBody = new THREE.Group();
dock.add(dockBody);
dockBody.rotation.z = Math.PI / 2;                        // its mouth faces the room
const at = parts.find(p => p.id === 'dock.body').m;
for (const p of parts) {
  if (p.id.startsWith('robot.')) {
    if (HIDDEN.test(p.id) && p.id !== 'robot.base') continue;
    const m = meshFor(p);
    if (/wheels/.test(p.id)) {
      const hub = new THREE.Group(), side = p.m[12] > 0 ? 1 : -1;
      hub.position.set(p.m[12], p.m[13], p.m[14]);
      m.position.set(0, 0, 0); hub.add(m); toyBody.add(hub); wheels.push({ hub, side });
    } else if (/tail/.test(p.id)) { m.position.x -= 0; m.position.y -= 44.5; tail.add(m); }
    else toyBody.add(m);
  } else if (/dock\.(body|tower_back|beacons|dock_cover)/.test(p.id)) {
    const m = meshFor(p);
    m.position.x -= at[12]; m.position.y -= at[13];
    dockBody.add(m);
  }
}
tail.position.set(0, 44.5, 0);
toyBody.add(tail);
scene.add(toy, dock);

// Eyes to go with the face, so you can see which way it's looking from across the room
const lamp = new THREE.PointLight('#ffd9a0', 0, 700, 1.6);
toy.add(lamp);

const cat = buildCat();
scene.add(cat);
for (const o of [toy, cat, dock]) o.traverse(m => { if (m.isMesh) m.receiveShadow = true; });

// ---------------------------------------------------------------- what the toy believes, in heat colours
const hot = t => new THREE.Color(...heatColour(t).map(v => v / 255)).convertSRGBToLinear();
const beliefs = new THREE.Group();
scene.add(beliefs);
const mapCanvas = Object.assign(document.createElement('canvas'), { width: 1024, height: 1024 }), mapInk = mapCanvas.getContext('2d');
const mapTexture = new THREE.CanvasTexture(mapCanvas);
mapTexture.colorSpace = THREE.SRGBColorSpace;
const mapPlane = new THREE.Mesh(new THREE.PlaneGeometry(9600, 9600), new THREE.MeshBasicMaterial({ map: mapTexture, transparent: true, depthWrite: false }));
mapPlane.position.set(3600, 0, 9);                        // the dock is near one edge of the map
const mapHolder = new THREE.Group();
mapHolder.add(mapPlane);
beliefs.add(mapHolder);
const ghost = new THREE.Group();
ghost.add(new THREE.Mesh(new THREE.RingGeometry(92, 106, 48), new THREE.MeshBasicMaterial({ color: hot(0.5), transparent: true, opacity: 0.95, depthWrite: false })));
const arrow = new THREE.Mesh(new THREE.ShapeGeometry(new THREE.Shape([[106, -26], [150, 0], [106, 26]].map(p => new THREE.Vector2(...p)))), ghost.children[0].material);
ghost.add(arrow);
ghost.position.z = 12;
beliefs.add(ghost);
const beams = [0, 1, 2].map(() => {
  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.BufferAttribute(new Float32Array(9), 3));
  g.setAttribute('color', new THREE.BufferAttribute(new Float32Array([...hot(0.75).toArray(), 0.65, ...hot(0.6).toArray(), 0.04, ...hot(0.6).toArray(), 0.04]), 4));
  const m = new THREE.Mesh(g, new THREE.MeshBasicMaterial({ vertexColors: true, transparent: true, side: THREE.DoubleSide, depthWrite: false }));
  m.frustumCulled = false;
  beliefs.add(m);
  return m;
});
const catGuess = new THREE.Mesh(new THREE.RingGeometry(190, 214, 56), new THREE.MeshBasicMaterial({ color: hot(0.85), transparent: true, opacity: 0.9, depthWrite: false }));
catGuess.position.z = 13;
beliefs.add(catGuess);

function drawMap() {
  const map = brain.map(), likes = brain.catMap(), s = 16;
  mapInk.clearRect(0, 0, 1024, 1024);
  for (let r = 0; r < 64; r++) for (let c = 0; c < 64; c++) {
    const v = map[r * 64 + c], l = likes[(r >> 2) * 16 + (c >> 2)] / 255;
    if (!v && l < 0.05) continue;
    // Clear floor is a small dot, a wall fills its square, and a ledge glows.
    const wall = v > 4, ledge = v === 127;
    const t = ledge ? 1 : wall ? 0.7 : 0.22 + l * 0.5, a = ledge ? 1 : wall ? Math.min(0.9, 0.4 + v / 50) : Math.min(0.85, 0.35 + -v / 60 + l * 0.4);
    const size = ledge ? 13 : wall ? 12 : 3.5 + 4 * Math.min(1, -Math.min(v, 0) / 30 + l);
    const [R, G, B] = heatColour(t);
    mapInk.fillStyle = `rgb(${R} ${G} ${B} / ${a})`;
    mapInk.beginPath(); mapInk.roundRect(c * s + (s - size) / 2, (63 - r) * s + (s - size) / 2, size, size, wall ? 2 : size / 2); mapInk.fill();
  }
  mapTexture.needsUpdate = true;
  const m = $('map').getContext('2d');
  m.fillStyle = '#1a0c3e'; m.fillRect(0, 0, 256, 256);
  m.save(); m.translate(128, 128); m.rotate(-Math.PI / 2); m.translate(-128, -128);    // dock at the bottom, like a phone map
  m.drawImage(mapCanvas, 0, 0, 256, 256); m.drawImage(mapCanvas, 0, 0, 256, 256);
  m.restore();
}

// ---------------------------------------------------------------- a new house
const shown = { x: 0, y: 0, h: 0 };
let house = null, floor = null, outer = [], seed = 0, info = null, view = 'toy', swatsAtStart = 0;
function startHouse(n) {
  seed = n;
  brain.start(seed);
  info = brain.house();
  if (house) { scene.remove(house); house.traverse(o => o.geometry?.dispose()); }
  const built = buildHouse(info);
  house = built.group; floor = built.floor; outer = built.outer;
  scene.add(house);
  dock.position.set(info.dockX, info.dockY, 0);
  dock.rotation.z = info.dockHeading;
  mapHolder.position.set(info.dockX, info.dockY, 0);
  mapHolder.rotation.z = info.dockHeading;
  brain.run(1);
  for (let i = 0; i < 1500 && brain.state.mode === 0; i++) brain.run(1);      // skip the wait on the charger
  const s = brain.state;
  Object.assign(shown, { x: s.x, y: s.y, h: s.heading });
  cat.position.set(s.catX, s.catY, 0); cat.rotation.z = s.catHeading;
  drawMap();
}

// ---------------------------------------------------------------- the camera
function look(which, jump = false) {
  view = which;
  mapPlane.material.opacity = which === 'toy' ? 0.5 : 0.95;
  document.querySelectorAll('[data-view]').forEach(b => b.setAttribute('aria-pressed', b.dataset.view === which));
  const s = brain.state;
  if (which === 'toy') {
    orbit.target.set(s.x, s.y, 60);
    const azimuth = Math.atan2((info.y0 + info.y1) / 2 - s.y, (info.x0 + info.x1) / 2 - s.x) - 0.75;     // from the middle of the house
    const d = innerWidth < 700 ? 1500 : 1250; camera.position.set(s.x + d * Math.cos(azimuth), s.y + d * Math.sin(azimuth), d * 0.62); }
  else { const cx = (info.x0 + info.x1) / 2, cy = (info.y0 + info.y1) / 2; orbit.target.set(cx, cy, 0); const d = innerWidth < 700 ? 16500 : 13600; camera.position.set(cx - d * 0.10, cy - d * 0.52, d * 0.80); scene.fog.near = 14000; scene.fog.far = 26000; }
  if (which === 'toy') { scene.fog.near = 7000; scene.fog.far = 17000; }
  orbit.update();
}
function offset() {                                       // keep the toy clear of the words
  const w = canvas.clientWidth, h = canvas.clientHeight;
  if (view === 'toy' && w > 700) camera.setViewOffset(w, h, -w * 0.13, -h * 0.06, w, h);
  else camera.setViewOffset(w, h, 0, view === 'toy' ? -h * 0.05 : -h * 0.03, w, h);
}

// ---------------------------------------------------------------- dragging the cat or the toy
const ray = new THREE.Raycaster(), ground = new THREE.Plane(new THREE.Vector3(0, 0, 1), 0), spot = new THREE.Vector3();
let holding = null, moved = 0;
const aim = e => { const r = renderer.domElement.getBoundingClientRect(); ray.setFromCamera(new THREE.Vector2((e.clientX - r.left) / r.width * 2 - 1, 1 - (e.clientY - r.top) / r.height * 2), camera); };
const inside = p => ({ x: Math.min(info.x1 - 220, Math.max(info.x0 + 220, p.x)), y: Math.min(info.y1 - 220, Math.max(info.y0 + 220, p.y)) });
const canvas = renderer.domElement;
canvas.addEventListener('pointerdown', e => {
  aim(e);
  const onCat = ray.intersectObject(cat, true).length, onToy = ray.intersectObject(toy, true).length;
  holding = onToy ? 'toy' : onCat ? 'cat' : null;
  if (!holding) return;
  orbit.enabled = false;
  canvas.setPointerCapture(e.pointerId);
  if (holding === 'toy') brain.lift(true);
}, true);
canvas.addEventListener('pointermove', e => {
  aim(e);
  if (!holding) { canvas.style.cursor = ray.intersectObject(cat, true).length || ray.intersectObject(toy, true).length ? 'grab' : ''; return; }
  canvas.style.cursor = 'grabbing';
  if (!ray.ray.intersectPlane(ground, spot)) return;
  const p = inside(spot);
  if (holding === 'cat') brain.moveCat(p.x, p.y); else brain.putDown(p.x, p.y);
});
const letGo = () => { if (holding === 'toy') brain.lift(false); if (holding) say(holding === 'cat' ? '' : 'It knows it was picked up, so it no longer trusts its map.'); holding = null; orbit.enabled = true; canvas.style.cursor = ''; };
canvas.addEventListener('pointerup', letGo);
canvas.addEventListener('pointercancel', letGo);

// ---------------------------------------------------------------- the instruments
const heatCanvas = $('heat'), heatInk = heatCanvas.getContext('2d'), heatPixels = heatInk.createImageData(32, 24);
function drawHeat() {
  const h = brain.heat();
  for (let i = 0; i < 768; i++) { const [r, g, b] = heatColour((h[i] - 19.5) / 15); heatPixels.data.set([r, g, b, 255], i * 4); }
  heatInk.putImageData(heatPixels, 0, 0);
}
const rows = [];
function makeBars() {
  const groups = [['How it moves', MOTIONS], ['How fast', PACES], ['What it plays', NOISES]];
  let i = 0;
  for (const [title, names] of groups) {
    const box = document.createElement('div');
    box.innerHTML = `<h4>${title}</h4>`;
    const list = document.createElement('dl');
    for (const n of names) {
      const row = document.createElement('div');
      row.innerHTML = `<dt>${n}</dt><dd><i></i><b></b></dd>`;
      list.append(row);
      rows[i++] = { bar: row.querySelector('i'), tick: row.querySelector('b'), row };
    }
    box.append(list);
    $('likes').append(box);
  }
}
makeBars();
function drawLikes() {
  const { guess, truth } = brain.opinions(), s = brain.state;
  const now = s.rounds || s.mode === 4 ? [s.motion, 7 + s.pace, 10 + s.noise] : [];
  guess.forEach((v, i) => {
    rows[i].bar.style.width = `${Math.round(Math.min(1, v * 1.15) * 100)}%`;
    rows[i].bar.style.background = `rgb(${heatColour(0.3 + v * 0.75).join(' ')})`;
    rows[i].tick.style.left = `${Math.round(Math.min(1, truth[i] * 1.15) * 100)}%`;
    rows[i].row.classList.toggle('now', s.mode === 4 && now.includes(i));
  });
}
const SAID = { 'sneaking up': 'It has spotted something warm, about the size of a cat.', 'watching the cat': 'It sits still and watches. That\'s how it finds out if the cat liked that.', 'backing away from a ledge': 'The floor was gone, so it stopped before a wheel got there.', charging: 'Parked on the pad and charging.', 'picked up': 'Held in the air, so every motor is off.', 'driving in': 'Following the dock\'s middle light, slowly.', jammed: 'A wheel was stuck, so it cut the power and waits.' };
let note = '', noteUntil = 0;
function say(t) { note = t; noteUntil = performance.now() + 6000; }
function words() {
  const s = brain.state, doing = brain.doing();
  let d = doing[0].toUpperCase() + doing.slice(1);
  if (doing === 'playing') d = `Playing: ${['slow', 'medium', 'fast'][s.pace]} ${MOTIONS[s.motion]}${s.noise ? ' with a ' + NOISES[s.noise] : ', no sound'}`;
  if ($('doing').textContent !== d) $('doing').textContent = d;
  const extra = performance.now() < noteUntil ? note : SAID[doing] || '';
  if ($('why').textContent !== extra) $('why').textContent = extra;
  $('battery').textContent = `${Math.round(s.battery)}%`;
  $('rounds').textContent = s.rounds;
  $('swats').textContent = s.swats;
  const m = Math.floor(s.seconds / 60);
  $('clock').textContent = m < 60 ? `${m} min` : `${Math.floor(m / 60)} h ${m % 60} min`;
  $('saw').textContent = s.sees ? `That blob is the cat, about ${(s.catDistance / 1000).toFixed(1)} m away.` : 'No cat in sight.';
}

// ---------------------------------------------------------------- sound
let audio = null;
function playSound() {
  if (!audio || speed > 8) return;
  const data = brain.sound(1.3), b = audio.createBuffer(1, data.length, 16000);
  b.copyToChannel(data, 0);
  const n = audio.createBufferSource(), g = audio.createGain();
  g.gain.value = 0.5; n.buffer = b; n.connect(g).connect(audio.destination); n.start();
}
$('sound').onclick = () => {
  if (audio) { audio.close(); audio = null; } else { audio = new AudioContext(); }
  $('sound').setAttribute('aria-pressed', !!audio);
};

// ---------------------------------------------------------------- buttons
let speed = 1;
document.querySelectorAll('[data-speed]').forEach(b => b.onclick = () => {
  speed = +b.dataset.speed;
  document.querySelectorAll('[data-speed]').forEach(o => o.setAttribute('aria-pressed', o === b));
});
document.querySelectorAll('[data-view]').forEach(b => b.onclick = () => look(b.dataset.view));
$('beliefs').onchange = e => { beliefs.visible = e.target.checked; };
$('truth').onchange = e => $('likes').classList.toggle('truth', e.target.checked);
const nearStairs = () => { const s = info.stairs[0]; return { x: s.x0 < 10 ? s.x1 + 420 : s.x0 - 420, y: (s.y0 + s.y1) / 2 }; };
const TRY = {
  cat() { const s = brain.state, a = s.heading; const p = inside({ x: s.x + 900 * Math.cos(a), y: s.y + 900 * Math.sin(a) }); brain.moveCat(p.x, p.y); say('The cat is right in front of it now.'); },
  stairs() { const p = nearStairs(); brain.lift(true); brain.run(20); brain.putDown(p.x, p.y); brain.lift(false); look('toy'); say('Those are open stairs. Watch the yellow squares appear on its map.'); },
  home() { brain.setBattery(0.09); say('Its battery is nearly empty, so it heads for the dock.'); },
  house() { startHouse(1 + Math.floor(Math.random() * 9000)); look(view); say('A new house, a new cat with new tastes, and an empty map.'); },
};
document.querySelectorAll('[data-try]').forEach(b => b.onclick = () => TRY[b.dataset.try]());
addEventListener('keydown', e => { if (e.target.closest('button, input, a')) return; if (e.key === ' ') { e.preventDefault(); paused = !paused; } });

// ---------------------------------------------------------------- go
let paused = false, last = 0, due = 0, frame = 0, onScreen = true;
new IntersectionObserver(e => { onScreen = e[0].isIntersecting; }).observe(canvas);
const turnTo = (from, to, k) => from + Math.atan2(Math.sin(to - from), Math.cos(to - from)) * k;

export function tick(ms) {
  const dt = Math.min(0.05, (ms - last) / 1000);
  last = ms;
  resize();
  offset();
  const s = brain.state;
  if (!paused) {
    due += dt * 50 * speed;
    const n = Math.min(Math.floor(due), 400);
    due = Math.min(due - n, 1);
    if (n > 0) { brain.run(n); if (s.sound) playSound(); }
    if (holding === 'toy') brain.lift(true);
  }
  const k = speed > 8 ? 1 : 1 - Math.exp(-dt * 28);
  const px = shown.x, py = shown.y;
  shown.x += (s.x - shown.x) * k; shown.y += (s.y - shown.y) * k; shown.h = turnTo(shown.h, s.heading, k);
  toy.position.set(shown.x, shown.y, s.held ? 180 : s.parked ? 2 : 0);
  toy.rotation.z = shown.h;
  for (const w of wheels) w.hub.rotation.x += (w.side > 0 ? s.left : s.right) * dt * 22 * (speed > 8 ? 0 : 1);
  tail.rotation.z = turnTo(tail.rotation.z, (s.tail - 90) * Math.PI / 180, Math.min(1, dt * 20));
  cat.position.x += (s.catX - cat.position.x) * k; cat.position.y += (s.catY - cat.position.y) * k;
  cat.rotation.z = turnTo(cat.rotation.z, s.catHeading, k);
  cat.animate(still ? 0.0001 : dt, s);

  if (view === 'toy' && holding !== 'toy') { const dx = shown.x - px, dy = shown.y - py; if (Math.hypot(dx, dy) < 3000) { orbit.target.x += dx; orbit.target.y += dy; camera.position.x += dx; camera.position.y += dy; } }
  if (orbit.enabled) orbit.update();
  for (const w of outer) w.g.visible = view !== 'toy' || (camera.position.x - w.x) * w.nx + (camera.position.y - w.y) * w.ny > 0;   // never look at the back of a wall
  sun.target.position.copy(view === 'toy' ? orbit.target : new THREE.Vector3((info.x0 + info.x1) / 2, (info.y0 + info.y1) / 2, 0));
  sun.position.copy(sun.target.position).add(new THREE.Vector3(-1500, -2100, 3600));
  const reach = view === 'toy' ? 1700 : 4600, sc = sun.shadow.camera;
  if (sc.right !== reach) { sc.left = sc.bottom = -reach; sc.right = sc.top = reach; sc.updateProjectionMatrix(); }

  if (beliefs.visible) {
    ghost.position.x = s.thinkX; ghost.position.y = s.thinkY; ghost.rotation.z = s.thinkHeading;
    catGuess.visible = !!s.sees; catGuess.position.x = s.thinkCatX; catGuess.position.y = s.thinkCatY;
    [[46, 40, 0.716, s.frontL], [57, 19.4, 0, s.frontM], [46, -40, -0.716, s.frontR]].forEach(([f, l, a, d], i) => {
      const c = Math.cos(shown.h), q = Math.sin(shown.h), x = shown.x + f * c - l * q, y = shown.y + f * q + l * c, r = Math.min(d, 1250), p = beams[i].geometry.attributes.position.array;
      p[0] = x; p[1] = y; p[2] = 34;
      [-0.2, 0.2].forEach((w, j) => { p[3 + j * 3] = x + r * Math.cos(shown.h + a + w); p[4 + j * 3] = y + r * Math.sin(shown.h + a + w); p[5 + j * 3] = 34; });
      beams[i].geometry.attributes.position.needsUpdate = true;
      beams[i].visible = !s.held && !s.parked;
    });
  }
  if (frame % 6 === 0) { drawHeat(); words(); }
  if (frame % 20 === 0) { drawLikes(); drawMap(); }
  frame++;
  renderer.render(scene, camera);
}
startHouse(+new URLSearchParams(location.search).get('house') || 1);
look('toy');
$('loading').remove();
window.toyPage = { tick, brain, look, orbit, camera, setSpeed: v => { speed = v; }, startHouse, shown };
if (!new URLSearchParams(location.search).has('still')) renderer.setAnimationLoop(ms => { if (onScreen && !document.hidden) tick(ms); else last = ms; });
