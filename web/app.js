// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
const $ = (id) => document.getElementById(id);
const params = { intensity: 0.2, type: 0, mix: 1, outputDb: 0, bypass: false };
const MOODS = ['FAT · PRESENT · BRIGHT', 'SMOOTH · WARM · THICK', 'HARD · UPFRONT · GRITTY'];
const CYAN = '#32d4ff', VIOLET = '#8b7bff';
let ctx, node, source, buffer, playing = false, level = 0, glow = 0, phase = 0;

// ── audio ────────────────────────────────────────────────────────────────────
async function engine() {
  if (ctx) return;
  ctx = new AudioContext();
  const wasm = await (await fetch('space-enhancer.wasm')).arrayBuffer();
  await ctx.audioWorklet.addModule('worklet.js');
  node = new AudioWorkletNode(ctx, 'space-enhancer', { outputChannelCount: [2], processorOptions: { wasm } });
  node.port.onmessage = ({ data }) => { level = data.level; };
  node.connect(ctx.destination);
  send();
}

const send = () => node?.port.postMessage({ params });

function setPlaying(on) {
  playing = on;
  $('playIcon').setAttribute('d', on ? 'M7 5h4v14H7zM13 5h4v14h-4z' : 'M8 5v14l11-7z');
}

function stop() {
  source?.stop();
  source = null;
  setPlaying(false);
}

function play() {
  if (!buffer) return;
  stop();
  ctx.resume();
  source = ctx.createBufferSource();
  source.buffer = buffer;
  source.loop = true;
  source.connect(node);
  source.start();
  setPlaying(true);
}

async function load(file) {
  await engine();
  $('fileName').textContent = 'Decoding…';
  try {
    buffer = await ctx.decodeAudioData(await file.arrayBuffer());
    $('fileName').textContent = file.name;
    $('play').disabled = $('power').disabled = false;
    play();
  } catch (e) {
    $('fileName').textContent = `Could not decode this file (${e.message})`;
  }
}

// ── controls ─────────────────────────────────────────────────────────────────
function paintRange(el) {
  const p = (el.value - el.min) / (el.max - el.min) * 100;
  el.style.background = `linear-gradient(90deg, #00d4ff ${p}%, #232a35 ${p}%)`;
}

function setIntensity(v) {
  params.intensity = Math.min(1, Math.max(0, v));
  $('value').textContent = Math.round(params.intensity * 100);
  send();
}

$('mix').addEventListener('input', (e) => {
  params.mix = +e.target.value;
  $('mixV').textContent = `${Math.round(params.mix * 100)}%`;
  paintRange(e.target);
  send();
});
$('output').addEventListener('input', (e) => {
  params.outputDb = +e.target.value;
  $('outV').textContent = `${params.outputDb > 0.05 ? '+' : ''}${params.outputDb.toFixed(1)} dB`;
  paintRange(e.target);
  send();
});
document.querySelectorAll('.type').forEach((b) => b.addEventListener('click', () => {
  document.querySelectorAll('.type').forEach((x) => x.classList.toggle('on', x === b));
  params.type = +b.dataset.type;
  $('typeTag').textContent = `TYPE ${'ABC'[params.type]}`;
  $('mood').textContent = MOODS[params.type];
  send();
}));
$('play').addEventListener('click', () => (playing ? stop() : play()));
$('power').addEventListener('click', () => {
  params.bypass = !params.bypass;
  $('power').classList.toggle('on', !params.bypass);
  send();
});

const drop = $('drop');
$('file').addEventListener('change', (e) => e.target.files[0] && load(e.target.files[0]));
drop.addEventListener('dragover', (e) => { e.preventDefault(); drop.classList.add('over'); });
drop.addEventListener('dragleave', () => drop.classList.remove('over'));
drop.addEventListener('drop', (e) => {
  e.preventDefault();
  drop.classList.remove('over');
  if (e.dataTransfer.files[0]) load(e.dataTransfer.files[0]);
});

const canvas = $('dial');
let dragY = null, dragStart = 0;
canvas.addEventListener('pointerdown', (e) => { dragY = e.clientY; dragStart = params.intensity; canvas.setPointerCapture(e.pointerId); });
canvas.addEventListener('pointermove', (e) => { if (dragY !== null) setIntensity(dragStart + (dragY - e.clientY) / 220); });
canvas.addEventListener('pointerup', () => { dragY = null; });
canvas.addEventListener('wheel', (e) => { e.preventDefault(); setIntensity(params.intensity - Math.sign(e.deltaY) * 0.02); }, { passive: false });
canvas.addEventListener('dblclick', () => setIntensity(0.2));
paintRange($('mix'));
paintRange($('output'));

// ── the dial: the plugin's, drawn the same way ───────────────────────────────
const SPECKS = [
  [0.34, 0.3, 2.2, 0], [0.34, 2.1, 1.8, 1], [0.34, 4.0, 2.0, 0], [0.34, 5.2, 1.6, 0],
  [0.55, 0.9, 2.6, 0], [0.55, 2.6, 2.0, 1], [0.55, 3.5, 2.4, 0], [0.55, 4.7, 1.8, 1],
  [0.55, 5.9, 2.2, 0], [0.78, 0.2, 2.6, 0], [0.78, 1.6, 2.0, 1], [0.78, 3.1, 2.8, 0],
  [0.78, 4.3, 2.0, 0], [0.78, 5.5, 2.4, 1], [1.00, 1.1, 2.2, 0], [1.00, 3.9, 2.6, 0],
];

function rgba(hex, a) {
  const n = parseInt(hex.slice(1), 16);
  return `rgba(${n >> 16},${(n >> 8) & 255},${n & 255},${a})`;
}

function draw() {
  const dpr = window.devicePixelRatio || 1, W = canvas.clientWidth, H = W * 308 / 716;
  if (canvas.width !== Math.round(W * dpr)) { canvas.width = Math.round(W * dpr); canvas.height = Math.round(H * dpr); }
  const g = canvas.getContext('2d');
  g.setTransform(dpr * W / 716, 0, 0, dpr * W / 716, 0, 0);
  g.clearRect(0, 0, 716, 308);

  phase += 0.004;
  glow += ((params.bypass ? 0 : level) - glow) * 0.25;
  const cx = 358, cy = 160, r = 116, v = params.intensity;
  const start = Math.PI * -0.78, end = Math.PI * 0.78, angle = start + v * (end - start);
  const at = (rad, a) => [cx + Math.sin(a) * rad, cy - Math.cos(a) * rad];

  for (let i = 0; i < 3; i++) {
    g.strokeStyle = rgba(CYAN, 0.05 - 0.012 * i);
    g.beginPath();
    g.ellipse(cx, cy, r * (1.5 + 0.75 * i), r * (0.62 + 0.22 * i), 0, 0, Math.PI * 2);
    g.stroke();
  }
  for (const [orbit, a0, size, violet] of SPECKS) {
    const a = a0 + phase * (1.3 - orbit);
    g.fillStyle = rgba(violet ? VIOLET : CYAN, 0.35 + 0.5 * v);
    g.beginPath();
    g.arc(cx + Math.cos(a) * r * (0.25 + orbit * 1.25), cy + Math.sin(a) * r * (0.12 + orbit * 0.42), size, 0, Math.PI * 2);
    g.fill();
  }

  const core = r * (0.22 + 0.12 * v) * (1 + 0.12 * glow);
  let grad = g.createRadialGradient(cx, cy, 0, cx, cy, core * 3.2);
  grad.addColorStop(0, rgba(CYAN, 0.28 + 0.25 * v));
  grad.addColorStop(1, rgba(CYAN, 0));
  g.fillStyle = grad;
  g.beginPath(); g.arc(cx, cy, core * 3.2, 0, Math.PI * 2); g.fill();
  grad = g.createRadialGradient(cx - core * 0.2, cy - core * 0.25, 0, cx - core * 0.2, cy - core * 0.25, core * 1.4);
  grad.addColorStop(0, '#ffffff');
  grad.addColorStop(0.35, '#8be6ff');
  grad.addColorStop(1, '#0f9fd0');
  g.fillStyle = grad;
  g.beginPath(); g.arc(cx, cy, core, 0, Math.PI * 2); g.fill();

  for (let i = 0; i <= 24; i++) {
    const a = start + (end - start) * i / 24, major = i % 6 === 0;
    const [x0, y0] = at(r + 8, a), [x1, y1] = at(r + (major ? 17 : 12), a);
    g.strokeStyle = rgba(a <= angle ? CYAN : '#7f8898', major ? 0.8 : 0.45);
    g.lineWidth = major ? 1.6 : 1;
    g.beginPath(); g.moveTo(x0, y0); g.lineTo(x1, y1); g.stroke();
  }
  // Canvas arcs count from 3 o'clock; the dial counts from 12.
  const arc = (a0, a1) => { g.beginPath(); g.arc(cx, cy, r, a0 - Math.PI / 2, a1 - Math.PI / 2); };
  g.lineCap = 'round';
  g.strokeStyle = '#1b2029'; g.lineWidth = 4; arc(start, end); g.stroke();
  if (v > 0.001) {
    const [x0, y0] = at(r, start), [x1, y1] = at(r, angle);
    for (let i = 3; i >= 1; i--) {
      const halo = g.createLinearGradient(x0, y0, x1, y1);
      halo.addColorStop(0, rgba(VIOLET, 0.07)); halo.addColorStop(1, rgba(CYAN, 0.12));
      g.strokeStyle = halo; g.lineWidth = 4 + 5 * i; arc(start, angle); g.stroke();
    }
    const line = g.createLinearGradient(x0, y0, x1, y1);
    line.addColorStop(0, VIOLET); line.addColorStop(1, CYAN);
    g.strokeStyle = line; g.lineWidth = 4; arc(start, angle); g.stroke();
  }
  const [dx, dy] = at(r, angle);
  g.fillStyle = rgba(CYAN, 0.35); g.beginPath(); g.arc(dx, dy, 11, 0, Math.PI * 2); g.fill();
  g.fillStyle = '#fff'; g.beginPath(); g.arc(dx, dy, 6, 0, Math.PI * 2); g.fill();
  requestAnimationFrame(draw);
}
requestAnimationFrame(draw);
