#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace w3d {

// ============================================================
// Constantes physiques & monde (alignées sur WSV9.html)
// ============================================================
constexpr float PI       = 3.14159265358979323846f;
constexpr float TAU      = PI * 2.0f;
constexpr float KTS      = 1.94384f;
constexpr float D2R      = PI / 180.0f;
constexpr float R2D      = 180.0f / PI;
constexpr float GRAV     = 9.81f;
constexpr float RHO_AIR  = 1.225f;
constexpr float RHO_W    = 1025.0f;
constexpr float SAIL_A   = 6.8f;
constexpr float FIN_A    = 0.048f;
constexpr float FOIL_A   = 0.088f;
constexpr float FOIL_MST = 0.96f;
constexpr float MASS     = 96.0f;
constexpr float WEIGHT   = MASS * GRAV;
constexpr float RIGHT_MX = 1480.0f;
constexpr float CE_H     = 2.05f;
constexpr float SH_MIN   = 5.0f * D2R;
constexpr float SH_MAX   = 85.0f * D2R;

constexpr float CHUNK       = 760.0f;
constexpr int   CHUNK_RAD   = 2;
constexpr float GUST_CELL   = 190.0f;
constexpr float SHIFT_DIST  = 2200.0f;
constexpr int   BATHY_SZ    = 128;
constexpr float BATHY_SPAN  = 640.0f;
constexpr float BED_MIN     = -30.0f;
constexpr float BED_MAX     = 80.0f;
constexpr float BED_RNG     = BED_MAX - BED_MIN;
constexpr int   NUM_W       = 12;
constexpr int   NUM_SW      = 5;
constexpr int   NUM_CH      = 7;
constexpr int   CARVE_N     = 10;
constexpr int   MAX_PART    = 420;
constexpr int   MAX_WAKE    = 110;
constexpr float Z_NOSE      = -1.36f;
constexpr float Z_TAIL      =  1.46f;
constexpr float MAST_LEN    =  4.48f;
constexpr float BOOM_V      =  0.305f;
constexpr int   NUM_GATES   =  8;

// ============================================================
// Utilitaires mathématiques & bruit déterministe
// ============================================================
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t)  { return a + (b - a) * t; }
inline float dampf(float a, float b, float l, float dt) { return lerpf(a, b, 1.0f - std::exp(-l * dt)); }
inline float sstep(float e0, float e1, float x) {
  float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}
inline float normA(float a) {
  while (a > PI) a -= TAU;
  while (a < -PI) a += TAU;
  return a;
}
inline float rand01() { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); }

inline glm::vec3 hexLin(uint32_t hex) {
  auto toLin = [](float c) -> float {
    return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
  };
  float r = static_cast<float>((hex >> 16) & 0xFF) / 255.0f;
  float g = static_cast<float>((hex >> 8) & 0xFF) / 255.0f;
  float b = static_cast<float>(hex & 0xFF) / 255.0f;
  return glm::vec3(toLin(r), toLin(g), toLin(b));
}

inline const char* cardinalDir(float deg) {
  static const char* dirs[16] = {
    "N","NNE","NE","ENE","E","ESE","SE","SSE",
    "S","SSO","SO","OSO","O","ONO","NO","NNO"
  };
  float w = std::fmod(deg, 360.0f);
  if (w < 0.0f) w += 360.0f;
  int idx = static_cast<int>(std::round(w / 22.5f)) % 16;
  return dirs[idx];
}

inline float hash2(int x, int z, int s = 0) {
  uint32_t h = static_cast<uint32_t>(x) * 374761393u
             + static_cast<uint32_t>(z) * 668265263u
             + static_cast<uint32_t>(s) * 1442695041u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h = h ^ (h >> 16);
  return static_cast<float>(h) / 4294967296.0f;
}

struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed) : s(seed) {}
  float next() {
    s += 0x6D2B79F5u;
    uint32_t t = s;
    t = (t ^ (t >> 15)) * (1u | t);
    t = (t + ((t ^ (t >> 7)) * (61u | t))) ^ t;
    return static_cast<float>(t ^ (t >> 14)) / 4294967296.0f;
  }
};

inline float vn2(float x, float z) {
  int ix = static_cast<int>(std::floor(x));
  int iz = static_cast<int>(std::floor(z));
  float fx = x - static_cast<float>(ix);
  float fz = z - static_cast<float>(iz);
  float ux = fx * fx * (3.0f - 2.0f * fx);
  float uz = fz * fz * (3.0f - 2.0f * fz);
  float a = hash2(ix, iz, 7);
  float b = hash2(ix + 1, iz, 7);
  float c = hash2(ix, iz + 1, 7);
  float d = hash2(ix + 1, iz + 1, 7);
  return lerpf(lerpf(a, b, ux), lerpf(c, d, ux), uz);
}

inline float fbm2(float x, float z) {
  return vn2(x, z) * 0.52f
       + vn2(x * 2.03f + 11.3f, z * 2.03f - 7.1f) * 0.26f
       + vn2(x * 4.10f - 3.7f,  z * 4.10f + 19.2f) * 0.14f
       + vn2(x * 8.20f + 5.1f,  z * 8.20f - 4.4f) * 0.08f;
}

inline float ridge2(float x, float z) {
  float s = 0.0f, a = 0.55f, f = 1.0f;
  for (int i = 0; i < 4; ++i) {
    float v = 1.0f - std::fabs(vn2(x * f + i * 17.3f, z * f - i * 9.1f) * 2.0f - 1.0f);
    s += v * v * a;
    f *= 2.06f;
    a *= 0.48f;
  }
  return s;
}

inline float jibeYawW(float p) {
  float u = clampf((p - 0.02f) / 0.94f, 0.0f, 1.0f);
  return std::pow(std::sin(u * PI), 1.25f) * (1.18f - 0.36f * u);
}

// ============================================================
// Ambiances HDR linéaires (identiques à WSV9.html)
// ============================================================
enum class TimeOfDay : int { Noon = 0, Golden = 1, Storm = 2, Night = 3 };
enum class SetupType : int { Fin = 0, Foil = 1 };
enum class SimMode   : int { Pro = 0, Comfort = 1 };
enum class GameMode  : int { Title = 0, Race = 1, Free = 2, Finished = 3 };

struct Mood {
  const char* name;
  glm::vec3 sd;   // direction soleil normalisée
  glm::vec3 sc;   // couleur soleil
  float si;       // intensité soleil
  glm::vec3 hs;   // hémisphère ciel
  glm::vec3 hg;   // hémisphère sol/eau
  float hi;       // intensité hémisphère
  glm::vec3 rm;   // rim light
  glm::vec3 st;   // ciel zénith
  glm::vec3 sm;   // ciel milieu
  glm::vec3 sh;   // ciel horizon
  glm::vec3 cl;   // nuages éclairés
  glm::vec3 cs;   // nuages ombrés
  glm::vec3 wd;   // eau profonde
  glm::vec3 ws;   // eau peu profonde
  glm::vec3 ss;   // diffusion sous-surface eau
  glm::vec3 fg;   // brouillard
  float fd;       // densité brouillard
  float ex;       // exposition AgX
  float night;
  float storm;
  float cloudCov;
  float volDens;
  float bloom;
  float thresh;
};

inline const std::array<Mood, 4>& getMoods() {
  static const std::array<Mood, 4> m = {{
    { "Soleil",
      glm::normalize(glm::vec3(0.48f, 0.62f, -0.62f)),
      hexLin(0xfff5e0), 2.65f, hexLin(0xbce8ff), hexLin(0x1f7d96), 1.10f, hexLin(0x70dcff),
      hexLin(0x1462cc), hexLin(0x56b4eb), hexLin(0xd8f2ff), hexLin(0xffffff), hexLin(0x7ca7c7),
      hexLin(0x012747), hexLin(0x0d8aa4), hexLin(0x14dfcb), hexLin(0xa4dcf2),
      0.00072f, 1.00f, 0.0f, 0.0f, 0.48f, 0.0026f, 0.42f, 1.18f },
    { "Dorée",
      glm::normalize(glm::vec3(0.66f, 0.22f, -0.72f)),
      hexLin(0xffb469), 2.90f, hexLin(0xffcca0), hexLin(0x1b4f6e), 0.92f, hexLin(0x8abaff),
      hexLin(0x1f3b78), hexLin(0x8a78a6), hexLin(0xffc28a), hexLin(0xffd8b0), hexLin(0x6d5878),
      hexLin(0x041c34), hexLin(0x126678), hexLin(0xff9236), hexLin(0xf2bd94),
      0.00088f, 1.08f, 0.0f, 0.0f, 0.45f, 0.0048f, 0.58f, 1.05f },
    { "Grain",
      glm::normalize(glm::vec3(-0.35f, 0.55f, -0.75f)),
      hexLin(0xb5cbe0), 1.45f, hexLin(0x8aa2b8), hexLin(0x19303f), 0.85f, hexLin(0x6b8ca8),
      hexLin(0x1d2c3c), hexLin(0x3e5263), hexLin(0x667c8f), hexLin(0x7e90a0), hexLin(0x26323e),
      hexLin(0x061923), hexLin(0x194652), hexLin(0x388587), hexLin(0x647b8c),
      0.00145f, 0.95f, 0.0f, 1.0f, 0.26f, 0.0058f, 0.30f, 0.98f },
    { "Nuit",
      glm::normalize(glm::vec3(0.42f, 0.48f, -0.77f)),
      hexLin(0x9ec5ff), 0.95f, hexLin(0x264575), hexLin(0x041424), 0.55f, hexLin(0x2de4ff),
      hexLin(0x020714), hexLin(0x081733), hexLin(0x132a4a), hexLin(0x324d73), hexLin(0x0a1426),
      hexLin(0x010814), hexLin(0x03263d), hexLin(0x12e0d0), hexLin(0x091526),
      0.00105f, 1.05f, 1.0f, 0.0f, 0.50f, 0.0032f, 0.72f, 0.72f }
  }};
  return m;
}

// ============================================================
// Structures de données du jeu
// ============================================================
struct Lobe { float ox, oz, lr, lw; };

struct Massif {
  float wx = 0, wz = 0, r = 100, h = 40, seed = 1.0f;
  int bio = 0;
  bool shoal = false, lh = false, wf = false, vil = false;
  float bayA = 0, spitA = 0, spitLen = 100;
  std::vector<Lobe> lobes;
};

struct WaveSpec {
  int ch = 0;
  float len = 20, k = 0.3f, spd = 1.0f, rel = 0, cross = 0, w = 1, st = 0.5f, lean = 0.2f, ph0 = 0;
};
struct EnvSpec { float k = 0.05f, spd = 0.14f, rel = 0, ph0 = 0; bool isCh = false; };
struct WarpSpec { float k = 0.06f, amp = 2.5f, spd = 0.13f, rel = 0, ph0 = 0; };

struct WaveComp {
  float dx = 0, dz = 1, amp = 0.1f, k = 0.2f, spd = 1, lean = 0.2f, kp = 0.8f, nrm = 2, avg = 0.5f, ph0 = 0, q = 0.3f;
  int ch = 0;
};
struct EnvComp  { float dx = 0, dz = 1, k = 0.05f, spd = 0.14f, ph0 = 0; };
struct WarpComp { float dx = 1, dz = 0, k = 0.06f, amp = 2.5f, spd = 0.13f, ph0 = 0; };

struct TerrainSample { float y = -6.0f, rockMask = 0.0f, algaeMask = 0.0f; };
struct GustZone { float wx = 99999, wz = 99999, r = 24, b = 1.38f; };
struct RaceGate { float x = 0, z = 0; };
struct GhostSample { float t = 0, x = 0, y = 0, z = 0, yaw = 0; };

struct Particle {
  bool alive = false;
  float x = 0, y = 0, z = 0;
  float vx = 0, vy = 0, vz = 0;
  float life = 0, maxLife = 1, size = 0.2f, alpha = 0, type = 0, rot = 0, tint = 1;
};

struct WakePt {
  float x = 0, z = 0, nx = 1, nz = 0, width = 0.6f, alpha = 0, foil = 0, age = 0;
};

struct Config {
  SetupType setup      = SetupType::Fin;
  SimMode   simMode    = SimMode::Pro;
  TimeOfDay timeOfDay  = TimeOfDay::Noon;
  float windKts        = 19.0f;
  float windDirDeg     = 20.0f;
  float gustIntensity  = 0.40f;
  float swellScale     = 0.85f;
  float chopScale      = 0.88f;
  float waveChaos      = 0.58f;
  float waveSteep      = 1.00f;
  float waveGroup      = 0.58f;
  float swellOffsetDeg = 28.0f;
  int   waveSeed       = 42;
  float volScale       = 1.00f;
  float comfort        = 0.65f;
  bool  highQuality    = false; // Calibré "Équilibré" par défaut pour GPU intégré / 8 Go RAM
  bool  muted          = false;
  bool  autoTrim       = false;
};

struct InputState {
  bool sheetIn = false, sheetOut = false;
  bool left = false, right = false;
  bool pump = false;
  float jumpBuf = 0.0f;
  bool showSettings = false;
};

struct State {
  GameMode mode = GameMode::Title;
  float t = 0.0f;
  float x = 0.0f, y = 0.0f, z = 0.0f;
  float vx = 0.0f, vz = 0.0f, vy = 0.0f;
  float yaw = 1.15f, yawVel = 0.0f;
  float heel = 0.0f, pitch = 0.0f;
  float sheet = 22.0f * D2R;
  float tack = 1.0f; // +1 tribord, -1 bâbord
  float wFrom = 20.0f * D2R;
  float speed = 0.0f;
  float twKts = 19.0f, awKts = 25.0f, awaDeg = 35.0f, aoaDeg = 12.0f;
  float leewayDeg = 0.0f;
  float liftN = 0.0f, dragN = 0.0f;
  float wetFrac = 1.0f;
  float depth = 6.5f;
  float foilH = 0.0f;
  float carve = 0.0f;
  float sailCamb = 0.5f, sailFlut = 0.0f, sailTwist = 0.2f;
  float boardY = 0.0f, waveSlX = 0.0f, waveSlZ = 0.0f;
  float rampCharge = 0.0f;
  float airTime = 0.0f, airPeak = 0.0f, spinAcc = 0.0f, loopPitch = 0.0f;
  float pumpTimer = 0.0f, pumpCooldown = 0.0f;
  int   pumpCombo = 0;
  float maneuverT = 0.0f, maneuverDur = 1.0f;
  bool  inJibe = false, inTack = false;
  bool  foiling = false, planing = false, inAir = false, surfing = false;
  bool  inLee = false, venturi = false, spinout = false, luffing = false, stalling = false;
  bool  wipeout = false;
  float wipeoutT = 0.0f;
  float underwater = 0.0f;
  int   camMode = 0; // 0 poursuite, 1 proche, 2 foil cam, 3 hélico
  float camYaw = 0.0f, camDist = 8.4f, camHeight = 3.2f;

  // Course & records
  int   gateIdx = 0;
  float raceTime = 0.0f, bestRace = 0.0f, bestRun = 0.0f, bestJump = 0.0f;
  float vmaxKts = 0.0f, run200Kts = 0.0f, runDist = 0.0f, runTime = 0.0f;
  int   score = 0;

  // Notification toast
  std::string toastText;
  float toastT = 0.0f;
  float lensSpray = 0.0f;

  void showToast(const std::string& msg, float dur = 2.0f) {
    toastText = msg;
    toastT = dur;
  }
};

// Profil de la carène & du pont (identique à WSV9.html)
inline float rockerY(float z) {
  if (z < -0.15f) return std::pow(clampf((-0.15f - z) / 1.21f, 0.0f, 1.0f), 2.15f) * 0.125f;
  if (z > 0.72f)  return std::pow(clampf((z - 0.72f) / 0.74f, 0.0f, 1.0f), 2.0f) * 0.012f;
  return 0.0f;
}
inline float boardHW(float t) {
  if (t <= 0.001f) return 0.0f;
  float n = std::pow(std::sin(std::min(1.0f, t / 0.36f) * PI * 0.5f), 0.72f);
  float tl = 1.0f - 0.38f * std::pow(std::max(0.0f, (t - 0.52f) / 0.48f), 1.68f);
  float cp = t > 0.975f ? lerpf(1.0f, 0.0f, std::pow((t - 0.975f) / 0.025f, 2.2f)) : 1.0f;
  return 0.425f * n * tl * cp;
}
inline float boardThick(float t) {
  return 0.042f + 0.072f * std::exp(-std::pow((t - 0.4f) / 0.34f, 2.0f)) + 0.014f * t;
}
inline float boardBotY(float x, float z) {
  float t = clampf((z - Z_NOSE) / (Z_TAIL - Z_NOSE), 0.0f, 1.0f);
  float hw = std::max(boardHW(t), 0.001f);
  float u = clampf(std::fabs(x) / hw, 0.0f, 1.0f);
  float cut = (z > 1.04f && u > 0.56f) ? sstep(1.04f, 1.38f, z) * sstep(0.56f, 0.88f, u) * 0.024f : 0.0f;
  return rockerY(z) + (1.0f - t * 0.75f) * 0.014f * u * u + cut + std::pow(u, 4.2f) * 0.022f * (1.0f - t * 0.45f);
}
inline float deckY(float x, float z) {
  float t = clampf((z - Z_NOSE) / (Z_TAIL - Z_NOSE), 0.0f, 1.0f);
  float hw = std::max(boardHW(t), 0.001f);
  float u = clampf(std::fabs(x) / hw, 0.0f, 1.0f);
  float r = 0.0f;
  if (z > -0.56f && z < 0.02f && std::fabs(x) < 0.11f) {
    r = -0.012f * sstep(-0.56f, -0.48f, z) * (1.0f - sstep(-0.06f, 0.02f, z)) * (1.0f - sstep(0.06f, 0.11f, std::fabs(x)));
  }
  return rockerY(z) + boardThick(t) * (1.0f - std::pow(u, 2.7f) * 0.55f) + r;
}

inline void mastYZ(float v, float bend, float& y, float& z) {
  y = 0.04f + v * MAST_LEN;
  z = 0.04f * v + 0.23f * std::pow(v, 2.15f) * bend;
}
inline float sailChord(float v) {
  static const float BATTENS[7] = { 0.085f, 0.205f, 0.355f, 0.51f, 0.665f, 0.81f, 0.935f };
  float c = v < 0.29f
    ? lerpf(1.52f, 2.24f, std::pow(std::sin((v / 0.29f) * PI * 0.5f), 0.72f))
    : lerpf(2.24f, 0.66f, std::pow((v - 0.29f) / 0.71f, 1.06f));
  if (v > 0.09f && v < 0.95f) {
    float best = 1.0f;
    for (int i = 0; i < 7; ++i) best = std::min(best, std::fabs(v - BATTENS[i]));
    c -= 0.045f * clampf(best / 0.075f, 0.0f, 1.0f);
  }
  return c;
}
inline glm::vec3 sailPoint(float u, float v, float camb, float flut, float tw, float tm, float bend = 1.0f) {
  float my = 0.0f, mz = 0.0f;
  mastYZ(v, bend, my, mz);
  float ch = sailChord(v);
  float drop = 0.15f * std::pow(1.0f - u, 1.65f) * std::pow(1.0f - clampf(v / 0.32f, 0.0f, 1.0f), 1.5f);
  float leechFlut = flut * (std::sin(tm * 28.0f + u * 14.0f + v * 7.0f) * 0.65f + std::sin(tm * 42.0f + v * 11.0f) * 0.35f)
                  * u * u * sstep(0.18f, 0.92f, v) * 0.19f;
  float luffWr = flut > 0.14f ? (flut - 0.14f) * std::sin(tm * 16.0f + v * 22.0f) * std::pow(1.0f - u, 1.8f) * 0.04f : 0.0f;
  float x = camb * (std::sin(std::pow(u, 0.62f) * PI) * std::sin(std::pow(v, 0.65f) * PI * 0.9f + 0.15f)
          * (1.0f - 0.42f * std::pow(v, 2.2f)) * 0.38f + 0.035f * std::sin(std::min(1.0f, u / 0.18f) * PI) * (1.0f - v * 0.7f))
          + tw * std::pow(v, 1.65f) * std::pow(u, 1.1f) * 0.46f + leechFlut + luffWr;
  return glm::vec3(x, my - drop, mz + 0.028f + u * ch);
}

inline std::string fmtTime(float s) {
  if (s < 0.0f) s = 0.0f;
  int mm = static_cast<int>(s / 60.0f);
  int ss = static_cast<int>(s) % 60;
  int ds = static_cast<int>(s * 10.0f) % 10;
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%02d:%02d.%d", mm, ss, ds);
  return buf;
}

} // namespace w3d
