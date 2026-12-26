// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Shared by the pages: loads the 3D parts and sets up a scene.
import * as THREE from './vendor/three.js';
export { THREE };
THREE.Object3D.DEFAULT_UP.set(0, 0, 1);                  // everything here is z-up and in millimetres

export const still = matchMedia('(prefers-reduced-motion: reduce)').matches;

// The heat camera's colours. On these pages they always mean "what the toy senses or believes".
const RAMP = [[0, 26, 12, 62], [0.25, 96, 24, 116], [0.5, 206, 54, 84], [0.75, 250, 148, 52], [1, 255, 240, 170]];
export function heatColour(t) {
  t = Math.min(1, Math.max(0, t));
  let i = 0;
  while (i < RAMP.length - 2 && t > RAMP[i + 1][0]) i++;
  const a = RAMP[i], b = RAMP[i + 1], k = (t - a[0]) / (b[0] - a[0]);
  return [1, 2, 3].map(n => Math.round(a[n] + (b[n] - a[n]) * k));
}

export async function loadModel() {
  const [info, raw] = await Promise.all([
    fetch('assets/model.json').then(r => r.json()),
    fetch('assets/model.bin').then(r => r.arrayBuffer())]);
  const shapes = info.shapes.map(s => {
    const g = new THREE.BufferGeometry();
    // Unpack to real millimetres, so lights, picking and boxes all just work.
    const src = new Uint16Array(raw, s.p, s.verts * 4), pos = new Float32Array(s.verts * 3);
    for (let i = 0; i < s.verts; i++) for (let k = 0; k < 3; k++) pos[i * 3 + k] = s.lo[k] + src[i * 4 + k] / 65535 * s.size[k];
    g.setAttribute('position', new THREE.BufferAttribute(pos, 3));
    const n4 = new Int8Array(raw, s.n, s.verts * 4), nor = new Float32Array(s.verts * 3);
    for (let i = 0; i < s.verts; i++) for (let k = 0; k < 3; k++) nor[i * 3 + k] = n4[i * 4 + k] / 127;
    g.setAttribute('normal', new THREE.BufferAttribute(nor, 3));
    g.setIndex(new THREE.BufferAttribute(s.wide ? new Uint32Array(raw, s.x, s.count) : new Uint16Array(raw, s.x, s.count), 1));
    g.computeBoundingBox();
    return g;
  });
  return info.bodies.map(b => ({ ...b, geometry: shapes[b.shape], matrix: new THREE.Matrix4().fromArray(b.m) }));
}

const SHINY = /screw|insert|nut|motors|battery$/;
export function materialFor(body) {
  const metal = SHINY.test(body.id.replace(/\[\d+\]/, ''));
  return new THREE.MeshStandardMaterial({ color: body.color, roughness: metal ? 0.35 : /tail|bumper|wheel/.test(body.id) ? 0.85 : 0.6, metalness: metal ? 0.75 : 0 });
}
export function meshFor(body) {
  const m = new THREE.Mesh(body.geometry, materialFor(body));
  m.applyMatrix4(body.matrix);
  m.castShadow = m.receiveShadow = true;
  m.name = body.id;
  return m;
}

export function makeStage(canvas, { fov = 32, background = null, shadow = 600 } = {}) {
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: background === null });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = THREE.PCFShadowMap;
  renderer.toneMapping = THREE.NoToneMapping;
  const scene = new THREE.Scene();
  if (background !== null) scene.background = new THREE.Color(background);
  const camera = new THREE.PerspectiveCamera(fov, 1, 10, 40000);
  const env = new THREE.PMREMGenerator(renderer).fromScene(new THREE.RoomEnvironment(), 0.04).texture;
  scene.environment = env;
  scene.environmentIntensity = 0.45;
  const sun = new THREE.DirectionalLight(0xfff1dd, 2.4);
  sun.castShadow = true;
  sun.shadow.mapSize.set(2048, 2048);
  sun.shadow.radius = 4;
  const sc = sun.shadow.camera;
  sc.left = sc.bottom = -shadow; sc.right = sc.top = shadow; sc.near = 10; sc.far = shadow * 8;
  scene.add(sun, sun.target);
  const resize = () => {
    const w = canvas.clientWidth, h = canvas.clientHeight;
    if (!w || !h) return;
    const s = renderer.getSize(new THREE.Vector2());
    if (s.x !== w || s.y !== h) { renderer.setSize(w, h, false); camera.aspect = w / h; camera.updateProjectionMatrix(); }
  };
  return { renderer, scene, camera, sun, resize };
}

// On GitHub Pages the address says whose project this is, so links to the code work by themselves.
export function repoLink(path = '') {
  const who = location.hostname.match(/^([\w-]+)\.github\.io$/);
  if (!who) return null;
  const repo = location.pathname.split('/')[1];
  return `https://github.com/${who[1]}/${repo}${path}`;
}
export function fixRepoLinks() {
  for (const a of document.querySelectorAll('a[data-repo]')) {
    const url = repoLink(a.dataset.repo);
    if (url) a.href = url;
  }
}
