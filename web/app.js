// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
const $ = (id) => document.getElementById(id);
const params = { intensity: 0.2, type: 0, mix: 1, outputDb: 0, bypass: false };
let ctx, node, source, buffer, playing = false;

async function engine() {
  if (ctx) return;
  ctx = new AudioContext();
  const wasm = await (await fetch('space-enhancer.wasm')).arrayBuffer();
  await ctx.audioWorklet.addModule('worklet.js');
  node = new AudioWorkletNode(ctx, 'space-enhancer', { outputChannelCount: [2], processorOptions: { wasm } });
  node.port.onmessage = ({ data }) => { $('meter').style.width = `${Math.min(100, data.level * 100)}%`; };
  node.connect(ctx.destination);
  send();
}

function send() {
  node?.port.postMessage({ params });
}

function stop() {
  source?.stop();
  source = null;
  playing = false;
  $('play').textContent = 'Play';
}

function play() {
  if (!buffer) return;
  stop();
  source = ctx.createBufferSource();
  source.buffer = buffer;
  source.loop = true;
  source.connect(node);
  source.start();
  playing = true;
  $('play').textContent = 'Stop';
}

async function load(file) {
  await engine();
  $('dropText').textContent = 'Decoding…';
  try {
    buffer = await ctx.decodeAudioData(await file.arrayBuffer());
    $('dropText').textContent = file.name;
    $('play').disabled = $('bypass').disabled = false;
    play();
  } catch (e) {
    $('dropText').textContent = `Could not decode this file (${e.message})`;
  }
}

$('intensity').addEventListener('input', (e) => {
  params.intensity = +e.target.value;
  $('intensityValue').textContent = `${Math.round(params.intensity * 100)}%`;
  send();
});
$('mix').addEventListener('input', (e) => { params.mix = +e.target.value; send(); });
$('output').addEventListener('input', (e) => { params.outputDb = +e.target.value; send(); });
document.querySelectorAll('.types button').forEach((b) => b.addEventListener('click', () => {
  document.querySelectorAll('.types button').forEach((x) => x.classList.toggle('on', x === b));
  params.type = +b.dataset.type;
  send();
}));
$('play').addEventListener('click', () => (playing ? stop() : play()));
$('bypass').addEventListener('click', () => {
  params.bypass = !params.bypass;
  $('bypass').classList.toggle('on', params.bypass);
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
