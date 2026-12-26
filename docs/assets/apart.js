// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// The "look inside" viewer: every part, in place, and a slider that pulls it all apart.
import { THREE, loadModel, meshFor, makeStage } from './kit.js';

export const ABOUT = {
  shell: ['Shell', 'Smooth and round, so there\'s nothing to chew. It\'s meant to take a cat jumping on it.'],
  base: ['Base', 'Everything screws to this. The wiring stays inside four tall guards, away from the wheels.'],
  face: ['Face', 'Dark plastic with holes for the sensors.'],
  bumper: ['Soft bumper', 'Bendy plastic all the way round, for table legs and paws.'],
  tail: ['Tail', 'Printed solid from bendy plastic, so it can\'t break into small pieces easily.'], tail_hub: ['Tail hub', 'Joins the tail to the servo.'], tail_screws: ['Tail screws', 'M2 × 5 mm'],
  heat_sensor: ['Heat sensor, MLX90640', 'Sees 32 × 24 dots of warmth over 110 degrees. This is how it finds the cat.'],
  distance_sensors: ['Distance sensor, VL53L0X', 'Three of these look ahead, so it steers round furniture.'],
  drop_sensors: ['Drop sensor, VL53L0X', 'Five of these look down. If the floor goes missing, it stops.'],
  dock_finders: ['Dock finder, TSOP38238', 'Three of these look for the dock\'s invisible lights.'],
  main_board: ['Main board, ESP32-S3', 'The brain. Thinks fifty times a second.'],
  battery: ['Battery', 'One lithium cell, 2500 mAh.'], battery_lid: ['Battery lid', '4 mm thick, to protect the battery.'], battery_sensor: ['Battery heat sensor', 'Tells the charger to stop if the battery gets too hot or cold.'],
  charger: ['Charger, bq24074', 'Charges the battery from the pad or a cable.'], belly_coil: ['Charging coil', 'Picks up power from the dock through the belly.'],
  charge_socket: ['Charging socket', 'For charging by cable.'], charge_nut: ['Socket nut', ''], boost: ['5 V booster', 'Turns the battery\'s 3.7 V into a steady 5 V.'],
  motor_driver: ['Motor driver, DRV8833', 'Feeds the motors. The main board tells it how much.'], motors: ['Motor with wheel counter', 'Counts its own turns, so the toy knows how far it went.'], pods: ['Motor pod', 'Holds one motor.'], wheels: ['Wheel', '43 mm across, with a rubber tyre.'],
  motion_sensor: ['Motion sensor, MPU-6050', 'Feels turning, being picked up, and paws.'], amplifier: ['Sound amplifier, MAX98357A', ''], speaker: ['Speaker', 'Chirps, crinkles and squeaks.'],
  servo: ['Tail servo', 'Wags the tail. It rests between wags.'], servo_arm: ['Servo arm', ''], power_switch: ['Power switch', ''], deck: ['Deck', 'The upper floor, for the battery and boards.'],
  rear_glide: ['Rear glide', 'A smooth foot that slides on the floor.'], front_glides: ['Front glide', 'Only touches the floor when it tips forward.'],
};
export function describe(id) {
  const k = id.replace(/^robot\.|^dock\./, '').replace(/\[\d+\]$/, '');
  if (ABOUT[k]) return ABOUT[k];
  if (/insert/.test(k)) return ['Threaded insert', 'Brass, melted into the plastic so screws can go in and out.'];
  if (/screw/.test(k)) return ['Screw', ''];
  return [k.replace(/_/g, ' '), ''];
}
// Where each part goes when it's pulled apart, in mm
function away(id, box) {
  const k = id.replace('robot.', ''), c = box.getCenter(new THREE.Vector3()), out = f => [c.x * f, c.y * f];
  const up = (z, f = 0) => new THREE.Vector3(...out(f), z);
  if (/^tail/.test(k)) return up(205);
  if (/^shell$/.test(k)) return up(175);
  if (/^battery_lid|amplifier|motion_sensor|deck_screws/.test(k)) return up(/deck_screws/.test(k) ? 145 : /lid/.test(k) ? 108 : 126);
  if (/^battery/.test(k)) return up(84);
  if (/^servo/.test(k)) return new THREE.Vector3(0, 46, 72);
  if (/^deck$/.test(k)) return up(52);
  if (/^(charger|boost|motor_driver)/.test(k)) return new THREE.Vector3(0, -14, /charger/.test(k) ? 26 : 36);
  if (/^(face|heat|distance|dock_finders)/.test(k)) return new THREE.Vector3(/^face/.test(k) ? 0 : c.x * 0.35, /^face$|face_i/.test(k) ? -70 : /face_s/.test(k) ? -70 : -44, /face_s/.test(k) ? -40 : 14);
  if (/^main_board/.test(k)) return up(18);
  if (/^(wheels|motors|motor_s|pods|pod_i)/.test(k)) return new THREE.Vector3(Math.sign(c.x) * (/wheels/.test(k) ? 78 : 44), 0, 0);
  if (/^bumper/.test(k)) return up(-62);
  if (/^base|_inserts/.test(k)) return /shell_ins/.test(k) ? up(175) : up(0);
  if (/^drop/.test(k)) return new THREE.Vector3(c.x * 0.5, c.y * 0.5, 4);
  if (/screws|glide/.test(k)) return up(-105);
  if (/^(belly|power|charge_|speaker)/.test(k)) return up(-32, 0.1);
  return up(0);
}

const canvas = document.getElementById('apart');
if (canvas) {
  const { renderer, scene, camera, sun, resize } = makeStage(canvas, { fov: 28, background: '#cfe0d8', shadow: 420 });
  const orbit = new THREE.OrbitControls(camera, canvas);
  Object.assign(orbit, { enableDamping: true, enablePan: false, minDistance: 260, maxDistance: 1500, enableZoom: false });
  camera.position.set(-330, -560, 330);
  orbit.target.set(0, 0, 40);
  sun.position.set(-300, -500, 900);
  const shade = new THREE.Mesh(new THREE.CircleGeometry(900, 48), new THREE.ShadowMaterial({ opacity: 0.16 }));
  shade.receiveShadow = true; scene.add(shade);
  const parts = (await loadModel()).filter(p => p.id.startsWith('robot.'));
  const meshes = parts.map(p => { const m = meshFor(p); m.userData = { home: m.position.clone(), go: away(p.id, new THREE.Box3().setFromObject(m)) }; scene.add(m); return m; });
  let pull = 0, want = 0, hover = null, on = false;
  const out = document.getElementById('partName'), slider = document.getElementById('pull'), hello = out.innerHTML;
  slider.oninput = () => { want = slider.value / 100; };
  const ray = new THREE.Raycaster();
  const point = e => {
    const r = canvas.getBoundingClientRect();
    ray.setFromCamera(new THREE.Vector2((e.clientX - r.left) / r.width * 2 - 1, 1 - (e.clientY - r.top) / r.height * 2), camera);
    const hit = ray.intersectObjects(meshes)[0]?.object ?? null;
    if (hit === hover) return;
    if (hover) hover.material.emissive.set(0);
    hover = hit;
    if (hit) { hit.material.emissive.set('#8a4a1c'); const [name, what] = describe(hit.name); out.innerHTML = ''; out.append(name); const s = document.createElement('small'); s.textContent = what; out.append(s); }
    else out.innerHTML = hello;
  };
  canvas.addEventListener('pointermove', point);
  canvas.addEventListener('pointerdown', point);
  canvas.style.touchAction = 'pan-y';
  const draw = () => {
    resize();
    pull += (want - pull) * 0.12;
    const e = pull * pull * (3 - 2 * pull);
    for (const m of meshes) m.position.copy(m.userData.home).addScaledVector(m.userData.go, e);
    shade.position.z = -130 * e;
    orbit.target.z = 38 + 58 * e;
    const d = (canvas.clientWidth < 600 ? 900 : 640) + 560 * e;
    camera.position.sub(orbit.target).setLength(d).add(orbit.target);
    orbit.update();
    renderer.render(scene, camera);
  };
  window.apartPage = { draw, set: v => { want = pull = v; } };
  new IntersectionObserver(e => { on = e[0].isIntersecting; renderer.setAnimationLoop(on && !new URLSearchParams(location.search).has('still') ? draw : null); }).observe(canvas);
}
