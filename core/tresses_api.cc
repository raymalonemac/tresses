// Tresses engine: wraps the Plaits Voice (48 kHz, 12-sample blocks).
#include "tresses_api.h"

#include <cstring>

#include "plaits/dsp/voice.h"
#include "rate_adapter.h"
#include "stmlib/utils/buffer_allocator.h"

using namespace plaits;

namespace tresses {

struct Handle {
  char shared_buffer[16384];
  Voice voice;
  Patch patch;
  Modulations mod;
  RateAdapter<kBlockSize> adapter;
  float p[kParamCount];
  float note = 60.0f;
  bool gate = false;
};

namespace {
float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
}

Handle* Create() { return new Handle(); }
void Destroy(Handle* h) { delete h; }

void Init(Handle* h, double host_rate) {
  std::memset(h->shared_buffer, 0, sizeof(h->shared_buffer));
  stmlib::BufferAllocator allocator(h->shared_buffer, sizeof(h->shared_buffer));
  h->voice.Init(&allocator);
  std::memset(&h->patch, 0, sizeof(h->patch));
  std::memset(&h->mod, 0, sizeof(h->mod));
  const float defaults[kParamCount] = {
    0.0f, 0.5f, 0.5f, 0.5f,   // frequency, harmonics, timbre, morph
    0.0f, 0.0f, 0.0f,         // attenuverters
    8.0f,                     // engine: classic virtual analog
    0.5f, 0.5f,               // decay, lpg colour
    1.0f, 0.0f };             // gate mode, bend
  std::memcpy(h->p, defaults, sizeof(defaults));
  h->gate = false; h->note = 60.0f;
  h->adapter.Init(kSampleRate, host_rate);
}

void Set(Handle* h, int param, float value) {
  if (param >= 0 && param < kParamCount) h->p[param] = value;
}

void NoteOn(Handle* h, float midi_note, float velocity) {
  (void) velocity;
  h->note = midi_note;
  h->gate = true;
}

void NoteOff(Handle* h) { h->gate = false; }

void Process(Handle* h, float* out_l, float* out_r, size_t frames) {
  const float* p = h->p;
  Patch& pa = h->patch;
  pa.note = 60.0f + Clamp(p[kFrequency], -1.0f, 1.0f) * 48.0f;
  pa.harmonics = Clamp(p[kHarmonics], 0.0f, 1.0f);
  pa.timbre = Clamp(p[kTimbre], 0.0f, 1.0f);
  pa.morph = Clamp(p[kMorph], 0.0f, 1.0f);
  pa.frequency_modulation_amount = Clamp(p[kFmAmount], -1.0f, 1.0f);
  pa.timbre_modulation_amount = Clamp(p[kTimbreAmount], -1.0f, 1.0f);
  pa.morph_modulation_amount = Clamp(p[kMorphAmount], -1.0f, 1.0f);
  int e = static_cast<int>(p[kEngine] + 0.5f);
  pa.engine = e < 0 ? 0 : e >= kNumEngines ? kNumEngines - 1 : e;
  pa.decay = Clamp(p[kDecay], 0.0f, 1.0f);
  pa.lpg_colour = Clamp(p[kLpgColour], 0.0f, 1.0f);

  Modulations& m = h->mod;
  m.note = (h->note - 60.0f) + p[kBend];
  m.trigger_patched = p[kGateMode] > 0.5f;
  m.trigger = h->gate ? 1.0f : 0.0f;
  m.level_patched = false;
  m.frequency_patched = m.timbre_patched = m.morph_patched = false;

  h->adapter.Process(nullptr, nullptr, out_l, out_r, frames,
      [h](const float*, const float*, float* l, float* r) {
        Voice::Frame f[kBlockSize];
        h->voice.Render(h->patch, h->mod, f, kBlockSize);
        for (size_t i = 0; i < kBlockSize; ++i) {
          l[i] = f[i].out / 32768.0f;
          r[i] = f[i].aux / 32768.0f;
        }
      });
}

int ActiveEngine(Handle* h) { return h->voice.active_engine(); }

}  // namespace tresses
