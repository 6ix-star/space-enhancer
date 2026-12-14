// Copyright (c) 2026 Timur Maisuradze, SIA SixStarAudio
// SPDX-License-Identifier: MIT
// Runs the WebAssembly build of Space Enhancer on the audio thread, 128 frames at a time.
class SpaceEnhancerProcessor extends AudioWorkletProcessor {
  constructor(options) {
    super();
    this.ready = false;
    this.params = { intensity: 0.2, type: 0, mix: 1, outputDb: 0, bypass: false };
    this.port.onmessage = ({ data }) => {
      if (data.params) Object.assign(this.params, data.params), this.apply();
    };
    WebAssembly.instantiate(options.processorOptions.wasm, {
      env: { emscripten_notify_memory_growth: () => {} },
      wasi_snapshot_preview1: { proc_exit: () => {}, fd_write: () => 0, fd_close: () => 0, fd_seek: () => 0 },
    }).then(({ instance }) => {
      const ex = instance.exports;
      ex._initialize?.();
      this.ex = ex;
      this.dsp = ex.se_create(sampleRate);
      this.left = ex.malloc(128 * 4);
      this.right = ex.malloc(128 * 4);
      this.ready = true;
      this.apply();
    });
    this.frames = 0;
  }

  apply() {
    if (!this.ready) return;
    const p = this.params;
    this.ex.se_set(this.dsp, p.intensity, p.type, p.mix, p.outputDb);
  }

  process(inputs, outputs) {
    const input = inputs[0], output = outputs[0];
    if (!input.length) return true;
    const inL = input[0], inR = input[1] || input[0];
    if (!this.ready || this.params.bypass) {
      output[0].set(inL);
      if (output[1]) output[1].set(inR);
      return true;
    }
    const heap = new Float32Array(this.ex.memory.buffer);
    heap.set(inL, this.left >> 2);
    heap.set(inR, this.right >> 2);
    this.ex.se_process(this.dsp, this.left, this.right, inL.length);
    output[0].set(heap.subarray(this.left >> 2, (this.left >> 2) + inL.length));
    if (output[1]) output[1].set(heap.subarray(this.right >> 2, (this.right >> 2) + inL.length));
    if ((this.frames += inL.length) >= 2048) {
      this.frames = 0;
      this.port.postMessage({ level: this.ex.se_level(this.dsp), reduction: this.ex.se_reduction(this.dsp) });
    }
    return true;
  }
}

registerProcessor('space-enhancer', SpaceEnhancerProcessor);
