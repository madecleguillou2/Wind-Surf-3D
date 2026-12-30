#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "miniaudio.h"
#include "core.hpp"

namespace w3d {

// Synthétiseur audio procédural temps réel (thread-safe via atomics).
// Reproduit le vent, la glisse, le carve, la pluie, le faseyement de voile,
// le sifflement carbone du foil, le filtre passe-bas sous-marin et les impacts.
class WindAudio {
public:
  struct Params {
    std::atomic<float> aw{10.0f};
    std::atomic<float> speed{0.0f};
    std::atomic<float> carve{0.0f};
    std::atomic<float> sailN{0.0f};
    std::atomic<float> foil{0.0f};
    std::atomic<float> storm{0.0f};
    std::atomic<float> luff{0.0f};
    std::atomic<float> air{0.0f};
    std::atomic<float> cav{0.0f};
    std::atomic<float> under{0.0f};
    std::atomic<bool>  muted{false};
  };

  struct OneShot {
    bool active = false;
    int kind = 0; // 0 slap, 1 pump, 2 splash, 3 snap, 4 chime
    float t = 0.0f, dur = 0.2f;
    float freq0 = 400.0f, freq1 = 200.0f, amp = 0.2f;
    float bpState = 0.0f, bpVel = 0.0f;
  };

  Params p;

  bool init() {
    if (ready_) return true;
    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format   = ma_format_f32;
    cfg.playback.channels = 2;
    cfg.sampleRate        = 44100;
    cfg.dataCallback      = &WindAudio::callback;
    cfg.pUserData         = this;
    if (ma_device_init(nullptr, &cfg, &device_) != MA_SUCCESS) return false;
    if (ma_device_start(&device_) != MA_SUCCESS) {
      ma_device_uninit(&device_);
      return false;
    }
    sr_ = static_cast<float>(device_.sampleRate);
    ready_ = true;
    return true;
  }

  void shutdown() {
    if (!ready_) return;
    ma_device_stop(&device_);
    ma_device_uninit(&device_);
    ready_ = false;
  }

  void update(float awMs, float speedMs, float carveVal, float sailNorm,
              bool isFoiling, bool isStorm, bool isLuffing, bool isAir,
              float cavitation, float underAmt, bool muted) {
    p.aw.store(awMs, std::memory_order_relaxed);
    p.speed.store(speedMs, std::memory_order_relaxed);
    p.carve.store(carveVal, std::memory_order_relaxed);
    p.sailN.store(sailNorm, std::memory_order_relaxed);
    p.foil.store(isFoiling ? 1.0f : 0.0f, std::memory_order_relaxed);
    p.storm.store(isStorm ? 1.0f : 0.0f, std::memory_order_relaxed);
    p.luff.store(isLuffing ? 1.0f : 0.0f, std::memory_order_relaxed);
    p.air.store(isAir ? 1.0f : 0.0f, std::memory_order_relaxed);
    p.cav.store(cavitation, std::memory_order_relaxed);
    p.under.store(underAmt, std::memory_order_relaxed);
    p.muted.store(muted, std::memory_order_relaxed);
  }

  void triggerSlap(float intensity = 1.0f) {
    pendingSlap_.store(clampf(intensity, 0.2f, 1.5f), std::memory_order_relaxed);
  }
  void triggerPump(int combo = 0, bool isFoil = false) {
    pendingPump_.store(1 + combo * 2 + (isFoil ? 100 : 0), std::memory_order_relaxed);
  }
  void triggerSplash(float intensity = 1.0f, bool isCarve = false) {
    float val = clampf(intensity, 0.2f, 1.6f) * (isCarve ? -1.0f : 1.0f);
    pendingSplash_.store(val, std::memory_order_relaxed);
  }
  void triggerSnap() {
    pendingSnap_.store(1, std::memory_order_relaxed);
  }
  void triggerChime(float freq = 587.0f, bool chord = false) {
    pendingChime_.store(chord ? -freq : freq, std::memory_order_relaxed);
  }

private:
  ma_device device_{};
  bool ready_ = false;
  float sr_ = 44100.0f;

  // États DSP (exclusivement thread audio)
  uint32_t rng_ = 0xA341316Cu;
  float windLP_ = 0.0f, waterLP_ = 0.0f, carveLP_ = 0.0f, rainLP_ = 0.0f;
  float luffLP_ = 0.0f, masterLP_ = 0.0f;
  float foilPh1_ = 0.0f, foilPh2_ = 0.0f, luffPh_ = 0.0f;
  float time_ = 0.0f;
  OneShot shots_[8]{};

  // Signaux atomiques depuis le thread principal
  std::atomic<float> pendingSlap_{0.0f};
  std::atomic<int>   pendingPump_{0};
  std::atomic<float> pendingSplash_{0.0f};
  std::atomic<int>   pendingSnap_{0};
  std::atomic<float> pendingChime_{0.0f};

  float whiteNoise() {
    rng_ = rng_ * 1664525u + 1013904223u;
    return (static_cast<float>(rng_ >> 8) / 8388608.0f) - 1.0f;
  }

  void spawnShot(int kind, float dur, float f0, float f1, float amp) {
    for (int i = 0; i < 8; ++i) {
      if (!shots_[i].active) {
        shots_[i] = { true, kind, 0.0f, dur, f0, f1, amp, 0.0f, 0.0f };
        return;
      }
    }
    shots_[0] = { true, kind, 0.0f, dur, f0, f1, amp, 0.0f, 0.0f };
  }

  void consumeEvents() {
    float sl = pendingSlap_.exchange(0.0f, std::memory_order_relaxed);
    if (sl > 0.0f) spawnShot(0, 0.12f, 210.0f, 140.0f, clampf(0.17f * sl, 0.04f, 0.28f));

    int pm = pendingPump_.exchange(0, std::memory_order_relaxed);
    if (pm > 0) {
      bool isF = pm >= 100;
      int combo = (pm % 100) / 2;
      float base = isF ? (220.0f + combo * 44.0f) : (310.0f + combo * 50.0f);
      spawnShot(1, isF ? 0.28f : 0.22f, base, base * (isF ? 2.4f : 1.9f), isF ? 0.22f : 0.19f);
    }

    float sp = pendingSplash_.exchange(0.0f, std::memory_order_relaxed);
    if (sp != 0.0f) {
      bool cf = sp < 0.0f;
      float it = std::fabs(sp);
      spawnShot(2, cf ? 0.22f : 0.46f, cf ? 1350.0f : 680.0f, cf ? 520.0f : 160.0f,
                clampf((cf ? 0.14f : 0.28f) * it, 0.05f, 0.42f));
    }

    if (pendingSnap_.exchange(0, std::memory_order_relaxed) != 0) {
      spawnShot(3, 0.15f, 360.0f, 90.0f, 0.30f);
    }

    float ch = pendingChime_.exchange(0.0f, std::memory_order_relaxed);
    if (ch != 0.0f) {
      bool dbl = ch < 0.0f;
      float fr = std::fabs(ch);
      spawnShot(4, 0.30f, fr, fr, 0.14f);
      if (dbl) {
        spawnShot(4, 0.36f, fr * 1.25f, fr * 1.25f, 0.11f);
        spawnShot(4, 0.44f, fr * 1.50f, fr * 1.50f, 0.10f);
      }
    }
  }

  static void callback(ma_device* dev, void* output, const void*, ma_uint32 frameCount) {
    auto* self = static_cast<WindAudio*>(dev->pUserData);
    auto* out = static_cast<float*>(output);
    self->consumeEvents();

    const bool muted = self->p.muted.load(std::memory_order_relaxed);
    if (muted) {
      std::memset(out, 0, frameCount * 2 * sizeof(float));
      return;
    }

    const float aw    = self->p.aw.load(std::memory_order_relaxed);
    const float sp    = self->p.speed.load(std::memory_order_relaxed);
    const float carve = self->p.carve.load(std::memory_order_relaxed);
    const float sn    = self->p.sailN.load(std::memory_order_relaxed);
    const float foil  = self->p.foil.load(std::memory_order_relaxed);
    const float storm = self->p.storm.load(std::memory_order_relaxed);
    const float luff  = self->p.luff.load(std::memory_order_relaxed);
    const float air   = self->p.air.load(std::memory_order_relaxed);
    const float cav   = self->p.cav.load(std::memory_order_relaxed);
    const float under = self->p.under.load(std::memory_order_relaxed);

    const float dt = 1.0f / self->sr_;
    const float windGain  = clampf(aw * 0.0115f, 0.02f, 0.22f);
    const float waterGain = (air > 0.5f) ? 0.0f : clampf(sp * (foil > 0.5f ? 0.0055f : 0.013f), 0.0f, 0.16f);
    const float carveGain = (foil > 0.5f || air > 0.5f) ? 0.0f : clampf(carve * sn * 0.09f, 0.0f, 0.12f);
    const float rainGain  = storm * 0.075f;
    const float luffAmt   = luff * clampf((aw - 3.0f) / 12.0f, 0.0f, 1.0f);
    const float foilSing  = foil * clampf((sp - 5.8f) / 9.0f, 0.0f, 1.0f);
    const float foilFreq  = 410.0f + sp * 38.0f + (cav > 0.0f ? std::sin(self->time_ * 32.0f) * 14.0f * cav : 0.0f);

    const float masterCut = lerpf(16000.0f, 420.0f, clampf(under, 0.0f, 1.0f));
    const float masterAlpha = clampf(TAU * masterCut * dt, 0.01f, 0.92f);

    for (ma_uint32 i = 0; i < frameCount; ++i) {
      float n = self->whiteNoise();

      // Souffle de vent continu
      float wAlpha = clampf(TAU * (320.0f + aw * 48.0f) * dt, 0.01f, 0.6f);
      self->windLP_ += (n - self->windLP_) * wAlpha;

      // Écoulement d'eau & carve
      float waAlpha = clampf(TAU * (620.0f + sp * 85.0f) * dt, 0.02f, 0.7f);
      self->waterLP_ += (n - self->waterLP_) * waAlpha;
      float cAlpha = clampf(TAU * (1400.0f + sn * 1200.0f) * dt, 0.05f, 0.85f);
      self->carveLP_ += (n - self->carveLP_) * cAlpha;
      float rAlpha = clampf(TAU * 2200.0f * dt, 0.05f, 0.85f);
      self->rainLP_ += (n - self->rainLP_) * rAlpha;

      // Faseyement (LFO)
      self->luffPh_ += TAU * (7.5f + aw * 0.65f) * dt;
      if (self->luffPh_ > TAU) self->luffPh_ -= TAU;
      float luffMod = 0.5f + 0.5f * std::sin(self->luffPh_);
      self->luffLP_ += (n - self->luffLP_) * 0.14f;

      // Sifflement du foil en carbone
      self->foilPh1_ += TAU * foilFreq * dt;
      self->foilPh2_ += TAU * (foilFreq * 2.0f) * dt;
      if (self->foilPh1_ > TAU) self->foilPh1_ -= TAU;
      if (self->foilPh2_ > TAU) self->foilPh2_ -= TAU;

      float s = self->windLP_ * windGain
              + self->waterLP_ * waterGain
              + (n - self->carveLP_) * carveGain * 0.5f
              + (n - self->rainLP_) * rainGain * 0.4f
              + self->luffLP_ * luffAmt * luffMod * 0.08f
              + std::sin(self->foilPh1_) * foilSing * 0.036f
              + std::sin(self->foilPh2_) * foilSing * (0.012f + cav * 0.022f);

      // One-shots actifs
      for (int k = 0; k < 8; ++k) {
        auto& sh = self->shots_[k];
        if (!sh.active) continue;
        sh.t += dt;
        if (sh.t >= sh.dur) { sh.active = false; continue; }
        float u = sh.t / sh.dur;
        if (sh.kind == 4) {
          sh.bpState += TAU * sh.freq0 * dt;
          float env = std::min(1.0f, u * 18.0f) * std::pow(1.0f - u, 1.8f);
          float tri = (2.0f / PI) * std::asin(std::sin(sh.bpState));
          s += tri * env * sh.amp;
        } else {
          float f = lerpf(sh.freq0, sh.freq1, u);
          float a = clampf(TAU * f * dt, 0.01f, 0.75f);
          sh.bpState += (n - sh.bpState) * a;
          float env = (sh.kind == 1)
            ? std::sin(u * PI) * std::pow(1.0f - u, 0.42f)
            : std::exp(-u * (sh.kind == 3 ? 6.0f : 4.2f));
          s += sh.bpState * env * sh.amp;
        }
      }

      // Filtre passe-bas global (effet sous-marin)
      self->masterLP_ += (s - self->masterLP_) * masterAlpha;
      float sample = clampf(self->masterLP_ * 0.85f, -0.95f, 0.95f);

      out[i * 2 + 0] = sample;
      out[i * 2 + 1] = sample;
      self->time_ += dt;
    }
  }
};

} // namespace w3d
