// Tresses: opaque C++ API around the Plaits voice (MIT, Emilie Gillet).
#ifndef TRESSES_API_H_
#define TRESSES_API_H_

#include <cstddef>

namespace tresses {

enum Param {
  kFrequency = 0,  // -1..1 (+/- 4 octaves around C4)
  kHarmonics, kTimbre, kMorph,          // 0..1
  kFmAmount, kTimbreAmount, kMorphAmount,  // attenuverters -1..1
  kEngine,         // 0..23
  kDecay, kLpgColour,                   // 0..1
  kGateMode,       // 1 = notes ping the low-pass gate, 0 = drone
  kBend,           // semitones
  kParamCount
};

constexpr int kNumEngines = 24;

struct Handle;
Handle* Create();
void Destroy(Handle* h);
void Init(Handle* h, double host_rate);
void Set(Handle* h, int param, float value);
void NoteOn(Handle* h, float midi_note, float velocity);
void NoteOff(Handle* h);
void Process(Handle* h, float* out_l, float* out_r, size_t frames);
int ActiveEngine(Handle* h);

}  // namespace tresses

#endif  // TRESSES_API_H_
