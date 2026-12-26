// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Builds the pretend house and the cat out of simple shapes.
import { THREE } from './kit.js';

const mat = (color, more = {}) => new THREE.MeshStandardMaterial({ color, roughness: 0.85, ...more });
function part(geometry, material, x = 0, y = 0, z = 0) {
  const m = new THREE.Mesh(geometry, material);
  m.position.set(x, y, z);
  m.castShadow = m.receiveShadow = true;
  return m;
}
const block = (w, d, h, material, x = 0, y = 0, z = 0, r = 20) => part(new THREE.RoundedBoxGeometry(w, d, h, 2, Math.min(r, w / 2.01, d / 2.01, h / 2.01)), material, x, y, z + h / 2);

function boards(w, h) {                                   // a wooden floor, drawn on a canvas
  const c = document.createElement('canvas');
  c.width = 1024; c.height = 1024;
  const g = c.getContext('2d');
  let s = 7;
  const rnd = () => (s = (s * 16807) % 2147483647) / 2147483647;
  const row = 1024 / 16;
  for (let r = 0; r < 16; r++) {
    let x = -rnd() * 300;
    while (x < 1024) {
      const len = 240 + rnd() * 260, l = 58 + rnd() * 9;
      g.fillStyle = `hsl(${30 + rnd() * 4} ${54 + rnd() * 8}% ${l}%)`;
      g.fillRect(x, r * row, len, row);
      g.strokeStyle = `hsl(28 45% ${l - 7}% / .5)`; g.lineWidth = 1;
      for (let k = 0; k < 4; k++) { const y = r * row + rnd() * row; g.beginPath(); g.moveTo(x, y); g.bezierCurveTo(x + len * .3, y + rnd() * 8 - 4, x + len * .6, y + rnd() * 8 - 4, x + len, y); g.stroke(); }
      g.fillStyle = 'hsl(26 40% 38% / .55)'; g.fillRect(x + len - 1.5, r * row, 1.5, row);
      x += len;
    }
    g.fillStyle = 'hsl(26 40% 38% / .55)'; g.fillRect(0, r * row, 1024, 1.5);
  }
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.anisotropy = 8;
  t.repeat.set(1 / 2000, 1 / 2000);
  return t;
}

function rug(r) {
  const c = document.createElement('canvas');
  c.width = 512; c.height = 512;
  const g = c.getContext('2d');
  g.fillStyle = '#2f7f79'; g.fillRect(0, 0, 512, 512);
  const ring = (i, col) => { g.strokeStyle = col; g.lineWidth = 14; g.strokeRect(i, i, 512 - 2 * i, 512 - 2 * i); };
  ring(20, '#f2ead9'); ring(52, '#1d5c5a');
  g.fillStyle = '#f2ead9';
  for (let y = 110; y < 420; y += 72) for (let x = 110; x < 420; x += 72) { g.beginPath(); g.arc(x + (y / 72 % 2 ? 0 : 0), y, 13, 0, 7); g.fill(); g.beginPath(); for (const a of [-1, 0, 1]) g.ellipse(x + a * 15, y - 21 + Math.abs(a) * 5, 6, 8, 0, 0, 7); g.fill(); }
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8;
  const m = part(new THREE.PlaneGeometry(r.x1 - r.x0, r.y1 - r.y0), mat('#ffffff', { map: t, roughness: 1 }), (r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2, 4);
  m.castShadow = false;
  return m;
}

export function buildHouse(h) {
  const house = new THREE.Group();
  // The floor, with a hole where the stairs go down
  const shape = new THREE.Shape([[h.x0, h.y0], [h.x1, h.y0], [h.x1, h.y1], [h.x0, h.y1]].map(p => new THREE.Vector2(...p)));
  for (const s of h.stairs) shape.holes.push(new THREE.Path([[s.x0, s.y0], [s.x0, s.y1], [s.x1, s.y1], [s.x1, s.y0]].map(p => new THREE.Vector2(...p))));
  const floor = part(new THREE.ShapeGeometry(shape), mat('#ffffff', { map: boards(), roughness: 0.62 }));
  floor.name = 'floor';
  house.add(floor);
  const under = part(new THREE.BoxGeometry(h.x1 - h.x0 + 200, h.y1 - h.y0 + 200, 10), mat('#123f3e'), (h.x0 + h.x1) / 2, (h.y0 + h.y1) / 2, -1010);
  house.add(under);
  for (const s of h.stairs) {
    const w = s.x1 - s.x0, len = s.y1 - s.y0, n = 6;
    for (let i = 0; i < n; i++) house.add(block(w, len / n, 40, mat('#b98549'), (s.x0 + s.x1) / 2, s.y0 + len * (i + 0.5) / n, -190 - i * 150, 6));
    const side = mat('#1d5c5a', { side: THREE.DoubleSide });
    for (const [x0, y0, x1, y1] of [[s.x0, s.y0, s.x1, s.y0], [s.x1, s.y0, s.x1, s.y1], [s.x0, s.y0, s.x0, s.y1]]) {
      const l = Math.hypot(x1 - x0, y1 - y0), p = part(new THREE.PlaneGeometry(l, 1000), side, (x0 + x1) / 2, (y0 + y1) / 2, -500);
      p.rotation.set(Math.PI / 2, Math.atan2(y1 - y0, x1 - x0), 0, 'ZXY'); p.rotation.set(Math.PI / 2, 0, 0); p.rotateY(Math.atan2(y1 - y0, x1 - x0));
      p.castShadow = false;
      house.add(p);
    }
    const lip = mat('#8a5c2c');
    house.add(block(w, 26, 12, lip, (s.x0 + s.x1) / 2, s.y0 - 6, -6, 5));
  }
  for (const r of h.rugs) house.add(rug(r));

  // Walls, cut off low so you can see in
  const outer = [];
  const wall = mat('#8fbcae'), skirting = mat('#f4f1e8');
  for (const w of h.walls) {
    const l = Math.hypot(w.x1 - w.x0, w.y1 - w.y0), a = Math.atan2(w.y1 - w.y0, w.x1 - w.x0);
    if (l < 30) continue;
    const g = new THREE.Group();
    const inside = Math.abs(w.y0 - w.y1) < 1 && w.y0 > h.y0 + 10 && w.y0 < h.y1 - 10;
    const thick = inside ? 60 : 90, out = inside ? 0 : -thick / 2;
    g.add(block(l + (inside ? 0 : thick), thick, 420, wall, 0, out, 0, 4));
    g.add(block(l, thick + 14, 60, skirting, 0, out + (inside ? 0 : 0), 0, 4));
    g.position.set((w.x0 + w.x1) / 2, (w.y0 + w.y1) / 2, 0);
    g.rotation.z = a;
    house.add(g);
    if (!inside) outer.push({ g, x: g.position.x, y: g.position.y, nx: -Math.sin(a), ny: Math.cos(a) });   // points into the room
  }

  // Furniture
  const teal = mat('#c9574b'), cushion = mat('#dd7a63'), wood = mat('#9a6433', { roughness: 0.6 }), white = mat('#f4f1e8');
  const legs = h.boxes.filter(b => b.kind === 2), chairs = h.boxes.filter(b => b.kind === 3);
  if (legs.length) {
    const cx = legs.reduce((s, b) => s + b.x, 0) / legs.length, cy = legs.reduce((s, b) => s + b.y, 0) / legs.length;
    for (const b of legs) house.add(part(new THREE.CylinderGeometry(20, 16, 380, 12).rotateX(Math.PI / 2), wood, b.x, b.y, 190));
    const top = part(new THREE.CylinderGeometry(500, 500, 36, 48).rotateX(Math.PI / 2).scale(1.05, 0.62, 1), new THREE.MeshStandardMaterial({ color: '#b87a40', roughness: 0.4, transparent: true, opacity: 0.55 }), cx, cy, 400);
    house.add(top);
  }
  for (let k = 0; k + 3 < chairs.length; k += 4) {
    const c = chairs.slice(k, k + 4), cx = c.reduce((s, b) => s + b.x, 0) / 4, cy = c.reduce((s, b) => s + b.y, 0) / 4;
    for (const b of c) house.add(part(new THREE.CylinderGeometry(15, 12, 430, 10).rotateX(Math.PI / 2), wood, b.x, b.y, 215));
    house.add(block(440, 440, 40, mat(k ? '#e0a83c' : '#2f7f79'), cx, cy, 430, 18));
  }
  for (const b of h.boxes) {
    const g = new THREE.Group();
    g.position.set(b.x, b.y, 0); g.rotation.z = b.angle;
    if (b.kind === 1) {                                   // sofa
      g.add(block(b.w, b.h, 260, teal, 0, 0, 0, 60), block(b.w, 210, 520, teal, 0, b.h / 2 - 105, 0, 80));
      for (const s of [-1, 1]) g.add(block(210, b.h, 380, teal, s * (b.w / 2 - 105), 0, 0, 80), block(b.w / 2 - 225, b.h - 230, 150, cushion, s * (b.w / 4 - 105), -105, 250, 60));
    } else if (b.kind === 4) {                            // bookshelf, cut off like the walls
      g.add(block(b.w, b.h, 30, white, 0, 0, 0, 6), block(26, b.h, 420, white, -b.w / 2 + 13, 0, 0, 6), block(b.w, 26, 420, white, 0, -b.h / 2 + 13, 0, 6), block(b.w, 26, 420, white, 0, b.h / 2 - 13, 0, 6));
      const cols = ['#c9574b', '#e0a83c', '#2f7f79', '#4b3b78', '#f4f1e8', '#23172f', '#dd7a63'];
      let y = -b.h / 2 + 44, i = 0;
      while (y < b.h / 2 - 70) { const t = 24 + (i * 37 % 26), hh = 230 + (i * 53 % 110); g.add(block(190 + (i * 31 % 60), t, hh, mat(cols[i * 5 % 7]), 20, y + t / 2, 30, 4)); y += t + 3; i++; }
    } else if (b.kind === 5) {                            // plant
      g.add(part(new THREE.CylinderGeometry(170, 125, 280, 28).rotateX(Math.PI / 2), mat('#e0a83c'), 0, 0, 140), part(new THREE.CylinderGeometry(150, 150, 10, 28).rotateX(Math.PI / 2), mat('#3b2a1f'), 0, 0, 272));
      const leaf = mat('#3d8a4e', { side: THREE.DoubleSide, roughness: 0.6 });
      for (let i = 0; i < 13; i++) {
        const s = new THREE.Shape(); s.moveTo(0, 0); s.quadraticCurveTo(70, 160, 0, 380); s.quadraticCurveTo(-70, 160, 0, 0);
        const p = part(new THREE.ShapeGeometry(s, 8), leaf, 0, 0, 270);
        p.rotation.set(Math.PI / 2 - 0.25 - (i % 3) * 0.28, 0, 0); p.rotation.order = 'ZXY'; p.rotation.z = i * 2.4;
        g.add(p);
      }
    } else if (b.kind === 6) {                            // a cardboard box. Of course
      const card = mat('#c69a63', { side: THREE.DoubleSide });
      const t = 8;
      g.add(block(b.w, b.h, t, card, 0, 0, 0, 2), block(b.w, t, b.height, card, 0, b.h / 2 - 4, 0, 2), block(b.w, t, b.height, card, 0, -b.h / 2 + 4, 0, 2), block(t, b.h, b.height, card, b.w / 2 - 4, 0, 0, 2), block(t, b.h, b.height, card, -b.w / 2 + 4, 0, 0, 2));
      for (const s of [-1, 1]) { const f = block(b.w, 110, 6, card, 0, s * (b.h / 2 + 46), b.height - 28, 2); f.rotation.x = -s * 0.6; g.add(f); }
    }
    house.add(g);
  }
  // Radiator
  const rad = new THREE.Group();
  for (let i = -4; i <= 4; i++) rad.add(block(50, 54, 380, white, 0, i * 62, 40, 24));
  rad.position.set(h.heaterX - 10, h.heaterY, 0);
  house.add(rad);
  // Warm sunlight on the floor
  const sun = new THREE.Mesh(new THREE.PlaneGeometry(h.sun.x1 - h.sun.x0, h.sun.y1 - h.sun.y0), new THREE.MeshBasicMaterial({ color: '#ffe9a8', transparent: true, opacity: 0.45, depthWrite: false }));
  sun.geometry.applyMatrix4(new THREE.Matrix4().makeShear(0.25, 0, 0, 0, 0, 0));
  sun.position.set((h.sun.x0 + h.sun.x1) / 2, (h.sun.y0 + h.sun.y1) / 2, 6);
  house.add(sun);
  return { group: house, floor, outer };
}

// A tuxedo cat. Walks, watches, swats, and mostly lies there.
export function buildCat() {
  const cat = new THREE.Group(), black = mat('#2f2b38', { roughness: 0.95 }), white = mat('#f7f3ec', { roughness: 0.95 }), pink = mat('#e8958c'), eye = mat('#d6e04a', { roughness: 0.2, emissive: '#5c6410' }), dark = mat('#15121b', { roughness: 0.2 });
  const ball = (r, m, x, y, z, sx = 1, sy = 1, sz = 1) => { const p = part(new THREE.SphereGeometry(r, 28, 20), m, x, y, z); p.scale.set(sx, sy, sz); return p; };
  const body = new THREE.Group();                          // faces +x
  body.add(ball(88, black, -78, 0, 0, 1.15, 0.92, 0.95), ball(78, black, 62, 0, 4, 1.15, 0.9, 0.98), part(new THREE.CapsuleGeometry(74, 120, 8, 24).rotateZ(Math.PI / 2), black), ball(56, white, 116, 0, -14, 0.9, 0.86, 1));
  const head = new THREE.Group();
  head.add(ball(62, black, 0, 0, 0, 0.95, 1.06, 0.92), ball(30, white, 44, 0, -20, 0.8, 1.25, 0.8), ball(7, pink, 68, 0, -10, 1, 1.4, 1));
  for (const s of [-1, 1]) {
    const ear = part(new THREE.ConeGeometry(25, 52, 4).rotateX(Math.PI / 2).rotateZ(Math.PI / 4), black, -8, s * 36, 58); ear.rotation.x = -s * 0.2; head.add(ear);
    const inner = part(new THREE.ConeGeometry(15, 34, 4).rotateX(Math.PI / 2).rotateZ(Math.PI / 4), pink, 3, s * 35, 56); inner.rotation.x = -s * 0.2; head.add(inner);
    const e = new THREE.Group(); e.add(ball(12.5, eye, 0, 0, 0, 0.55, 1, 1), ball(8, dark, 4.2, 0, 0, 0.5, 0.5, 1.25)); e.position.set(49, s * 24, 6); e.name = 'eye'; head.add(e);
    for (const k of [-1, 0, 1]) { const w = part(new THREE.CylinderGeometry(0.9, 0.5, 62, 5), white, 52, s * 48, -20 + k * 5); w.rotation.set(k * 0.16, 0, s * 0.25); w.castShadow = false; head.add(w); }
  }
  const legs = [[70, 42], [70, -42], [-92, 46], [-92, -46]].map(([x, y]) => {
    const l = new THREE.Group(); l.position.set(x, y, -20);
    l.add(part(new THREE.CapsuleGeometry(24, 70, 6, 14).rotateX(Math.PI / 2), black, 0, 0, -38), ball(28, white, 8, 0, -92, 1.3, 1.02, 0.95));
    body.add(l); return l;
  });
  const tail = []; let at = body;
  for (let i = 0; i < 16; i++) { const j = new THREE.Group(); j.position.set(i ? -17 : -160, 0, i ? 0 : 16); j.add(ball(19 - i * 0.35, i > 13 ? white : black, 0, 0, 0, 1.2, 1, 1)); at.add(j); tail.push(j); at = j; }
  const neck = new THREE.Group(); neck.add(head); body.add(neck);
  cat.add(body);
  let lie = 1, t = 0, swat = 0, lastSwats = 0;
  cat.animate = (dt, s) => {
    t += dt;
    lie += ((s.lying ? 1 : 0) - lie) * Math.min(1, dt * 5);
    if (s.swats !== lastSwats) { if (s.swats > lastSwats) swat = 1; lastSwats = s.swats; }
    swat = Math.max(0, swat - dt * 4.5);
    const walk = Math.min(1, s.catSpeed / 250), stride = t * (6 + s.catSpeed / 80), crouch = s.excited > 0.42 ? 0.35 : 0;
    body.position.z = 130 * (1 - lie) + 70 * lie - 34 * crouch * (1 - lie) + Math.sin(stride * 2) * 5 * walk;
    body.scale.set(1, 1 + 0.12 * lie + 0.012 * Math.sin(t * 2) * lie, 1 - 0.08 * lie + 0.015 * Math.sin(t * 2));
    legs.forEach((l, i) => {
      const swing = Math.sin(stride + (i === 0 || i === 3 ? 0 : Math.PI)) * 0.55 * walk;
      l.rotation.y = swing * (1 - lie) + lie * (i < 2 ? -1.45 : 1.25);
      l.scale.setScalar(1 - 0.12 * lie);
      l.scale.z *= 1 - 0.28 * crouch * (1 - lie);
      if (i === 0 && swat > 0) { l.rotation.y -= Math.sin(swat * Math.PI) * 1.7; l.rotation.x = Math.sin(swat * Math.PI * 2) * 0.5; } else l.rotation.x = 0;
    });
    neck.position.set(140 - 14 * lie, 24 * lie, 74 * (1 - lie) + 12 * lie - 40 * crouch * (1 - lie));
    head.rotation.set(0, 0.32 * lie * (s.excited < 0.1 ? 1 : 0), lie * 0.35 + Math.sin(t * 0.7) * 0.08);
    const open = lie > 0.5 && s.excited < 0.12 ? 0.12 : 1;
    head.children.forEach(c => { if (c.name === 'eye') c.scale.z += (open - c.scale.z) * Math.min(1, dt * 8); });
    const flick = 0.05 + 0.25 * s.excited;
    tail.forEach((j, i) => { j.rotation.set(0, (1 - lie) * (i === 0 ? 0.5 : i < 8 ? 0.09 : -0.09) - (i === 0 ? 0.22 * lie : 0), lie * 0.17 + Math.sin(t * (1.2 + 3 * s.excited) - i * 0.3) * flick * 0.6); });
  };
  return cat;
}
