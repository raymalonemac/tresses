// Tresses audio worklet: the Plaits voice (WebAssembly) at the device's sample rate.
class TressesProcessor extends AudioWorkletProcessor {
  constructor(options) {
    super();
    const wasi = new Proxy({}, { get: () => () => 0 });
    const mod = new WebAssembly.Module(options.processorOptions.wasm);
    this.e = new WebAssembly.Instance(mod, { wasi_snapshot_preview1: wasi }).exports;
    if (this.e._initialize) this.e._initialize();
    this.e.tr_init(sampleRate);
    this.outA = true; this.outB = true; this.vol = 0.8; this.blocks = 0;
    this.port.onmessage = (ev) => {
      const m = ev.data, e = this.e;
      if (m.t === 'p') e.tr_set(m.id, m.v);
      else if (m.t === 'note') e.tr_note_on(m.n, m.vel);
      else if (m.t === 'off') e.tr_note_off();
      else if (m.t === 'out') { this.outA = m.a; this.outB = m.b; this.vol = m.vol; }
    };
  }
  process(inputs, outputs) {
    const e = this.e, out = outputs[0], n = out[0].length;
    e.tr_process(n);
    const mem = new Float32Array(e.memory.buffer);
    const lp = e.tr_out_l() >> 2, rp = e.tr_out_r() >> 2;
    const L = out[0], R = out[1] || out[0], g = this.vol;
    for (let i = 0; i < n; i++) {
      const a = mem[lp + i], b = mem[rp + i];
      if (this.outA && this.outB) { L[i] = a * g; R[i] = b * g; }
      else if (this.outA) { L[i] = R[i] = a * g; }
      else if (this.outB) { L[i] = R[i] = b * g; }
      else { L[i] = R[i] = 0; }
    }
    if ((++this.blocks & 15) === 0) this.port.postMessage({ engine: e.tr_active_engine() });
    return true;
  }
}
registerProcessor('tresses', TressesProcessor);
