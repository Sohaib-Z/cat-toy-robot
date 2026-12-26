// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
// Loads the toy's real program (compiled to WebAssembly) and gives it friendly names.
export const MOTIONS = ['scurry', 'zigzag', 'creep', 'peek', 'spin', 'circle', 'tail tease'];
export const PACES = ['slow', 'medium', 'fast'];
export const NOISES = ['quiet', 'chirp', 'crinkle', 'squeak'];
const NAMES = ['x', 'y', 'heading', 'left', 'right', 'tail', 'sound', 'catX', 'catY', 'catHeading', 'excited', 'lying', 'swats', 'catSpeed',
  'thinkX', 'thinkY', 'thinkHeading', 'sees', 'thinkCatX', 'thinkCatY', 'catDistance', 'catActivity', 'mode', 'rounds', 'score', 'motion', 'pace', 'noise',
  'battery', 'parked', 'seconds', 'hits', 'edges', 'timesParked', 'fell', 'frontL', 'frontM', 'frontR', 'dropFL', 'dropFR', 'dropRL', 'dropRR', 'dropFM', 'seesL', 'seesM', 'seesR', 'held'];

export async function loadBrain() {
  const bytes = await fetch('assets/brain.wasm').then(r => r.arrayBuffer());
  const nothing = () => 0;
  const { instance } = await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: { fd_close: nothing, fd_seek: nothing, fd_write: nothing } });
  const x = instance.exports;
  x._initialize?.();
  const text = p => { const b = new Uint8Array(x.memory.buffer, p); let n = 0; while (b[n]) n++; return new TextDecoder().decode(b.subarray(0, n)); };
  const s = {};
  return {
    state: s,
    start: (seed, stairs = true) => { x.start(seed, stairs ? 1 : 0); },
    run(ticks) {
      const f = new Float32Array(x.memory.buffer, x.run(ticks), NAMES.length);
      for (let i = 0; i < NAMES.length; i++) s[NAMES[i]] = f[i];
      return s;
    },
    doing: () => text(x.doing()),
    heat: () => new Float32Array(x.memory.buffer, x.heat(), 32 * 24),
    map: () => new Int8Array(x.memory.buffer, x.toyMap(), 64 * 64),
    catMap: () => new Uint8Array(x.memory.buffer, x.catMap(), 16 * 16),
    opinions: () => { const f = new Float32Array(x.memory.buffer, x.opinions(), 28); return { guess: [...f.subarray(0, 14)], truth: [...f.subarray(14)] }; },
    sound(seconds) {
      const all = new Float32Array(Math.round(seconds * 16000));
      for (let at = 0; at < all.length; at += 2000) { const n = Math.min(2000, all.length - at); all.set(new Float32Array(x.memory.buffer, x.sound(n), n), at); }
      return all;
    },
    house() {
      const f = new Float32Array(x.memory.buffer, x.house(), 4096);
      let i = 0;
      const take = n => [...f.subarray(i, i += n)];
      const list = (n, names) => Array.from({ length: f[i++] }, () => Object.fromEntries(take(n).map((v, k) => [names[k], v])));
      const [x0, y0, x1, y1, dockX, dockY, dockHeading, heaterX, heaterY, sunX0, sunY0, sunX1, sunY1] = take(13);
      return { x0, y0, x1, y1, dockX, dockY, dockHeading, heaterX, heaterY, sun: { x0: sunX0, y0: sunY0, x1: sunX1, y1: sunY1 },
        boxes: list(7, ['x', 'y', 'w', 'h', 'angle', 'height', 'kind']), rugs: list(4, ['x0', 'y0', 'x1', 'y1']), stairs: list(4, ['x0', 'y0', 'x1', 'y1']), walls: list(4, ['x0', 'y0', 'x1', 'y1']) };
    },
    moveCat: x.moveCat, callCat: x.callCat, lift: up => x.lift(up ? 1 : 0), putDown: x.putDown, setBattery: x.setBattery, stop: yes => x.stop(yes ? 1 : 0),
  };
}
