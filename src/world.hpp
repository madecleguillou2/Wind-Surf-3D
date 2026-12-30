#pragma once
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <unordered_map>
#include <vector>
#include "core.hpp"
#include "audio.hpp"

namespace w3d {

struct ChunkKey {
  int cx, cz;
  bool operator==(const ChunkKey& o) const { return cx == o.cx && cz == o.cz; }
};
struct ChunkKeyHash {
  size_t operator()(const ChunkKey& k) const {
    return (static_cast<size_t>(k.cx) * 73856093u) ^ (static_cast<size_t>(k.cz) * 19349663u);
  }
};

struct World {
  float worldOX = 0.0f, worldOZ = 0.0f;
  float bathyCX = 99999.0f, bathyCZ = 99999.0f;
  bool  bathyDirty = true;
  std::vector<uint8_t> bathyRGBA;
  std::vector<float>   bathyHeights;

  std::vector<Massif> heroMassifs;
  std::vector<Massif> activeMassifs;
  std::unordered_map<ChunkKey, std::vector<Massif>, ChunkKeyHash> chunks;
  bool terrainDirty = true;

  std::vector<WaveSpec> wSpec;
  std::vector<EnvSpec>  envSpec;
  std::vector<WarpSpec> warpSpec;
  std::array<WaveComp, NUM_W> waves{};
  std::array<EnvComp, 3>      env{};
  std::array<WarpComp, 2>     warp{};
  std::array<float, NUM_W>    wavePh{};
  std::array<float, 3>        envPh{};
  std::array<float, 2>        warpPh{};
  bool waveInit = false;

  std::array<GustZone, 6> gusts{};
  std::array<glm::vec4, 9> islU{};
  std::array<glm::vec4, CARVE_N> carveU{};
  int carveHead = 0;

  std::array<RaceGate, NUM_GATES> gates{};
  std::vector<GhostSample> ghostBest;
  std::vector<GhostSample> ghostCur;
  float ghostRecT = 0.0f;

  std::array<Particle, MAX_PART> particles{};
  int partHead = 0;
  std::vector<WakePt> wake;
  float wakeEmitT = 0.0f;
  float lastIslSort = -10.0f;
  float runStartDist = 0.0f;

  // Helpers géométriques pour massifs
  static Massif makeMassif(float wx, float wz, float r, float h, float seed,
                           int bio, bool shoal, bool lh, bool wf, bool vil,
                           float bayA = -99.0f, float spitA = -99.0f, float spitLen = -1.0f) {
    Massif m;
    m.wx = wx; m.wz = wz; m.r = r; m.h = h; m.seed = seed;
    m.bio = bio; m.shoal = shoal; m.lh = lh; m.wf = wf; m.vil = vil;
    Rng rng(static_cast<uint32_t>(std::floor(seed * 99991.0f)) ^ 0x5A17u);
    int nL = shoal ? 2 : (3 + static_cast<int>(rng.next() * 3.0f));
    for (int i = 0; i < nL; ++i) {
      float a = (i == 0) ? 0.0f : rng.next() * TAU;
      float d = (i == 0) ? 0.0f : r * (0.26f + rng.next() * 0.38f);
      float lr = r * (i == 0 ? 0.78f : (0.42f + rng.next() * 0.28f));
      float lw = (i == 0) ? 1.0f : (0.52f + rng.next() * 0.46f);
      m.lobes.push_back({ std::cos(a) * d, std::sin(a) * d, lr, lw });
    }
    m.bayA = (bayA > -50.0f) ? bayA : rng.next() * TAU;
    m.spitA = (spitA > -50.0f) ? spitA : (m.bayA + PI * 0.82f + (rng.next() - 0.5f) * 0.5f);
    m.spitLen = (spitLen > 0.0f) ? spitLen : (shoal ? r * 0.95f : r * (0.95f + rng.next() * 0.68f));
    return m;
  }

  void init(const Config& cfg, State& S) {
    bathyRGBA.assign(BATHY_SZ * BATHY_SZ * 4, 0);
    bathyHeights.assign(BATHY_SZ * BATHY_SZ, -8.0f);

    heroMassifs = {
      makeMassif(-355.0f, -365.0f, 164.0f, 72.0f, 1.1f, 2, false, true,  true,  false,  0.72f, -0.20f),
      makeMassif( 365.0f,  315.0f, 148.0f, 32.0f, 3.7f, 0, false, false, false, true,  -2.35f, -2.85f),
      makeMassif( 410.0f, -265.0f, 130.0f, 54.0f, 2.4f, 1, false, false, false, false,  2.25f,  2.62f, 198.0f),
      makeMassif( 218.0f,  -68.0f,  70.0f, -0.26f, 6.3f, 0, true, false, false, false),
      makeMassif(-226.0f,  134.0f,  78.0f, -0.45f, 8.9f, 1, true, false, false, false),
      makeMassif( -22.0f,  258.0f,  66.0f, -0.58f, 5.5f, 0, true, false, false, false),
      makeMassif(-145.0f, -230.0f,  56.0f, -0.72f, 4.2f, 0, true, false, false, false)
    };
    activeMassifs = heroMassifs;

    // 8 portes du parcours slalom autour de la baie centrale
    gates = {{
      {  58.0f,  -36.0f },
      { 126.0f,   28.0f },
      {  68.0f,  112.0f },
      { -34.0f,  132.0f },
      { -118.0f,  52.0f },
      { -104.0f, -54.0f },
      { -22.0f, -124.0f },
      {  16.0f,  -62.0f }
    }};

    for (auto& c : carveU) c = glm::vec4(0, 0, 0, 0.5f);
    for (auto& il : islU) il = glm::vec4(99999, 99999, 1, 0);

    buildWaveSpectrum(cfg.waveSeed);
    syncWaveParams(cfg);
    loadSave(S);
    streamChunks(0.0f, 0.0f, true);
    updateBathy(0.0f, 0.0f, true);
    updGusts(0.0f, 0.0f);
    updNearIslands(0.0f, 0.0f, 0.0f, true);
  }

  // ------------------------------------------------------------
  // Terrain procédural (identique à terrainInfo dans WSV9)
  // ------------------------------------------------------------
  TerrainSample terrainInfo(float wx, float wz) const {
    float d0 = std::hypot(wx, wz);
    float bayOpen = sstep(105.0f, 310.0f, d0);
    float macro = fbm2(wx * 0.0028f, wz * 0.0028f);
    float mid   = fbm2(wx * 0.011f + 4.2f, wz * 0.011f - 2.1f);
    float fine  = fbm2(wx * 0.045f - 1.7f, wz * 0.045f + 8.3f);
    float dropOff = sstep(0.52f, 0.66f, macro);
    float y = lerpf(-5.6f, -23.5f, bayOpen * lerpf(0.65f, 1.05f, dropOff))
            + (macro - 0.45f) * 10.5f * (0.32f + 0.68f * bayOpen)
            + (mid - 0.5f) * 3.1f + (fine - 0.5f) * 0.85f;
    float rockMask = 0.0f, algaeMask = 0.0f;

    for (const auto& m : activeMassifs) {
      float dx = wx - m.wx, dz = wz - m.wz;
      float maxR = m.r * 2.28f + m.spitLen * 0.55f;
      if (dx * dx + dz * dz > maxR * maxR) continue;
      float dMin = 99.0f, elev = 0.0f;
      for (const auto& lb : m.lobes) {
        float u = std::hypot(dx - lb.ox, dz - lb.oz) / lb.lr;
        if (u < 1.95f) {
          elev = std::max(elev, std::pow(clampf(1.0f - u / 1.45f, 0.0f, 1.0f), 1.5f) * lb.lw);
          dMin = std::min(dMin, u);
        }
      }
      float ang = std::atan2(dz, dx), dist = std::hypot(dx, dz);
      float sx = std::cos(m.spitA), sz = std::sin(m.spitA);
      float al = dx * sx + dz * sz;
      float cr = std::fabs(-dx * sz + dz * sx) + std::sin(al * 0.035f + m.seed) * 9.0f;
      float spit = 0.0f;
      if (al > 0.0f && al < m.spitLen + m.r * 0.65f) {
        float tS = clampf((al - m.r * 0.3f) / m.spitLen, 0.0f, 1.0f);
        float wS = lerpf(m.r * 0.36f, 14.0f, tS);
        if (cr < wS) spit = (1.0f - cr / wS) * (1.0f - cr / wS) * sstep(0.0f, 0.15f, tS) * (1.0f - sstep(0.68f, 1.0f, tS));
      }
      if (m.shoal) {
        float bump = elev * (0.78f + 0.44f * mid) + spit * 0.58f;
        if (bump > 0.01f) {
          float shoalTop = (m.h + 0.55f * mid) - 0.16f;
          float tY = lerpf(y, shoalTop, sstep(0.06f, 0.78f, bump));
          y = std::max(y, tY);
          if (tY > -6.2f) algaeMask = std::max(algaeMask, clampf((mid - 0.28f) * 1.8f, 0.0f, 1.0f) * sstep(-8.5f, -1.2f, tY));
        }
      } else {
        float bayAngD = std::fabs(normA(ang - m.bayA));
        float bayCarve = (bayAngD < 0.88f && dist > m.r * 0.20f && dist < m.r * 1.38f)
          ? std::cos(bayAngD / 0.88f * PI * 0.5f) * sstep(m.r * 0.20f, m.r * 0.66f, dist) * (1.0f - sstep(m.r * 0.98f, m.r * 1.38f, dist))
          : 0.0f;
        float shelf = sstep(1.94f, 0.98f, dMin);
        if (shelf > 0.001f || spit > 0.001f) {
          float rg = ridge2(wx * 0.015f + m.seed * 3.0f, wz * 0.015f - m.seed * 2.0f);
          float core = clampf(elev - bayCarve * 0.58f, 0.0f, 1.25f);
          float mh = -10.0f;
          if (core > 0.33f) {
            float cu = clampf((core - 0.33f) / 0.68f, 0.0f, 1.0f);
            if (m.bio == 2) {
              float spire = std::pow(cu, 1.18f) * (0.62f + 0.72f * rg);
              mh = lerpf(2.2f, m.h, spire) + (mid - 0.5f) * 5.2f;
            } else if (m.bio == 1) {
              float cliff = sstep(0.0f, 0.14f, cu) * 0.32f + std::floor(cu * 5.0f) / 5.0f * 0.22f + cu * 0.46f;
              mh = lerpf(3.4f, m.h, cliff) * (0.76f + 0.46f * rg) + (mid - 0.5f) * 3.4f;
            } else {
              float dune = std::pow(cu, 1.38f) * (0.75f + 0.38f * rg);
              mh = lerpf(1.1f, m.h, dune) + (mid - 0.5f) * 2.8f;
            }
          } else if (core > 0.14f) {
            mh = lerpf(-1.5f, 1.5f, (core - 0.14f) / 0.19f) + (fine - 0.5f) * 0.45f;
          } else {
            mh = lerpf(-15.5f, -1.5f, sstep(0.0f, 0.14f, core));
          }
          if (bayCarve > 0.12f) mh = std::min(mh, lerpf(mh, -1.55f + (mid - 0.5f) * 0.9f, clampf((bayCarve - 0.12f) * 1.65f, 0.0f, 1.0f)));
          y = lerpf(y, std::max(y, mh), std::max(shelf, spit * 0.22f));
          if (spit > 0.05f) y = std::max(y, lerpf(-4.8f, -0.48f + (fine - 0.5f) * 0.42f, spit));
          if (m.lh && dist < m.r * 0.32f) y = lerpf(y, m.h * 0.68f, 0.42f * (1.0f - dist / (m.r * 0.32f)));
        }
      }
    }
    float arenaSafe = 1.0f - sstep(115.0f, 152.0f, d0);
    if (arenaSafe > 0.0f && y > -3.6f) y = lerpf(y, -3.8f, arenaSafe);
    return { y, rockMask, algaeMask };
  }

  float terrainH(float wx, float wz) const { return terrainInfo(wx, wz).y; }

  // ------------------------------------------------------------
  // Spectre de vagues warpe Gerstner (12 composantes)
  // ------------------------------------------------------------
  void buildWaveSpectrum(int seed) {
    Rng rng(static_cast<uint32_t>(seed) * 2654435761u ^ 0x9E3779B9u);
    wSpec.clear(); envSpec.clear(); warpSpec.clear();

    const float swLens[NUM_SW] = { 52.0f, 37.2f, 28.1f, 22.4f, 18.6f };
    const float swRel[NUM_SW]  = {
      0.0f, (rng.next() * 2.0f - 1.0f) * 0.26f,
      (rng.next() < 0.5f ? -1.0f : 1.0f) * (0.5f + rng.next() * 0.38f),
      (rng.next() < 0.5f ? -1.0f : 1.0f) * (0.86f + rng.next() * 0.5f),
      (rng.next() < 0.5f ? -1.0f : 1.0f) * (1.22f + rng.next() * 0.7f)
    };
    const float swCross[NUM_SW] = { 0.0f, 0.0f, 0.52f, 0.82f, 1.0f };
    const float swW[NUM_SW]     = { 1.0f, 0.84f, 0.68f, 0.54f, 0.42f };

    for (int i = 0; i < NUM_SW; ++i) {
      float len = swLens[i] * (0.92f + rng.next() * 0.16f);
      float k = TAU / len;
      wSpec.push_back({ 0, len, k, std::sqrt(GRAV * k) * (0.96f + rng.next() * 0.08f),
                        swRel[i], swCross[i], swW[i] * (0.86f + rng.next() * 0.28f),
                        0.42f + rng.next() * 0.38f, 0.14f + rng.next() * 0.14f, rng.next() * TAU });
    }

    const float chLens[NUM_CH] = { 16.8f, 14.1f, 11.9f, 10.2f, 8.8f, 7.7f, 6.8f };
    for (int i = 0; i < NUM_CH; ++i) {
      float len = chLens[i] * (0.94f + rng.next() * 0.12f);
      float k = TAU / len;
      float t = static_cast<float>(i) / static_cast<float>(NUM_CH - 1);
      float sgn = ((i % 2 == 0) ? 1.0f : -1.0f) * (rng.next() < 0.2f ? -1.0f : 1.0f);
      float rel = sgn * (0.08f + std::pow(rng.next(), 0.85f) * lerpf(0.55f, 1.18f, t));
      wSpec.push_back({ 1, len, k, std::sqrt(GRAV * k) * (0.96f + rng.next() * 0.08f),
                        rel, 0.0f, std::pow(len / 16.8f, 0.74f) * (0.82f + rng.next() * 0.36f),
                        0.88f + t * 0.48f + rng.next() * 0.24f, 0.20f + rng.next() * 0.16f, rng.next() * TAU });
    }

    const float envLens[3] = { 166.0f, 118.0f, 83.0f };
    const float carLen[3]  = { 36.0f, 16.0f, 9.5f };
    for (int i = 0; i < 3; ++i) {
      float len = envLens[i] * (0.9f + rng.next() * 0.2f);
      float k = TAU / len;
      float cg = 0.5f * std::sqrt(GRAV / (TAU / carLen[i]));
      float rel = (i == 0) ? 0.0f : (rng.next() < 0.5f ? -1.0f : 1.0f) * (0.62f + rng.next() * 0.45f);
      envSpec.push_back({ k, k * cg * (0.88f + rng.next() * 0.24f), rel, rng.next() * TAU, i == 2 });
    }

    const float wpLens[2] = { 96.0f, 148.0f };
    float wpBase = rng.next() * TAU;
    for (int i = 0; i < 2; ++i) {
      float len = wpLens[i] * (0.92f + rng.next() * 0.16f);
      warpSpec.push_back({ TAU / len, i == 0 ? 2.65f : 3.25f, 0.12f + rng.next() * 0.08f,
                           wpBase + i * (PI * 0.5f + (rng.next() - 0.5f) * 0.28f), rng.next() * TAU });
    }
    waveInit = false;
  }

  void syncWaveParams(const Config& cfg) {
    float wFrom = cfg.windDirDeg * D2R;
    float dwA = wFrom + PI;
    float swA = dwA + cfg.swellOffsetDeg * D2R;
    float wBase = clampf(cfg.windKts / 20.0f, 0.35f, 1.85f);

    for (int i = 0; i < NUM_W; ++i) {
      const auto& sp = wSpec[i];
      float ang = (sp.ch ? dwA : swA) + sp.rel * (0.55f + cfg.waveChaos * 0.85f);
      float dx = std::sin(ang), dz = std::cos(ang);
      float amp = sp.w * (sp.ch ? 0.14f : 0.36f) * wBase;
      float kp = clampf(sp.st * cfg.waveSteep * (0.78f + cfg.waveChaos * 0.28f), 0.25f, 1.8f);
      float avg = std::exp(-kp) * (1.0f + kp * kp * 0.24f);
      float nrm = 1.0f / std::max(0.25f, 1.0f - avg);
      waves[i] = { dx, dz, amp, sp.k, sp.spd, sp.lean * cfg.waveSteep, kp, nrm, avg, sp.ph0, 0.28f * cfg.waveSteep, sp.ch };
      if (!waveInit) wavePh[i] = sp.ph0;
    }
    for (int i = 0; i < 3; ++i) {
      float ang = (envSpec[i].isCh ? dwA : swA) + envSpec[i].rel;
      env[i] = { std::sin(ang), std::cos(ang), envSpec[i].k, envSpec[i].spd, envSpec[i].ph0 };
      if (!waveInit) envPh[i] = envSpec[i].ph0;
    }
    for (int i = 0; i < 2; ++i) {
      float ang = dwA + warpSpec[i].rel;
      warp[i] = { std::sin(ang), std::cos(ang), warpSpec[i].k, warpSpec[i].amp, warpSpec[i].spd, warpSpec[i].ph0 };
      if (!waveInit) warpPh[i] = warpSpec[i].ph0;
    }
    waveInit = true;
  }

  float waveH(float x, float z, float t, const Config& cfg) const {
    float swS = cfg.swellScale, chS = cfg.chopScale;
    if (swS <= 0.001f && chS <= 0.001f) return 0.0f;
    float qx = x, qz = z;
    if (cfg.waveChaos > 0.001f) {
      for (int i = 0; i < 2; ++i) {
        const auto& wp = warp[i];
        float s = std::sin((x * wp.dx + z * wp.dz) * wp.k + warpPh[i] - t * wp.spd) * (wp.amp * cfg.waveChaos);
        qx += -wp.dz * s;
        qz +=  wp.dx * s;
      }
    }
    float swEnv = 1.0f, chEnv = 1.0f;
    if (cfg.waveGroup > 0.001f) {
      float e0 = std::sin((x * env[0].dx + z * env[0].dz) * env[0].k + envPh[0] - t * env[0].spd);
      float e1 = std::sin((x * env[1].dx + z * env[1].dz) * env[1].k + envPh[1] - t * env[1].spd);
      float e2 = std::sin((x * env[2].dx + z * env[2].dz) * env[2].k + envPh[2] - t * env[2].spd);
      swEnv = clampf(1.0f + (0.48f * e0 + 0.34f * e1 + 0.18f * e2) * 0.65f * cfg.waveGroup, 0.32f, 1.65f);
      chEnv = clampf(1.0f + (0.50f * e1 + 0.50f * e2) * 0.45f * cfg.waveGroup, 0.55f, 1.45f);
    }
    float h = 0.0f;
    for (int i = 0; i < NUM_W; ++i) {
      const auto& w = waves[i];
      float sc = w.ch ? (chS * chEnv) : (swS * swEnv);
      float a = w.amp * sc;
      if (a < 0.0002f) continue;
      float ph = (qx * w.dx + qz * w.dz) * w.k + wavePh[i] - t * w.spd;
      float u = ph - w.lean * std::sin(ph);
      h += a * (std::exp(w.kp * (std::sin(u) - 1.0f)) - w.avg) * w.nrm;
    }
    float bed = terrainH(x + worldOX, z + worldOZ);
    float d = std::max(0.0f, -bed);
    float shoalPeak = 1.0f + 0.42f * sstep(4.2f, 1.4f, d) * (1.0f - sstep(1.4f, 0.35f, d));
    float shoalFade = sstep(0.12f, 1.35f, d);
    return h * shoalPeak * lerpf(0.26f, 1.0f, shoalFade);
  }

  // ------------------------------------------------------------
  // Streaming des chunks d'archipel & bathymétrie 128x128
  // ------------------------------------------------------------
  void streamChunks(float px, float pz, bool sync = false) {
    int pcx = static_cast<int>(std::floor((px + worldOX) / CHUNK));
    int pcz = static_cast<int>(std::floor((pz + worldOZ) / CHUNK));
    bool dirty = false;

    for (auto it = chunks.begin(); it != chunks.end(); ) {
      if (std::abs(it->first.cx - pcx) > CHUNK_RAD + 1 || std::abs(it->first.cz - pcz) > CHUNK_RAD + 1) {
        it = chunks.erase(it);
        dirty = true;
      } else {
        ++it;
      }
    }

    int generated = 0;
    for (int dx = -CHUNK_RAD; dx <= CHUNK_RAD; ++dx) {
      for (int dz = -CHUNK_RAD; dz <= CHUNK_RAD; ++dz) {
        ChunkKey k{ pcx + dx, pcz + dz };
        if (chunks.find(k) != chunks.end()) continue;
        std::vector<Massif> list;
        float r0 = hash2(k.cx, k.cz, 11);
        if (r0 < 0.52f) {
          float r1 = hash2(k.cx, k.cz, 12), r2 = hash2(k.cx, k.cz, 13);
          float r3 = hash2(k.cx, k.cz, 14), r4 = hash2(k.cx, k.cz, 15), r5 = hash2(k.cx, k.cz, 16);
          bool isShoal = r0 > 0.34f;
          float rad = isShoal ? (68.0f + r3 * 52.0f) : (118.0f + r3 * 88.0f);
          float mo = CHUNK * 0.5f - rad - 75.0f;
          float wx = k.cx * CHUNK + CHUNK * 0.5f + (r1 * 2.0f - 1.0f) * mo;
          float wz = k.cz * CHUNK + CHUNK * 0.5f + (r2 * 2.0f - 1.0f) * mo;
          bool ok = std::hypot(wx, wz) > 560.0f;
          if (ok) {
            for (const auto& hm : heroMassifs) {
              if (std::hypot(wx - hm.wx, wz - hm.wz) < hm.r + rad + 140.0f) { ok = false; break; }
            }
          }
          if (ok) {
            int bio = r4 < 0.35f ? 0 : (r4 < 0.72f ? 1 : 2);
            list.push_back(makeMassif(wx, wz, rad, isShoal ? (-0.25f - r4 * 0.55f) : (34.0f + r4 * 48.0f),
                                      r1 * 13.7f + r2 * 7.3f + k.cx * 0.41f + k.cz * 0.29f,
                                      bio, isShoal, !isShoal && rad > 145.0f && r5 > 0.78f,
                                      !isShoal && r4 > 0.66f && r5 > 0.45f, !isShoal && r5 > 0.68f));
          }
        }
        chunks.emplace(k, std::move(list));
        dirty = true;
        if (!sync && ++generated >= 1) goto done_gen;
      }
    }
  done_gen:
    if (dirty) {
      activeMassifs = heroMassifs;
      for (const auto& kv : chunks) {
        for (const auto& m : kv.second) activeMassifs.push_back(m);
      }
      terrainDirty = true;
      bathyDirty = true;
    }
  }

  void updateBathy(float px, float pz, bool force = false) {
    if (!force && std::hypot(px - bathyCX, pz - bathyCZ) < 42.0f) return;
    bathyCX = px; bathyCZ = pz;
    for (int iz = 0; iz < BATHY_SZ; ++iz) {
      float lz = pz + (static_cast<float>(iz) / (BATHY_SZ - 1) - 0.5f) * BATHY_SPAN;
      for (int ix = 0; ix < BATHY_SZ; ++ix) {
        float lx = px + (static_cast<float>(ix) / (BATHY_SZ - 1) - 0.5f) * BATHY_SPAN;
        float y = terrainH(lx + worldOX, lz + worldOZ);
        int idx = iz * BATHY_SZ + ix;
        bathyHeights[idx] = y;
        uint8_t enc = static_cast<uint8_t>(clampf((y - BED_MIN) / BED_RNG, 0.0f, 1.0f) * 255.0f);
        bathyRGBA[idx * 4 + 0] = enc;
        bathyRGBA[idx * 4 + 1] = enc;
        bathyRGBA[idx * 4 + 2] = enc;
        bathyRGBA[idx * 4 + 3] = 255;
      }
    }
    bathyDirty = true;
  }

  void updGusts(float px, float pz) {
    int gcx = static_cast<int>(std::floor((px + worldOX) / GUST_CELL));
    int gcz = static_cast<int>(std::floor((pz + worldOZ) / GUST_CELL));
    std::vector<GustZone> cand;
    for (int dx = -1; dx <= 1; ++dx) {
      for (int dz = -1; dz <= 1; ++dz) {
        int cx = gcx + dx, cz = gcz + dz;
        float lx = cx * GUST_CELL + (0.18f + hash2(cx, cz, 101) * 0.64f) * GUST_CELL - worldOX;
        float lz = cz * GUST_CELL + (0.18f + hash2(cx, cz, 102) * 0.64f) * GUST_CELL - worldOZ;
        cand.push_back({ lx, lz, 23.0f + hash2(cx, cz, 103) * 12.0f, 1.34f + hash2(cx, cz, 104) * 0.16f });
      }
    }
    std::sort(cand.begin(), cand.end(), [&](const GustZone& a, const GustZone& b) {
      return (a.wx - px) * (a.wx - px) + (a.wz - pz) * (a.wz - pz) <
             (b.wx - px) * (b.wx - px) + (b.wz - pz) * (b.wz - pz);
    });
    for (int i = 0; i < 6; ++i) gusts[i] = cand[i];
  }

  void updNearIslands(float px, float pz, float t, bool force = false) {
    if (!force && t - lastIslSort < 0.25f) return;
    lastIslSort = t;
    std::vector<std::pair<float, glm::vec4>> arr;
    for (const auto& m : activeMassifs) {
      if (m.shoal) continue;
      float lx = m.wx - worldOX, lz = m.wz - worldOZ;
      float d2 = (lx - px) * (lx - px) + (lz - pz) * (lz - pz);
      arr.push_back({ d2, glm::vec4(lx, lz, m.r, m.h) });
    }
    std::sort(arr.begin(), arr.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (int i = 0; i < 9; ++i) {
      islU[i] = (i < static_cast<int>(arr.size())) ? arr[i].second : glm::vec4(99999, 99999, 1, 0);
    }
  }

  void islWindCalm(float x, float z, float wFrom, float& wMul, bool& inLee, bool& venturi) const {
    float dwX = -std::sin(wFrom), dwZ = -std::cos(wFrom);
    wMul = 1.0f;
    bool left = false, right = false;
    for (int i = 0; i < 9; ++i) {
      const auto& il = islU[i];
      if (il.z < 8.0f || il.w < 6.0f) continue;
      float dx = x - il.x, dz = z - il.y;
      float along = dx * dwX + dz * dwZ;
      float crS = -dx * dwZ + dz * dwX;
      float cr = std::fabs(crS);
      if (along > 0.0f && along < il.z * 3.8f && cr < il.z * 1.15f) {
        float s = (1.0f - along / (il.z * 3.8f)) * (1.0f - cr / (il.z * 1.15f));
        wMul = std::min(wMul, clampf(1.0f - s * clampf(il.w / 28.0f, 0.32f, 0.66f), 0.44f, 1.0f));
      }
      if (along > -il.z * 0.8f && along < il.z * 1.5f && cr > il.z * 0.72f && cr < il.z * 2.4f) {
        if (crS < 0.0f) left = true; else right = true;
      }
    }
    venturi = left && right;
    if (venturi) wMul *= 1.26f;
    inLee = wMul < 0.82f;
  }

  // ------------------------------------------------------------
  // Polaire de voile & écoute optimale
  // ------------------------------------------------------------
  static void sailPolar(float a, float& cl, float& cd) {
    float d = clampf(a * R2D, 0.0f, 180.0f);
    if (d > 90.0f) {
      sailPolar((180.0f - d) * D2R, cl, cd);
      cl = -cl * 0.58f;
      cd *= 0.92f;
      return;
    }
    if (d < 17.0f) {
      float t = d / 17.0f;
      cl = 1.48f * std::sin(t * PI * 0.5f);
      cd = 0.055f + 0.095f * t * t;
    } else if (d < 38.0f) {
      float s = sstep(17.0f, 38.0f, d);
      cl = lerpf(1.48f, 0.90f, s);
      cd = lerpf(0.15f, 0.54f, s);
    } else {
      float t = (d - 38.0f) / 52.0f;
      cl = lerpf(0.90f, 0.0f, t);
      cd = lerpf(0.54f, 1.32f, std::sin(t * PI * 0.5f));
    }
  }

  static float optSheet(float awx, float awz) {
    float m = std::hypot(awx, awz);
    if (m < 0.35f) return 22.0f * D2R;
    float aw = std::acos(clampf(awz / m, -1.0f, 1.0f)) * R2D;
    return aw > 130.0f
      ? clampf((aw - 90.0f) * D2R, 52.0f * D2R, SH_MAX)
      : clampf((aw - (aw < 26.0f ? 11.5f : (aw < 50.0f ? 15.5f : 18.0f))) * D2R, SH_MIN, 76.0f * D2R);
  }

  void spawnSpray(float x, float y, float z, float vx, float vy, float vz, float size, float life, float alpha) {
    auto& pt = particles[partHead];
    partHead = (partHead + 1) % MAX_PART;
    pt.alive = true;
    pt.x = x; pt.y = y; pt.z = z;
    pt.vx = vx; pt.vy = vy; pt.vz = vz;
    pt.size = size; pt.life = 0.0f; pt.maxLife = life; pt.alpha = alpha;
  }

  // ------------------------------------------------------------
  // Démarrage / réinitialisation d'une session
  // ------------------------------------------------------------
  void startGame(GameMode mode, State& S, const Config& cfg) {
    S.mode = mode;
    S.x = 0.0f; S.z = 0.0f;
    S.y = waveH(0.0f, 0.0f, S.t, cfg);
    S.vx = 0.0f; S.vz = 0.0f; S.vy = 0.0f;
    S.yaw = (cfg.windDirDeg + 95.0f) * D2R;
    S.yawVel = 0.0f; S.heel = 0.0f; S.pitch = 0.0f;
    S.sheet = 22.0f * D2R; S.tack = 1.0f;
    S.foilH = 0.0f; S.foiling = false; S.planing = false;
    S.inAir = false; S.wipeout = false; S.wipeoutT = 0.0f;
    S.inJibe = false; S.inTack = false; S.maneuverT = 0.0f;
    S.rampCharge = 0.0f; S.airTime = 0.0f; S.airPeak = 0.0f;
    S.spinAcc = 0.0f; S.loopPitch = 0.0f;
    S.gateIdx = 0; S.raceTime = 0.0f; S.score = 0;
    S.runDist = 0.0f; S.runTime = 0.0f; S.run200Kts = 0.0f;
    wake.clear();
    ghostCur.clear();
    ghostRecT = 0.0f;
    for (auto& p : particles) p.alive = false;
    S.showToast(mode == GameMode::Race ? "COURSE SLALOM — PASSEZ LA PORTE 1" : "EXPLORATION INFINIE", 2.4f);
  }

  void triggerManeuver(State& S, WindAudio& audio) {
    if (S.mode == GameMode::Title || S.inJibe || S.inTack || S.wipeout || S.inAir) return;
    float wFrom = S.wFrom;
    float headRel = std::fabs(normA(S.yaw - wFrom));
    if (headRel < 75.0f * D2R) {
      S.inTack = true;
      S.maneuverDur = 1.55f;
      S.showToast("VIREMENT DE BORD", 1.2f);
    } else {
      S.inJibe = true;
      S.maneuverDur = 1.35f;
      S.showToast("POWER JIBE", 1.2f);
    }
    S.maneuverT = 0.0f;
    audio.triggerSplash(0.85f, true);
  }

  void triggerPump(State& S, const Config& cfg, WindAudio& audio) {
    if (S.pumpCooldown > 0.0f || S.wipeout || S.inAir) return;
    bool isF = cfg.setup == SetupType::Foil;
    S.pumpTimer = 0.34f;
    S.pumpCooldown = 0.52f;
    S.pumpCombo = std::min(S.pumpCombo + 1, 5);
    float boost = isF ? 1.55f : 1.05f;
    S.vx += std::sin(S.yaw) * boost;
    S.vz += std::cos(S.yaw) * boost;
    if (isF) S.foilH += 0.14f;
    audio.triggerPump(S.pumpCombo, isF);
    S.score += 15 * S.pumpCombo;
  }

  // ------------------------------------------------------------
  // Physique 4 points (voile, carène, aileron / hydrofoil, houle)
  // ------------------------------------------------------------
  void step(float dt, const Config& cfg, InputState& in, State& S, WindAudio& audio) {
    dt = clampf(dt, 0.001f, 0.045f);
    S.t += dt;
    S.wFrom = cfg.windDirDeg * D2R;
    if (S.toastT > 0.0f) S.toastT -= dt;
    if (in.jumpBuf > 0.0f) in.jumpBuf -= dt;
    if (S.lensSpray > 0.0f) S.lensSpray = std::max(0.0f, S.lensSpray - dt * 0.45f);
    if (S.pumpTimer > 0.0f) S.pumpTimer -= dt;
    if (S.pumpCooldown > 0.0f) S.pumpCooldown -= dt;
    else if (S.pumpCombo > 0) S.pumpCombo = 0;

    // Mode écran titre : démo de glisse automatique en rond
    if (S.mode == GameMode::Title) {
      float ang = S.t * 0.11f;
      S.x = std::cos(ang) * 42.0f;
      S.z = std::sin(ang) * 42.0f;
      S.yaw = std::atan2(-std::sin(ang), std::cos(ang));
      S.boardY = waveH(S.x, S.z, S.t, cfg);
      S.y = S.boardY + (cfg.setup == SetupType::Foil ? 0.55f : 0.04f);
      S.speed = 9.2f;
      S.heel = 0.22f;
      S.sailCamb = 0.72f;
      S.sailFlut = 0.02f;
      S.sailTwist = 0.24f;
      S.foiling = (cfg.setup == SetupType::Foil);
      S.planing = true;
      updNearIslands(S.x, S.z, S.t);
      return;
    }

    const bool isF = (cfg.setup == SetupType::Foil);
    const bool isPro = (cfg.simMode == SimMode::Pro);

    // Origine flottante pour conserver la précision GPU à grande distance
    if (std::fabs(S.x) > SHIFT_DIST || std::fabs(S.z) > SHIFT_DIST) {
      float sx = S.x, sz = S.z;
      worldOX += sx; worldOZ += sz;
      S.x -= sx; S.z -= sz;
      bathyCX -= sx; bathyCZ -= sz;
      for (auto& g : gates) { g.x -= sx; g.z -= sz; }
      for (auto& wp : wake) { wp.x -= sx; wp.z -= sz; }
      for (auto& p : particles) { p.x -= sx; p.z -= sz; }
      terrainDirty = true;
      bathyDirty = true;
    }

    streamChunks(S.x, S.z, false);
    updateBathy(S.x, S.z, false);
    updGusts(S.x, S.z);
    updNearIslands(S.x, S.z, S.t, false);

    // État waterstart après chute
    if (S.wipeout) {
      S.wipeoutT -= dt;
      S.vx = dampf(S.vx, 0.0f, 3.2f, dt);
      S.vz = dampf(S.vz, 0.0f, 3.2f, dt);
      S.speed = std::hypot(S.vx, S.vz);
      S.boardY = waveH(S.x, S.z, S.t, cfg);
      S.y = dampf(S.y, S.boardY - 0.12f, 5.0f, dt);
      S.heel = dampf(S.heel, -1.25f * S.tack, 4.0f, dt);
      S.pitch = dampf(S.pitch, 0.0f, 4.0f, dt);
      S.foilH = dampf(S.foilH, 0.0f, 5.0f, dt);
      if (S.wipeoutT <= 0.0f) {
        S.wipeout = false;
        S.heel = 0.0f;
        S.showToast("WATERSTART OK", 1.2f);
      }
      audio.update(cfg.windKts / KTS, S.speed, 0.0f, 0.0f, false, cfg.timeOfDay == TimeOfDay::Storm, false, false, 0.0f, S.underwater, cfg.muted);
      return;
    }

    // Vent réel local (rafales + dévente/venturi autour des îles)
    float gustMul = 1.0f;
    for (int i = 0; i < 6; ++i) {
      float d = std::hypot(S.x - gusts[i].wx, S.z - gusts[i].wz);
      if (d < gusts[i].r) {
        float g = (1.0f - d / gusts[i].r);
        gustMul = std::max(gustMul, lerpf(1.0f, gusts[i].b, g * cfg.gustIntensity));
      }
    }
    float islMul = 1.0f;
    islWindCalm(S.x, S.z, S.wFrom, islMul, S.inLee, S.venturi);
    float twMs = (cfg.windKts / KTS) * gustMul * islMul * (1.0f + 0.08f * std::sin(S.t * 0.45f) * cfg.gustIntensity);
    S.twKts = twMs * KTS;

    // Vent apparent dans le repère de la planche
    float twX = -std::sin(S.wFrom) * twMs;
    float twZ = -std::cos(S.wFrom) * twMs;
    float awX = twX - S.vx;
    float awZ = twZ - S.vz;
    float awMs = std::hypot(awX, awZ);
    S.awKts = awMs * KTS;

    float fwdX = std::sin(S.yaw), fwdZ = std::cos(S.yaw);
    float rgtX = std::cos(S.yaw), rgtZ = -std::sin(S.yaw);
    float awFwd = -(awX * fwdX + awZ * fwdZ);
    float awLat = -(awX * rgtX + awZ * rgtZ);
    float awAng = std::atan2(std::fabs(awLat), awFwd);
    S.awaDeg = awAng * R2D;
    if (!S.inJibe && !S.inTack && std::fabs(awLat) > 1.2f) {
      S.tack = (awLat >= 0.0f) ? 1.0f : -1.0f;
    }

    // Commande d'écoute (manuelle ou auto-trim)
    if (cfg.autoTrim) {
      float opt = optSheet(std::fabs(awLat), awFwd);
      S.sheet = dampf(S.sheet, opt, 4.5f, dt);
    } else {
      if (in.sheetIn)  S.sheet = clampf(S.sheet - 0.95f * dt, SH_MIN, SH_MAX);
      if (in.sheetOut) S.sheet = clampf(S.sheet + 0.95f * dt, SH_MIN, SH_MAX);
    }

    float aoa = clampf(awAng - S.sheet, -0.35f, PI * 0.6f);
    S.aoaDeg = aoa * R2D;
    S.luffing = (aoa < 4.5f * D2R);
    S.stalling = (aoa > 34.0f * D2R);

    float cl = 0.0f, cd = 0.0f;
    if (aoa > 0.0f) sailPolar(aoa, cl, cd);
    float dynA = 0.5f * RHO_AIR * awMs * awMs * SAIL_A;
    float sLift = dynA * cl * (S.inJibe ? 0.55f : 1.0f);
    float sDrag = dynA * cd;
    S.liftN = sLift;
    S.dragN = sDrag;

    // Projection force vélique -> poussée & gîte
    float sinAW = std::sin(awAng), cosAW = std::cos(awAng);
    float drive = sLift * sinAW - sDrag * cosAW;
    if (S.pumpTimer > 0.0f) drive += isF ? 185.0f : 130.0f;
    float sideF = sLift * cosAW + sDrag * sinAW;

    // Manœuvres assistées (Power Jibe / Virement)
    float steerIn = (in.left ? 1.0f : 0.0f) - (in.right ? 1.0f : 0.0f);
    if (S.inJibe || S.inTack) {
      S.maneuverT += dt;
      float p = clampf(S.maneuverT / S.maneuverDur, 0.0f, 1.0f);
      float w = jibeYawW(p);
      float dir = S.inJibe ? -S.tack : S.tack;
      S.yawVel = dir * w * (S.inJibe ? 2.6f : 2.15f);
      S.carve = lerpf(S.carve, dir * 0.92f, 8.0f * dt);
      if (p >= 1.0f) {
        S.inJibe = false; S.inTack = false;
        S.tack = -S.tack;
        S.score += 120;
        S.showToast("MANŒUVRE RÉUSSIE ! +120", 1.3f);
        audio.triggerChime(659.0f, false);
      }
    } else {
      float turnRate = S.inAir ? 2.2f : (S.foiling ? 1.75f : 1.45f);
      S.yawVel = dampf(S.yawVel, steerIn * turnRate, 7.5f, dt);
      S.carve = dampf(S.carve, std::fabs(steerIn) * clampf(S.speed / 12.0f, 0.0f, 1.0f), 6.0f, dt);
    }
    S.yaw = normA(S.yaw + S.yawVel * dt);

    // Pentes & hauteurs de vague en 4 points (nez, arrière, bâbord, tribord)
    float hN = waveH(S.x + fwdX * 1.15f, S.z + fwdZ * 1.15f, S.t, cfg);
    float hS = waveH(S.x - fwdX * 1.15f, S.z - fwdZ * 1.15f, S.t, cfg);
    float hL = waveH(S.x - rgtX * 0.36f, S.z - rgtZ * 0.36f, S.t, cfg);
    float hR = waveH(S.x + rgtX * 0.36f, S.z + rgtZ * 0.36f, S.t, cfg);
    S.boardY = 0.25f * (hN + hS + hL + hR);
    S.waveSlX = (hR - hL) / 0.72f;
    S.waveSlZ = (hN - hS) / 2.30f;

    float bedY = terrainH(S.x + worldOX, S.z + worldOZ);
    S.depth = std::max(0.0f, S.boardY - bedY);

    // Décomposition vitesse avant / dérive
    float vFwd = S.vx * fwdX + S.vz * fwdZ;
    float vLat = S.vx * rgtX + S.vz * rgtZ;
    S.leewayDeg = std::fabs(vFwd) > 0.5f ? std::atan2(vLat, std::fabs(vFwd)) * R2D : 0.0f;

    // Traînée hydrodynamique & portance du foil
    float wet = isF ? clampf(1.0f - S.foilH / 0.45f, 0.0f, 1.0f) : clampf(1.0f - sstep(6.0f, 15.0f, vFwd) * 0.68f, 0.25f, 1.0f);
    S.wetFrac = wet;
    S.planing = (!isF && vFwd > 6.5f);
    float hDrag = (isF && S.foiling)
      ? (0.5f * RHO_W * FOIL_A * 0.09f * vFwd * std::fabs(vFwd))
      : (18.5f * vFwd * wet + 1.45f * vFwd * std::fabs(vFwd) * (0.45f + 0.55f * wet));

    // Surf de houle
    float slopeDrive = -S.waveSlZ * GRAV * 0.85f * MASS;
    S.surfing = (S.waveSlZ < -0.06f && vFwd > 4.5f && !S.inAir);

    // Spin-out éventuel en Simu Pro
    if (isPro && !isF && S.carve > 0.85f && S.speed > 13.0f && rand01() < 0.015f) {
      S.spinout = true;
      S.showToast("SPIN-OUT !", 1.1f);
      audio.triggerSplash(0.9f, true);
    }
    if (S.spinout && S.carve < 0.35f) S.spinout = false;

    float keelRes = S.spinout ? 140.0f : (isF ? 980.0f : 680.0f);
    float aFwd = (drive + slopeDrive - hDrag) / MASS;
    float aLat = (-vLat * keelRes * (S.inAir ? 0.02f : 1.0f) + sideF * (isF ? 0.08f : 0.14f)) / MASS;

    // Charge tremplin & sauts
    float rampTarget = clampf(S.waveSlZ * 2.8f * clampf(vFwd / 9.5f, 0.0f, 1.4f), 0.0f, 1.0f);
    S.rampCharge = dampf(S.rampCharge, rampTarget, 6.0f, dt);

    if (!S.inAir && in.jumpBuf > 0.0f && S.speed > 5.0f && !S.wipeout) {
      S.inAir = true;
      S.vy = 3.8f + S.rampCharge * 4.4f + (isF ? 0.8f : 0.0f);
      S.airTime = 0.0f; S.airPeak = 0.0f; S.spinAcc = 0.0f; S.loopPitch = 0.0f;
      in.jumpBuf = 0.0f;
      audio.triggerSplash(1.1f, false);
    }

    if (S.inAir) {
      S.airTime += dt;
      S.vy -= GRAV * dt;
      S.y += S.vy * dt;
      float relH = S.y - S.boardY;
      S.airPeak = std::max(S.airPeak, relH);
      if (in.sheetIn)  S.loopPitch += 3.8f * dt;
      if (in.sheetOut) S.loopPitch -= 3.8f * dt;
      S.spinAcc += std::fabs(S.yawVel * dt);
      if (S.y <= S.boardY && S.vy < 0.0f) {
        S.inAir = false;
        S.y = S.boardY;
        audio.triggerSlap(clampf(std::fabs(S.vy) / 5.0f, 0.4f, 1.4f));
        S.lensSpray = clampf(S.lensSpray + 0.45f, 0.0f, 1.0f);
        if (S.airPeak > S.bestJump) S.bestJump = S.airPeak;
        int pts = static_cast<int>(S.airPeak * 110.0f);
        if (std::fabs(S.loopPitch) > PI * 1.4f) { pts += 450; S.showToast("LOOP ! +450", 1.6f); }
        else if (S.spinAcc > PI * 1.5f)          { pts += 350; S.showToast("360° ! +350", 1.5f); }
        else if (S.airPeak > 1.2f)               { S.showToast("SAUT " + std::to_string(static_cast<int>(S.airPeak * 10) / 10) + "m", 1.2f); }
        S.score += pts;
        S.loopPitch = 0.0f;
        for (int i = 0; i < 18; ++i) {
          float ang = rand01() * TAU;
          spawnSpray(S.x, S.boardY + 0.1f, S.z, std::cos(ang) * (2.0f + rand01() * 3.0f),
                     2.0f + rand01() * 3.5f, std::sin(ang) * (2.0f + rand01() * 3.0f),
                     0.35f + rand01() * 0.3f, 0.6f + rand01() * 0.4f, 0.78f);
        }
      }
    } else if (isF) {
      // Vol sur hydrofoil
      float targetH = (vFwd > 5.4f && S.depth > 1.05f)
        ? clampf((vFwd - 5.2f) * 0.16f + (in.sheetOut ? 0.16f : 0.0f) - (in.sheetIn ? 0.08f : 0.0f), 0.0f, 0.78f)
        : 0.0f;
      S.foilH = dampf(S.foilH, targetH, 4.2f, dt);
      S.foiling = (S.foilH > 0.18f);
      S.y = dampf(S.y, S.boardY + S.foilH, 10.0f, dt);
      S.vy = 0.0f;
    } else {
      S.foilH = 0.0f;
      S.foiling = false;
      S.y = dampf(S.y, S.boardY, 14.0f, dt);
      S.vy = 0.0f;
    }

    // Intégration vitesses & positions
    vFwd = clampf(vFwd + aFwd * dt, -3.0f, isF ? 22.5f : 20.0f);
    vLat = vLat + aLat * dt;
    S.vx = fwdX * vFwd + rgtX * vLat;
    S.vz = fwdZ * vFwd + rgtZ * vLat;
    S.x += S.vx * dt;
    S.z += S.vz * dt;
    S.speed = std::hypot(S.vx, S.vz);
    if (S.speed * KTS > S.vmaxKts) S.vmaxKts = S.speed * KTS;

    // Run 200 m glissant
    S.runDist += S.speed * dt;
    S.runTime += dt;
    if (S.runDist >= 200.0f) {
      float avgKts = (S.runDist / std::max(S.runTime, 0.1f)) * KTS;
      S.run200Kts = avgKts;
      if (avgKts > S.bestRun) { S.bestRun = avgKts; saveData(S); }
      S.runDist = 0.0f; S.runTime = 0.0f;
    }

    // Collision banc de sable / île
    if (bedY > -0.15f && !S.inAir) {
      S.vx *= -0.35f; S.vz *= -0.35f;
      if (isPro && S.speed > 5.0f) {
        S.wipeout = true; S.wipeoutT = 2.0f;
        S.showToast("ÉCHOUAGE !", 1.8f);
        audio.triggerSnap();
      }
    }

    // Catapulte / enfournement (Simu Pro)
    if (isPro && !S.inAir && !S.wipeout && S.waveSlZ < -0.28f && S.speed > 13.5f && in.sheetIn) {
      S.wipeout = true; S.wipeoutT = 2.2f;
      S.lensSpray = 0.9f;
      S.showToast("ENFOURNEMENT — WATERSTART", 2.0f);
      audio.triggerSplash(1.4f, false);
      audio.triggerSnap();
    }

    // Attitudes visuelles (gîte, tangage, creux/faseyement voile)
    float heelTarget = clampf((sideF / RIGHT_MX) * 0.42f * S.tack - steerIn * 0.28f, -0.58f, 0.58f);
    S.heel = dampf(S.heel, heelTarget, 6.5f, dt);
    float pitchTarget = S.inAir
      ? clampf(S.loopPitch - S.vy * 0.06f, -PI * 2.0f, PI * 2.0f)
      : clampf(S.waveSlZ * 0.72f + (S.foiling ? 0.05f : 0.04f), -0.45f, 0.48f);
    S.pitch = dampf(S.pitch, pitchTarget, 8.0f, dt);
    S.sailCamb  = dampf(S.sailCamb, clampf(0.28f + aoa * 1.15f, 0.1f, 0.95f) * S.tack, 9.0f, dt);
    S.sailFlut  = S.luffing ? clampf((awMs - 3.0f) / 10.0f, 0.0f, 0.95f) : 0.0f;
    S.sailTwist = dampf(S.sailTwist, clampf(awMs / 18.0f * (0.25f + S.sheet * 0.45f), 0.08f, 0.65f) * S.tack, 7.0f, dt);

    // Sillage & embruns
    wakeEmitT += dt;
    if (wakeEmitT > 0.06f && S.speed > 1.8f && !S.inAir) {
      wakeEmitT = 0.0f;
      wake.push_back({ S.x - fwdX * 1.25f, S.z - fwdZ * 1.25f, rgtX, rgtZ,
                       S.foiling ? 0.35f : lerpf(0.65f, 1.45f, S.carve),
                       clampf(S.speed / 12.0f, 0.15f, 1.0f), S.foiling ? 1.0f : 0.0f, 0.0f });
      if (wake.size() > MAX_WAKE) wake.erase(wake.begin());

      carveU[carveHead] = glm::vec4(S.x, S.z, S.carve * clampf(S.speed / 10.0f, 0.0f, 1.0f), 1.6f + S.carve * 2.4f);
      carveHead = (carveHead + 1) % CARVE_N;

      if (S.speed > 6.5f) {
        for (int i = 0; i < (S.carve > 0.35f ? 3 : 1); ++i) {
          spawnSpray(S.x - fwdX * 0.8f + (rand01() - 0.5f) * 0.6f, S.boardY + 0.08f,
                     S.z - fwdZ * 0.8f + (rand01() - 0.5f) * 0.6f,
                     -S.vx * 0.18f + (rand01() - 0.5f) * 2.2f, 1.2f + rand01() * 2.2f + S.carve * 1.4f,
                     -S.vz * 0.18f + (rand01() - 0.5f) * 2.2f,
                     0.22f + rand01() * 0.25f, 0.45f + rand01() * 0.35f, 0.72f);
        }
      }
    }
    for (auto& wp : wake) { wp.age += dt; wp.alpha *= std::exp(-dt * 0.55f); }
    for (auto& cv : carveU) { cv.z *= std::exp(-dt * 0.75f); }
    for (auto& p : particles) {
      if (!p.alive) continue;
      p.life += dt;
      if (p.life >= p.maxLife) { p.alive = false; continue; }
      p.vy -= GRAV * 0.7f * dt;
      p.x += p.vx * dt; p.y += p.vy * dt; p.z += p.vz * dt;
    }

    // Progression course slalom & fantôme
    if (S.mode == GameMode::Race) {
      S.raceTime += dt;
      ghostRecT += dt;
      if (ghostRecT >= 0.25f) {
        ghostRecT = 0.0f;
        ghostCur.push_back({ S.raceTime, S.x + worldOX, S.y, S.z + worldOZ, S.yaw });
      }
      const auto& g = gates[S.gateIdx];
      if (std::hypot(S.x - g.x, S.z - g.z) < 11.5f) {
        S.gateIdx++;
        S.score += 200;
        audio.triggerChime(587.0f, S.gateIdx == NUM_GATES);
        if (S.gateIdx >= NUM_GATES) {
          S.mode = GameMode::Finished;
          if (S.bestRace <= 0.0f || S.raceTime < S.bestRace) {
            S.bestRace = S.raceTime;
            ghostBest = ghostCur;
            saveData(S);
            S.showToast("NOUVEAU RECORD ! " + fmtTime(S.raceTime), 3.0f);
          } else {
            S.showToast("ARRIVÉE : " + fmtTime(S.raceTime), 3.0f);
          }
        } else {
          S.showToast("PORTE " + std::to_string(S.gateIdx) + "/" + std::to_string(NUM_GATES), 1.3f);
        }
      }
    }

    audio.update(awMs, S.speed, S.carve, clampf((SH_MAX - S.sheet) / (SH_MAX - SH_MIN), 0.0f, 1.0f),
                 S.foiling, cfg.timeOfDay == TimeOfDay::Storm, S.luffing, S.inAir,
                 0.0f, S.underwater, cfg.muted);
  }

  void loadSave(State& S) {
    std::ifstream f("wind3d_save.dat", std::ios::binary);
    if (!f) return;
    f.read(reinterpret_cast<char*>(&S.bestRace), sizeof(float));
    f.read(reinterpret_cast<char*>(&S.bestRun), sizeof(float));
    uint32_t n = 0;
    f.read(reinterpret_cast<char*>(&n), sizeof(uint32_t));
    if (n > 0 && n < 20000) {
      ghostBest.resize(n);
      f.read(reinterpret_cast<char*>(ghostBest.data()), n * sizeof(GhostSample));
    }
  }

  void saveData(const State& S) const {
    std::ofstream f("wind3d_save.dat", std::ios::binary);
    if (!f) return;
    f.write(reinterpret_cast<const char*>(&S.bestRace), sizeof(float));
    f.write(reinterpret_cast<const char*>(&S.bestRun), sizeof(float));
    uint32_t n = static_cast<uint32_t>(ghostBest.size());
    f.write(reinterpret_cast<const char*>(&n), sizeof(uint32_t));
    if (n > 0) f.write(reinterpret_cast<const char*>(ghostBest.data()), n * sizeof(GhostSample));
  }
};

} // namespace w3d
