// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
import { THREE, loadModel, meshFor, makeStage, still, fixRepoLinks, repoLink } from './kit.js';
import { describe } from './apart.js';

const $ = id => document.getElementById(id);
fixRepoLinks();
const quiet = new URLSearchParams(location.search).has('still');
const [parts, guide, shop] = await Promise.all([loadModel(), fetch('assets/build.json').then(r => r.json()), fetch('assets/parts.json').then(r => r.json())]);
const steps = guide.steps, V = (x, y, z) => new THREE.Vector3(x, y, z);

// ---------------------------------------------------------------- the workbench: a cutting mat with a 1 cm grid
const { renderer, scene, camera, sun, resize } = makeStage($('bench'), { fov: 30, background: '#1f6b57', shadow: 330 });
const orbit = new THREE.OrbitControls(camera, renderer.domElement);
Object.assign(orbit, { enableDamping: true, dampingFactor: 0.1, minDistance: 60, maxDistance: 1600 });
function cuttingMat() {
  const c = Object.assign(document.createElement('canvas'), { width: 2048, height: 2048 }), g = c.getContext('2d'), px = 2048 / 600;
  g.fillStyle = '#1f6b57'; g.fillRect(0, 0, 2048, 2048);
  for (let i = 0; i <= 60; i++) {
    g.strokeStyle = i % 5 ? 'rgb(207 224 216 / .20)' : 'rgb(207 224 216 / .55)'; g.lineWidth = i % 5 ? 1.5 : 2.5;
    const p = Math.min(2047, Math.max(1, i * 10 * px));
    g.beginPath(); g.moveTo(p, 0); g.lineTo(p, 2048); g.moveTo(0, p); g.lineTo(2048, p); g.stroke();
  }
  g.fillStyle = 'rgb(228 238 232 / .8)'; g.font = '600 26px Atkinson, sans-serif';
  for (let i = 5; i < 60; i += 5) { g.fillText(i, i * 10 * px + 6, 2048 - 10); g.fillText(i, 8, 2048 - i * 10 * px - 8); }
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8;
  const m = new THREE.Mesh(new THREE.PlaneGeometry(600, 600), new THREE.MeshStandardMaterial({ map: t, roughness: 0.95 }));
  m.receiveShadow = true;
  const under = new THREE.Mesh(new THREE.PlaneGeometry(9000, 9000), new THREE.MeshStandardMaterial({ color: '#1a5a49', roughness: 1 }));
  under.position.z = -1; under.receiveShadow = true;
  scene.add(m, under);
}
cuttingMat();

// Everything being built hangs on this, so it can be turned over
const table = new THREE.Group(), wires = new THREE.Group();
scene.add(table); table.add(wires);
const mesh = {}, home = {}, plain = {}, faded = {}, box = {};
for (const p of parts) {
  const m = mesh[p.id] = meshFor(p);
  home[p.id] = m.position.clone();
  plain[p.id] = m.material.color.clone();
  faded[p.id] = plain[p.id].clone().lerp(new THREE.Color('#dfe8e2'), 0.62);
  box[p.id] = new THREE.Box3().setFromObject(m);
  m.visible = false;
  table.add(m);
}

// ---------------------------------------------------------------- work out what's joined to what at every step
const plan = [];
{
  const joined = {}, find = i => { while (joined[i] && joined[i] !== i) i = joined[i]; return i; };
  const members = () => { const g = {}; for (const i of Object.keys(joined)) (g[find(i)] ||= new Set()).add(i); return g; };
  const allWires = [];
  steps.forEach((s, n) => {
    const fresh = new Set(), touched = new Set();
    for (const m of s.moves || []) {
      const on = m.on ?? plan.lastOn;
      if (on) { joined[on] ??= on; touched.add(on); plan.lastOn = on; }
      for (const a of m.add || []) { joined[a] ??= a; fresh.add(a); touched.add(a); joined[find(a)] = find(on); }
    }
    for (const w of s.wires || []) { w.on.forEach(i => { joined[i] ??= i; touched.add(i); }); allWires.push({ ...w, step: n }); }
    for (const i of s.show || []) { touched.add(i); }
    const g = members(), seen = new Set(s.show && !s.wires && !s.moves && n < 58 ? s.show : []);
    if (!seen.size || n >= 58) for (const i of touched) for (const k of g[find(i)] || [i]) seen.add(k);
    if (s.wires || n === 20 || n === 35 || n === 36) for (const i of n < 48 ? ['robot.base', 'robot.deck', 'robot.battery_lid', 'robot.face'] : ['dock.body', 'dock.tower_back']) for (const k of g[find(i)] || []) seen.add(k);
    plan.push({ fresh, seen, open: (n >= 20 && n <= 36) || n === 53 || n === 54, wires: allWires.filter(w => w.on.every(i => seen.has(i))), roots: Object.fromEntries(['robot.base', 'robot.deck', 'robot.battery_lid', 'robot.face', 'dock.body', 'dock.tower_back'].map(i => [i, joined[i] ? find(i) : null])), rootOf: Object.fromEntries([...seen].map(i => [i, joined[i] ? find(i) : i])) });
  });
}
// While wiring, the floors are lifted apart like an open book, so you can see between them
const LIFT = { 'robot.deck': V(0, 0, 46), 'robot.battery_lid': V(0, 0, 84), 'robot.face': V(0, -52, 14), 'dock.tower_back': V(0, 78, 0) };
function shiftOf(p, id) {
  if (!p.open) return V(0, 0, 0);
  for (const k of Object.keys(LIFT)) if (p.roots[k] && p.roots[k] !== p.roots['robot.base'] && p.roots[k] !== p.roots['dock.body'] && p.rootOf[id] === p.roots[k]) return LIFT[k].clone();
  return V(0, 0, 0);
}

// ---------------------------------------------------------------- wires
const COLOURS = { red: '#d8392f', black: '#26242b', blue: '#2f6fd0', yellow: '#f0c22e', green: '#3aa655', white: '#f4f1e8', gray: '#9a9aa2', orange: '#ee8127' };
function wireMesh(w, p, lane) {
  const a = shiftOf(p, w.on[0]), b = shiftOf(p, w.on[1]), n = w.p.length - 1;
  const pts = w.p.map((q, i) => V(...q).add(a.clone().lerp(b, i / n)));
  const spread = V(((lane * 7) % 5 - 2) * 1.1, ((lane * 3) % 5 - 2) * 1.1, 0);
  for (let i = 1; i < n; i++) pts[i].add(spread);
  if (n === 1) {                                         // no route given: let it arch a little, like real wire
    const mid = pts[0].clone().lerp(pts[1], 0.5), len = pts[0].distanceTo(pts[1]);
    mid.z = Math.max(pts[0].z, pts[1].z) + Math.min(16, 4 + len * 0.16); mid.add(spread);
    pts.splice(1, 0, mid);
  }
  const g = new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts, false, 'centripetal'), 40, w.d / 2, 7);
  const m = new THREE.Mesh(g, new THREE.MeshStandardMaterial({ color: COLOURS[w.c] || w.c, roughness: 0.5 }));
  m.castShadow = true;
  m.userData.full = g.index.count;
  m.name = 'wire';
  return m;
}

// ---------------------------------------------------------------- showing a step
let now = 0, acts = [], clock = 0, length = 0, flips = [], from = null, to = null, glide = 1;
const upright = u => new THREE.Quaternion().setFromUnitVectors(V(...u).normalize(), V(0, 0, 1));
const ease = t => t < 0 ? 0 : t > 1 ? 1 : 1 - (1 - t) ** 3;

function showStep(n, jump = false) {
  now = Math.max(0, Math.min(steps.length - 1, n));
  const s = steps[now], p = plan[now];
  for (const id of Object.keys(mesh)) {
    const m = mesh[id];
    m.visible = p.seen.has(id);
    m.userData.at = home[id].clone().add(shiftOf(p, id));
    m.position.copy(m.userData.at);
    m.rotation.z = 0; m.quaternion.setFromRotationMatrix(new THREE.Matrix4().extractRotation(parts.find(q => q.id === id).matrix));
    m.material.color.copy(p.fresh.has(id) || (!s.moves && !s.wires) || (s.show || []).includes(id) ? plain[id] : faded[id]);
    m.material.emissive.set(0);
  }
  while (wires.children.length) { wires.children[0].geometry.dispose(); wires.remove(wires.children[0]); }
  acts = []; flips = []; clock = 0; length = 0;
  // Parts fly in one after another
  let up = [0, 0, 1], t = 0.35;
  const adding = (s.moves || []).filter(m => m.add);
  // If everything goes in from below, start with it upside down
  if (adding.length && adding.every(m => m.from[2] < -0.9) && !s.moves.some(m => m.up)) { up = [0, 0, -1]; flips.push({ at: 0, q: upright(up) }); }
  const focus = new THREE.Box3(), around = new THREE.Box3();
  let side = V(0, 0, 0);
  for (const m of s.moves || []) {
    if (m.up) { up = m.up; if (flips.length && t > 0.4) t += 0.25; flips.push({ at: t, q: upright(up) }); if (flips.length > 1) t += 0.55; }
    if (!m.add) continue;
    const d = V(...m.from).normalize(), wide = Math.max(...m.add.map(i => box[i].getSize(V()).length()));
    const far = Math.min(120, Math.max(34, wide * 1.15));
    m.add.forEach((id, i) => acts.push({ id, start: t + (m.screw ? i * 0.12 : 0), time: m.screw ? 1.1 : 0.85, go: d.clone().multiplyScalar(far), spin: m.screw ? d : null }));
    if (Math.abs(d.dot(V(...up).normalize())) < 0.7) side.add(d);
    t += (m.screw ? 0.75 + m.add.length * 0.12 : 0.62);
    for (const i of m.add) focus.union(box[i].clone().translate(shiftOf(p, i)));
  }
  if (!flips.length) flips.push({ at: 0, q: upright(up) });
  p.wires.forEach((w, i) => {
    const m = wireMesh(w, p, i), fresh = w.step === now;
    wires.add(m);
    if (!fresh) { m.material.color.lerp(new THREE.Color('#dfe8e2'), 0.35); return; }
    acts.push({ wire: m, start: t, time: 0.7 }); t += 0.16;
    m.geometry.computeBoundingBox(); focus.union(m.geometry.boundingBox);
  });
  length = t + 1.2;
  for (const i of s.show || []) focus.union(box[i].clone().translate(shiftOf(p, i)));
  for (const i of p.seen) around.union(box[i].clone().translate(shiftOf(p, i)));
  if (focus.isEmpty()) focus.copy(around);
  wires.visible = true;

  // Sit it on the mat, the last way up it's shown
  const last = flips.at(-1).q, corners = [];
  for (const i of p.seen) { const b = box[i].clone().translate(shiftOf(p, i)); for (const x of [b.min.x, b.max.x]) for (const y of [b.min.y, b.max.y]) for (const z of [b.min.z, b.max.z]) corners.push(V(x, y, z)); }
  flips.forEach(f => { let low = 1e9; const mid = V(0, 0, 0), bb = new THREE.Box3(); for (const c of corners) { const q = c.clone().applyQuaternion(f.q); low = Math.min(low, q.z); bb.expandByPoint(q); } bb.getCenter(mid); f.p = V(-mid.x, -mid.y, -low + (p.fresh.size && !p.wires.length ? 1 : 0)); });

  const c = focus.getCenter(V()).lerp(around.getCenter(V()), 0.35).applyQuaternion(last).add(flips.at(-1).p);
  const R = around.getSize(V()).length() / 2, r = focus.getSize(V()).length() / 2;
  const radius = Math.max(R * 0.86, Math.min(R, r * 1.9), 26);
  const dir = V(0.42, -0.95, 0.86);
  if (s.wires?.some(w => w.on[0].startsWith('dock.'))) dir.set(1.2, -0.05, 0.95);   // look in from the side, between the tower and its back
  if (side.lengthSq() > 0.1) { const k = side.normalize().applyQuaternion(last); dir.set(k.x * 1.15 + 0.3, k.y * 1.15 - 0.12, 0.8); }
  const narrow = Math.max(1, 1.15 / camera.aspect);
  from = { pos: camera.position.clone(), look: orbit.target.clone() };
  to = { pos: c.clone().addScaledVector(dir.normalize(), radius * 3.9 * narrow), look: c };
  glide = jump || still ? 1 : 0;
  if (glide === 1) { camera.position.copy(to.pos); orbit.target.copy(to.look); }
  if (still) clock = length;
  words();
}
function pose(t) {
  let f = flips[0], g = null;
  for (const x of flips) if (t >= x.at) { g = f; f = x; }
  const k = g && g !== f ? ease((t - f.at) / 0.6) : 1;
  table.quaternion.copy(g ? g.q.clone().slerp(f.q, k) : f.q);
  table.position.copy(g ? g.p.clone().lerp(f.p, k) : f.p);
  if (k < 1) table.position.z += Math.sin(k * Math.PI) * 60;
  for (const a of acts) {
    const e = ease((t - a.start) / a.time);
    if (a.wire) { a.wire.geometry.setDrawRange(0, Math.floor(a.wire.userData.full / 42 * e) * 42); a.wire.visible = e > 0; continue; }
    const m = mesh[a.id];
    m.visible = t >= a.start - 0.02;
    m.position.copy(m.userData.at).addScaledVector(a.go, 1 - e);
    if (a.spin && e < 1) { m.quaternion.setFromRotationMatrix(new THREE.Matrix4().extractRotation(parts.find(q => q.id === a.id).matrix)); m.quaternion.premultiply(new THREE.Quaternion().setFromAxisAngle(a.spin, (1 - e) * 14)); }
    m.material.emissive.set('#ff9a3c').multiplyScalar(t < a.start + a.time + 0.7 ? 0.28 * (1 - Math.max(0, t - a.start - a.time) / 0.7) : 0);
  }
}

// ---------------------------------------------------------------- the words beside it
const CHAPTERS = [[0, 'Get the parts ready'], [9, 'Fill the base'], [14, 'Boards and face'], [20, 'Wire it up'], [38, 'Close it up'], [48, 'The dock'], [58, 'Wake it up']];
let done = new Set();
try { done = new Set(JSON.parse(localStorage.getItem('cat-toy-done') || '[]')); } catch { /* private window: it just won't remember */ }
const save = () => { try { localStorage.setItem('cat-toy-done', JSON.stringify([...done])); } catch { /* fine */ } };
function lines(text) {                                    // "• " lines become a list
  const out = document.createDocumentFragment();
  let list = null;
  for (const l of text.split('\n')) {
    if (l.startsWith('• ')) { if (!list) out.append(list = document.createElement('ul')); const li = document.createElement('li'); li.textContent = l.slice(2); list.append(li); }
    else { list = null; const p = document.createElement('p'); p.textContent = l; out.append(p); }
  }
  return out;
}
const DANGER = { 40: 'A lithium battery can catch fire if it\'s wired wrong. Get someone who knows electronics to check your work before this step.', 57: 'Stay with it for the whole first charge.', 59: 'Keep stairs gated the first time, and every time.' };
function words() {
  const s = steps[now];
  $('count').textContent = `Step ${now + 1} of ${steps.length}`;
  $('chapter').textContent = CHAPTERS.filter(c => c[0] <= now).at(-1)[1];
  $('stepTitle').textContent = s.title;
  $('note').replaceChildren(lines(s.note));
  $('danger').textContent = DANGER[now] || ''; $('danger').hidden = !DANGER[now];
  $('toolsHere').textContent = s.tools ? 'You need: ' + s.tools.join(', ').toLowerCase() : '';
  $('done').checked = done.has(now);
  $('back').disabled = now === 0; $('next').disabled = now === steps.length - 1;
  document.querySelectorAll('#track button').forEach((b, i) => { b.classList.toggle('on', i === now); b.classList.toggle('did', done.has(i)); if (i === now) b.setAttribute('aria-current', 'step'); else b.removeAttribute('aria-current'); });
  document.querySelector('#track .on')?.scrollIntoView?.({ block: 'nearest', inline: 'nearest' });
  if (location.hash.startsWith('#step') || now) history.replaceState(null, '', '#step-' + (now + 1));
}
CHAPTERS.forEach(([start, name], c) => {
  const end = CHAPTERS[c + 1]?.[0] ?? steps.length, g = document.createElement('div');
  g.className = 'chapter'; g.style.flexGrow = end - start;
  g.innerHTML = `<span>${name}</span><div></div>`;
  for (let i = start; i < end; i++) {
    const b = document.createElement('button');
    b.title = `${i + 1}. ${steps[i].title}`; b.setAttribute('aria-label', b.title); b.onclick = () => showStep(i);
    g.lastChild.append(b);
  }
  $('track').append(g);
});
$('next').onclick = () => { done.add(now); save(); showStep(now + 1); };
$('back').onclick = () => showStep(now - 1);
$('again').onclick = () => { clock = 0; };
$('done').onchange = e => { e.target.checked ? done.add(now) : done.delete(now); save(); words(); };
addEventListener('keydown', e => {
  if ($('build').hidden || e.target.closest('input')) return;
  if (e.key === 'ArrowRight') { e.preventDefault(); $('next').click(); }
  if (e.key === 'ArrowLeft') { e.preventDefault(); $('back').click(); }
});

// Point at a part to see its name
const ray = new THREE.Raycaster(), tip = $('tip');
renderer.domElement.addEventListener('pointermove', e => {
  const r = renderer.domElement.getBoundingClientRect();
  ray.setFromCamera(new THREE.Vector2((e.clientX - r.left) / r.width * 2 - 1, 1 - (e.clientY - r.top) / r.height * 2), camera);
  const hit = ray.intersectObjects(Object.values(mesh).filter(m => m.visible))[0];
  tip.hidden = !hit;
  if (hit) { tip.textContent = describe(hit.object.name)[0]; tip.style.transform = `translate(${Math.min(e.clientX - r.left + 14, r.width - 190)}px, ${e.clientY - r.top + 14}px)`; }
});
renderer.domElement.addEventListener('pointerleave', () => { tip.hidden = true; });
orbit.addEventListener('start', () => { glide = 1; });

// ---------------------------------------------------------------- shopping
const money = v => '$' + v.toFixed(2);
let kit = 'full', got = new Set();
try { got = new Set(JSON.parse(localStorage.getItem('cat-toy-got') || '[]')); } catch { /* fine */ }
function shopping() {
  const body = $('shopRows'); body.replaceChildren();
  let total = 0, n = 0, have = 0;
  shop.parts.forEach((p, i) => {
    const q = p[kit]; if (!q) return;
    n++; total += q * p.price; if (got.has(p.name)) have++;
    const tr = document.createElement('tr');
    tr.innerHTML = '<td><label class="check"><input type="checkbox"><span></span></label></td><td></td><td></td><td></td>';
    const [a, b, c, d] = tr.children, box = a.querySelector('input');
    a.querySelector('span').textContent = p.name;
    if (p.why) { const s = document.createElement('small'); s.textContent = p.why; a.querySelector('span').append(s); }
    b.textContent = q; c.textContent = money(p.price * q);
    if (p.link) { const l = document.createElement('a'); l.href = p.link; l.textContent = p.shop; l.rel = 'noopener'; d.append(l); } else d.textContent = p.shop;
    box.checked = got.has(p.name); tr.classList.toggle('got', box.checked);
    box.onchange = () => { box.checked ? got.add(p.name) : got.delete(p.name); try { localStorage.setItem('cat-toy-got', JSON.stringify([...got])); } catch { /* fine */ } shopping(); };
    body.append(tr);
  });
  $('total').textContent = `${n} kinds of parts, about CA${money(total).replace(/\.\d+/, '')} before tax and shipping. You have ${have} of them.`;
}
document.querySelectorAll('[data-kit]').forEach(b => b.onclick = () => { kit = b.dataset.kit; document.querySelectorAll('[data-kit]').forEach(o => o.setAttribute('aria-pressed', o === b)); shopping(); });
shopping();
const toolList = $('toolList'); for (const t of guide.tools) { const li = document.createElement('li'); li.textContent = t; toolList.append(li); }
for (const t of guide.extras) { const li = document.createElement('li'); li.textContent = (t.count > 1 ? t.count + ' × ' : '') + t.name; if (t.note) { const s = document.createElement('small'); s.textContent = t.note; li.append(s); } $('extras').append(li); }

// ---------------------------------------------------------------- printing
for (const s of guide.before.slice(0, 1).concat(guide.making)) { const d = document.createElement('div'), h = document.createElement('h3'); h.textContent = s.title; d.append(h, lines(s.note)); $('printNotes').append(d); }
let drawn = false;
function pictures() {                                     // one small picture of each printed part
  if (drawn) return; drawn = true;
  const small = makeStage(Object.assign(document.createElement('canvas'), { width: 480, height: 360 }), { fov: 26, shadow: 200 });
  small.renderer.setPixelRatio(1); small.renderer.setSize(480, 360, false); small.camera.aspect = 4 / 3;
  for (const p of shop.prints) {
    const m = meshFor(parts.find(q => q.id === p.body)); m.position.set(0, 0, 0);
    const holder = new THREE.Group(); holder.add(m); if (p.up) holder.quaternion.copy(upright(p.up));
    small.scene.add(holder);
    const b = new THREE.Box3().setFromObject(holder), c = b.getCenter(V()), r = b.getSize(V()).length() / 2;
    small.camera.position.copy(c).add(V(0.7, -1, 0.85).normalize().multiplyScalar(r * 3.7)); small.camera.lookAt(c); small.camera.updateProjectionMatrix();
    small.sun.position.copy(c).add(V(-200, -300, 600)); small.sun.target.position.copy(c);
    small.renderer.render(small.scene, small.camera);
    const card = document.createElement('li'), img = new Image(); img.src = small.renderer.domElement.toDataURL('image/png'); img.alt = ''; img.width = 240; img.height = 180;
    const h = document.createElement('h3'); h.textContent = p.name + (p.count > 1 ? `, print ${p.count}` : '');
    const t = document.createElement('p'); t.textContent = `${p.material}, ${p.infill}% infill, about ${p.grams} g each.${p.note ? ' ' + p.note : ''}`;
    card.append(img, h, t);
    const url = repoLink('/blob/main/3d-model/stl/' + p.file); const a = document.createElement(url ? 'a' : 'span'); a.textContent = p.file; if (url) a.href = url; card.append(a);
    $('prints').append(card);
    small.scene.remove(holder);
  }
  small.renderer.dispose();
}

// ---------------------------------------------------------------- pages within the page
function open(which) {
  for (const id of ['shop', 'print', 'build']) $(id).hidden = id !== which;
  document.querySelectorAll('[data-open]').forEach(a => a.setAttribute('aria-pressed', a.dataset.open === which));
  if (which === 'print') pictures();
  if (which === 'build') { resize(); showStep(now, true); clock = 0; }
}
document.querySelectorAll('[data-open]').forEach(b => b.onclick = () => { open(b.dataset.open); history.replaceState(null, '', b.dataset.open === 'build' ? '#step-' + (now + 1) : '#' + b.dataset.open); scrollTo(0, 0); });

let last = 0;
function tick(ms) {
  const dt = Math.min(0.05, (ms - last) / 1000); last = ms;
  resize();
  clock += dt;
  pose(clock);
  if (glide < 1) { glide = Math.min(1, glide + dt / 0.9); const k = glide * glide * (3 - 2 * glide); camera.position.lerpVectors(from.pos, to.pos, k); orbit.target.lerpVectors(from.look, to.look, k); }
  orbit.update();
  sun.position.set(-260, -340, 620).add(orbit.target); sun.target.position.copy(orbit.target);
  renderer.render(scene, camera);
}
const first = location.hash.match(/^#step-(\d+)/);
now = first ? +first[1] - 1 : 0;
open(location.hash === '#shop' ? 'shop' : location.hash === '#print' ? 'print' : 'build');
$('loading').remove();
window.buildPage = { tick, showStep, steps, plan, open, get clock() { return clock; }, set clock(v) { clock = v; }, get length() { return length; } };
if (!quiet) renderer.setAnimationLoop(ms => { if (!$('build').hidden && !document.hidden) tick(ms); else last = ms; });
