// WebAssembly glue: one global instance and shared output buffers.
#include "tresses_api.h"

namespace {
tresses::Handle* h = nullptr;
const int kMax = 4096;
float out_l[kMax], out_r[kMax];
}  // namespace

extern "C" {
void tr_init(double rate) { if (!h) h = tresses::Create(); tresses::Init(h, rate); }
float* tr_out_l() { return out_l; }
float* tr_out_r() { return out_r; }
void tr_set(int p, float v) { tresses::Set(h, p, v); }
void tr_note_on(float n, float vel) { tresses::NoteOn(h, n, vel); }
void tr_note_off() { tresses::NoteOff(h); }
void tr_process(int n) {
  if (n > kMax) n = kMax;
  tresses::Process(h, out_l, out_r, static_cast<size_t>(n));
}
int tr_active_engine() { return tresses::ActiveEngine(h); }
}
