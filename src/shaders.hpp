#pragma once

// Tous les shaders GLSL #version 330 core de WIND 3D.
// Inclut : ciel à nuages volumétriques, océan (Gerstner warpe + shoaling + sillage + ombre voile
// + GGX anisotrope + bioluminescence), terrain triplanaire + caustiques, matériaux PBR + waterline
// + translucidité feuillage/voile, sillage, nappes d'écume, particules, SSAO + flou bilatéral,
// rayons volumétriques + flou bilatéral, bloom HDR et composite AgX.

namespace w3d {

// ------------------------------------------------------------
// Quad plein écran commun
// ------------------------------------------------------------
inline const char* VS_FULLSCREEN = R"(#version 330 core
layout(location=0) in vec2 aPos;
out vec2 vUv;
void main() {
  vUv = aPos * 0.5 + 0.5;
  gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

// ------------------------------------------------------------
// Ciel HDR avec diffusion Rayleigh/Mie et nuages volumétriques
// ------------------------------------------------------------
inline const char* VS_SKY = R"(#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 uViewRot;
uniform mat4 uProj;
out vec3 vDir;
void main() {
  vDir = aPos;
  vec4 p = uProj * uViewRot * vec4(aPos, 1.0);
  gl_Position = p.xyww;
}
)";

inline const char* FS_SKY = R"(#version 330 core
in vec3 vDir;
out vec4 fragColor;

uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uSkyTop;
uniform vec3 uSkyMid;
uniform vec3 uSkyHor;
uniform vec3 uCloudLit;
uniform vec3 uCloudShd;
uniform float uTime;
uniform float uNight;
uniform float uStorm;
uniform float uCloudCov;

float h21(vec2 p) {
  p = fract(p * vec2(123.34, 456.21));
  p += dot(p, p + 45.32);
  return fract(p.x * p.y);
}
float vn(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(h21(i), h21(i + vec2(1.0, 0.0)), f.x),
             mix(h21(i + vec2(0.0, 1.0)), h21(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fbm(vec2 p) {
  float v = 0.0, a = 0.5;
  for (int i = 0; i < 5; i++) {
    v += a * vn(p);
    p = p * 2.04 + vec2(11.7, -7.3);
    a *= 0.5;
  }
  return v;
}

void main() {
  vec3 d = normalize(vDir);
  float h = clamp(d.y, 0.0, 1.0);
  vec3 col = mix(uSkyHor, uSkyMid, smoothstep(0.0, 0.28, h));
  col = mix(col, uSkyTop, smoothstep(0.18, 0.88, h));

  // Halo solaire / lunaire
  float mu = max(dot(d, normalize(uSunDir)), 0.0);
  col += uSunCol * (pow(mu, 10.0) * 0.22 + pow(mu, 96.0) * 0.85 + smoothstep(0.9990, 0.9997, mu) * 14.0) * (1.0 - uStorm * 0.72);

  // Étoiles de nuit
  if (uNight > 0.05 && d.y > 0.02) {
    vec2 sp = d.xz / (d.y + 0.25) * 180.0;
    float st = h21(floor(sp));
    if (st > 0.994) {
      float tw = 0.6 + 0.4 * sin(uTime * 3.0 + st * 400.0);
      col += vec3(0.8, 0.9, 1.0) * uNight * tw * smoothstep(0.02, 0.25, d.y) * 1.4;
    }
  }

  // Nuages volumétriques projetés en perspective
  if (d.y > 0.015) {
    vec2 p = d.xz / (d.y + 0.14) * 1.35 + vec2(uTime * 0.012, uTime * 0.005);
    float n1 = fbm(p);
    float n2 = fbm(p * 2.1 + vec2(4.2, 8.9));
    float dens = smoothstep(uCloudCov - 0.16, uCloudCov + 0.28, n1 * 0.72 + n2 * 0.28);
    // Auto-ombrage rapide vers le soleil
    vec2 sp = p + normalize(uSunDir.xz + vec2(0.001)) * 0.14;
    float sDens = fbm(sp);
    float lit = clamp(1.0 - sDens * 0.75 + pow(mu, 5.0) * 0.45, 0.15, 1.0);
    vec3 cc = mix(uCloudShd, uCloudLit, lit);
    cc += uSunCol * pow(mu, 8.0) * 0.42 * (1.0 - dens * 0.4) * (1.0 - uStorm * 0.8);
    float fade = smoothstep(0.015, 0.22, d.y);
    col = mix(col, cc, dens * fade * (0.86 + uStorm * 0.12));
  }

  // Horizon bas / réflexion miroir
  if (d.y < 0.0) {
    col = mix(uSkyHor, mix(uSkyHor, uSkyTop, 0.15) * 0.45, smoothstep(0.0, -0.35, d.y));
  }

  fragColor = vec4(col, 1.0);
}
)";

// ------------------------------------------------------------
// Océan principal + couronne lointaine (Gerstner warpé, shoaling,
// réfraction profondeur, réflexion planaire, ombre voile, GGX)
// ------------------------------------------------------------
inline const char* VS_OCEAN = R"(#version 330 core
layout(location=0) in vec2 aXZ;
uniform vec2 uCenter;
uniform float uTime;
uniform int uNumW;
uniform vec4 uWaveDirAmp[12];  // dx, dz, amp, k
uniform vec4 uWaveParams[12];  // spd, lean, kp, ph0
uniform vec4 uWaveMisc[12];    // nrm, avg, q, ch
uniform vec4 uEnv[3];          // dx, dz, k, spd
uniform float uEnvPh[3];
uniform vec4 uWarp[2];         // dx, dz, k, amp
uniform vec2 uWarpSpdPh[2];    // spd, ph0
uniform float uSwellScale;
uniform float uChopScale;
uniform float uWaveChaos;
uniform float uWaveGroup;
uniform sampler2D uBathy;
uniform vec2 uBathyCtr;
uniform float uBathySpan;
uniform mat4 uViewProj;
uniform float uOuter;

out vec3 vWP;
out vec3 vWN;
out float vCrest;
out float vDepth;
out float vFoamBias;

float sampleBed(vec2 wxz) {
  vec2 uv = (wxz - uBathyCtr) / uBathySpan + 0.5;
  if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) return -22.0;
  float enc = texture(uBathy, uv).r;
  return enc * 110.0 - 30.0;
}

vec3 evalWave(vec2 xz, out float crest, out float depthOut) {
  vec2 q = xz;
  if (uWaveChaos > 0.001 && uOuter < 0.5) {
    for (int i = 0; i < 2; i++) {
      float s = sin(dot(xz, uWarp[i].xy) * uWarp[i].z + uWarpSpdPh[i].y - uTime * uWarpSpdPh[i].x) * (uWarp[i].w * uWaveChaos);
      q += vec2(-uWarp[i].y, uWarp[i].x) * s;
    }
  }
  float swEnv = 1.0, chEnv = 1.0;
  if (uWaveGroup > 0.001) {
    float e0 = sin(dot(xz, uEnv[0].xy) * uEnv[0].z + uEnvPh[0] - uTime * uEnv[0].w);
    float e1 = sin(dot(xz, uEnv[1].xy) * uEnv[1].z + uEnvPh[1] - uTime * uEnv[1].w);
    float e2 = sin(dot(xz, uEnv[2].xy) * uEnv[2].z + uEnvPh[2] - uTime * uEnv[2].w);
    swEnv = clamp(1.0 + (0.48 * e0 + 0.34 * e1 + 0.18 * e2) * 0.65 * uWaveGroup, 0.32, 1.65);
    chEnv = clamp(1.0 + (0.50 * e1 + 0.50 * e2) * 0.45 * uWaveGroup, 0.55, 1.45);
  }

  float h = 0.0, dx = 0.0, dz = 0.0;
  float cAcc = 0.0;
  for (int i = 0; i < 12; i++) {
    if (i >= uNumW) break;
    float ch = uWaveMisc[i].w;
    float sc = (ch > 0.5) ? (uChopScale * chEnv) : (uSwellScale * swEnv);
    float amp = uWaveDirAmp[i].z * sc;
    if (amp < 0.0002) continue;
    vec2 dir = uWaveDirAmp[i].xy;
    float k = uWaveDirAmp[i].w;
    float ph = dot(q, dir) * k + uWaveParams[i].w - uTime * uWaveParams[i].x;
    float u = ph - uWaveParams[i].y * sin(ph);
    float su = sin(u), cu = cos(u);
    float kp = uWaveParams[i].z;
    float peak = exp(kp * (su - 1.0));
    h += amp * (peak - uWaveMisc[i].y) * uWaveMisc[i].x;
    float qo = amp * uWaveMisc[i].z * cu;
    dx += dir.x * qo;
    dz += dir.y * qo;
    cAcc += smoothstep(0.60, 1.0, su) * amp * (ch > 0.5 ? 1.15 : 0.72);
  }

  float bed = sampleBed(xz);
  depthOut = max(0.0, -bed);
  float shoalPeak = 1.0 + 0.42 * smoothstep(4.2, 1.4, depthOut) * (1.0 - smoothstep(1.4, 0.35, depthOut));
  float shoalFade = smoothstep(0.12, 1.35, depthOut);
  float calm = shoalPeak * mix(0.26, 1.0, shoalFade);
  crest = clamp(cAcc * (1.25 + shoalPeak * 0.4), 0.0, 1.0);
  return vec3(xz.x + dx * calm, h * calm, xz.y + dz * calm);
}

void main() {
  vec2 xz = aXZ + uCenter;
  float cr, d0;
  vec3 p = evalWave(xz, cr, d0);
  float eps = (uOuter > 0.5) ? 2.5 : 0.55;
  float cTmp, dTmp;
  vec3 px = evalWave(xz + vec2(eps, 0.0), cTmp, dTmp);
  vec3 pz = evalWave(xz + vec2(0.0, eps), cTmp, dTmp);
  vec3 n = normalize(cross(pz - p, px - p));
  vWP = p;
  vWN = n;
  vCrest = cr;
  vDepth = d0;
  vFoamBias = (1.0 - smoothstep(0.35, 2.2, d0)) * 0.85;
  gl_Position = uViewProj * vec4(p, 1.0);
}
)";

inline const char* FS_OCEAN = R"(#version 330 core
in vec3 vWP;
in vec3 vWN;
in float vCrest;
in float vDepth;
in float vFoamBias;
out vec4 fragColor;

uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uSkyTop;
uniform vec3 uSkyHor;
uniform vec3 uDeep;
uniform vec3 uShal;
uniform vec3 uSSS;
uniform vec3 uFogCol;
uniform float uFogDens;
uniform float uTime;
uniform float uNight;
uniform float uStorm;
uniform float uUnder;
uniform float uHasRefr;
uniform float uHasRefl;
uniform vec2 uScreenSz;
uniform sampler2D uRefrTex;
uniform sampler2D uReflTex;
uniform mat4 uReflVP;
uniform vec4 uCarve[10];
uniform vec3 uSailSh0;
uniform vec3 uSailSh1;
uniform vec3 uSailSh2;
uniform float uHasSailSh;

float h21(vec2 p) {
  p = fract(p * vec2(234.12, 567.89));
  p += dot(p, p + 31.7);
  return fract(p.x * p.y);
}
float vn(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(h21(i), h21(i + vec2(1.0, 0.0)), f.x),
             mix(h21(i + vec2(0.0, 1.0)), h21(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fbm(vec2 p) {
  float v = 0.0, a = 0.5;
  for (int i = 0; i < 4; i++) {
    v += a * vn(p);
    p = p * 2.07 + vec2(5.3, -3.1);
    a *= 0.5;
  }
  return v;
}

float triShadow(vec3 p, vec3 lDir) {
  if (uHasSailSh < 0.5 || lDir.y < 0.06) return 1.0;
  float t = (0.0 - p.y) / lDir.y;
  // Projection simplifiée de la voile sur le plan d'eau
  vec3 a = uSailSh0 - lDir * (uSailSh0.y / lDir.y);
  vec3 b = uSailSh1 - lDir * (uSailSh1.y / lDir.y);
  vec3 c = uSailSh2 - lDir * (uSailSh2.y / lDir.y);
  vec2 v0 = c.xz - a.xz, v1 = b.xz - a.xz, v2 = p.xz - a.xz;
  float d00 = dot(v0, v0), d01 = dot(v0, v1), d11 = dot(v1, v1);
  float d20 = dot(v2, v0), d21 = dot(v2, v1);
  float inv = 1.0 / max(d00 * d11 - d01 * d01, 1e-5);
  float u = (d11 * d20 - d01 * d21) * inv;
  float v = (d00 * d21 - d01 * d20) * inv;
  if (u >= 0.0 && v >= 0.0 && u + v <= 1.0) return 0.42;
  return 1.0 + 0.0 * t;
}

void main() {
  vec3 V = normalize(uCamPos - vWP);
  vec3 L = normalize(uSunDir);
  float dist = length(uCamPos - vWP);

  // Micro-vagues procédurales pour l'éclat anisotrope (filtrées à distance)
  float f1 = vn(vWP.xz * 0.42 + vec2(uTime * 0.45, -uTime * 0.3));
  float f2 = vn(vWP.xz * 1.15 - vec2(uTime * 0.65, uTime * 0.4));
  float nx = (f1 - 0.5) * 0.14 + (f2 - 0.5) * 0.08;
  float nz = (f2 - 0.5) * 0.14 - (f1 - 0.5) * 0.08;
  float detailFade = 1.0 / (1.0 + dist * 0.008);
  vec3 N = normalize(vWN + vec3(nx, 0.0, nz) * detailFade);
  if (uUnder > 0.5) N = -N;

  float NoV = max(dot(N, V), 0.001);
  float fres = 0.02 + 0.98 * pow(1.0 - NoV, 5.0);

  // Couleur volumétrique de l'eau (profondeur + réfraction)
  float shalMix = exp(-vDepth * 0.22);
  vec3 waterBody = mix(uDeep, uShal, shalMix);
  if (uHasRefr > 0.5 && uUnder < 0.5) {
    vec2 suv = gl_FragCoord.xy / uScreenSz;
    vec2 off = N.xz * (0.018 / (1.0 + dist * 0.04));
    vec3 refr = texture(uRefrTex, clamp(suv + off, 0.002, 0.998)).rgb;
    float absorb = exp(-vDepth * 0.28);
    waterBody = mix(waterBody, refr * mix(vec3(0.45, 0.85, 0.92), vec3(1.0), absorb), absorb * 0.82);
  }

  // Diffusion sous-surface (backscatter turquoise/ambré dans les crêtes)
  float sss = pow(max(dot(V, -L + N * 0.45), 0.0), 3.0) * (0.35 + vCrest * 1.15);
  waterBody += uSSS * sss * (0.55 + 0.45 * (1.0 - uStorm));

  // Réflexion ciel + réflexion planaire temps réel
  vec3 R = reflect(-V, N);
  vec3 skyRefl = mix(uSkyHor, uSkyTop, smoothstep(0.0, 0.65, max(R.y, 0.0)));
  if (uHasRefl > 0.5 && uUnder < 0.5) {
    vec4 rp = uReflVP * vec4(vWP.x, 0.0, vWP.z, 1.0);
    if (rp.w > 0.1) {
      vec2 ruv = rp.xy / rp.w * 0.5 + 0.5;
      ruv += N.xz * 0.032;
      if (ruv.x > 0.01 && ruv.x < 0.99 && ruv.y > 0.01 && ruv.y < 0.99) {
        vec3 planRefl = texture(uReflTex, ruv).rgb;
        skyRefl = mix(skyRefl, planRefl, 0.72);
      }
    }
  }

  // Reflet spéculaire GGX + Toksvig simplifié
  vec3 H = normalize(L + V);
  float rough = clamp(0.045 + dist * 0.00028 + vCrest * 0.08 + uStorm * 0.06, 0.04, 0.35);
  float a = rough * rough;
  float a2 = a * a;
  float NoH = max(dot(N, H), 0.0);
  float d = NoH * NoH * (a2 - 1.0) + 1.0;
  float D = a2 / max(3.14159265 * d * d, 1e-5);
  float spec = D * max(dot(N, L), 0.0) * 0.24 * (1.0 - uStorm * 0.65);

  float sh = triShadow(vWP, L);
  vec3 col = mix(waterBody * (0.45 + 0.55 * sh), skyRefl, clamp(fres * 0.92, 0.03, 0.95));
  col += uSunCol * spec * sh;

  // Écume des crêtes, brisants côtiers et sillages de carve
  float foamN = fbm(vWP.xz * 0.34 - vec2(uTime * 0.2, 0.0));
  float carveFoam = 0.0;
  for (int i = 0; i < 10; i++) {
    vec4 cv = uCarve[i];
    if (cv.z > 0.01) {
      float cd = length(vWP.xz - cv.xy) / max(cv.w, 0.2);
      carveFoam = max(carveFoam, (1.0 - smoothstep(0.25, 1.0, cd)) * cv.z);
    }
  }
  float foamAmt = clamp(smoothstep(0.46, 0.88, vCrest * 0.92 + vFoamBias * 0.72 + foamN * 0.38) + carveFoam * 0.88, 0.0, 1.0);
  vec3 foamCol = mix(vec3(0.86, 0.93, 0.97), uSunCol * 0.95 + 0.15, 0.35);
  // Bioluminescence nocturne
  if (uNight > 0.1) {
    float bio = (carveFoam * 1.4 + smoothstep(0.55, 0.9, vCrest) * 0.6) * uNight;
    foamCol = mix(foamCol, vec3(0.08, 1.35, 1.45), clamp(bio, 0.0, 1.0));
  }
  col = mix(col, foamCol, foamAmt * 0.88);

  // Brouillard atmosphérique exponentiel
  float fogF = clamp(1.0 - exp(-pow(dist * uFogDens, 1.55)), 0.0, 1.0);
  col = mix(col, uFogCol, fogF);

  fragColor = vec4(col, 1.0);
}
)";

// ------------------------------------------------------------
// Terrain insulaire triplanaire + ombre portée + caustiques
// ------------------------------------------------------------
inline const char* VS_TERRAIN = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNrm;
uniform mat4 uModel;
uniform mat4 uViewProj;
uniform vec4 uClipPlane;
out vec3 vWP;
out vec3 vWN;
void main() {
  vec4 wp = uModel * vec4(aPos, 1.0);
  vWP = wp.xyz;
  vWN = normalize(mat3(uModel) * aNrm);
  gl_ClipDistance[0] = dot(wp, uClipPlane);
  gl_Position = uViewProj * wp;
}
)";

inline const char* FS_TERRAIN = R"(#version 330 core
in vec3 vWP;
in vec3 vWN;
out vec4 fragColor;

uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uAmbSky;
uniform vec3 uAmbGnd;
uniform vec3 uFogCol;
uniform float uFogDens;
uniform float uTime;
uniform float uNight;
uniform vec3 uDeep;
uniform vec3 uShal;

float h21(vec2 p) {
  p = fract(p * vec2(127.1, 311.7));
  p += dot(p, p + 34.5);
  return fract(p.x * p.y);
}
float vn(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(h21(i), h21(i + vec2(1.0, 0.0)), f.x),
             mix(h21(i + vec2(0.0, 1.0)), h21(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fbm(vec2 p) {
  float v = 0.0, a = 0.5;
  for (int i = 0; i < 4; i++) {
    v += a * vn(p);
    p *= 2.03;
    a *= 0.5;
  }
  return v;
}

void main() {
  vec3 N = normalize(vWN);
  vec3 L = normalize(uSunDir);
  vec3 V = normalize(uCamPos - vWP);
  float y = vWP.y;
  float slope = 1.0 - max(N.y, 0.0);

  // Mélange sable, roche volcanique/calcaire, végétation et ligne d'eau humide
  float nDetail = fbm(vWP.xz * 0.09);
  float nFine   = vn(vWP.xz * 0.45);
  vec3 sandCol  = mix(vec3(0.68, 0.60, 0.42), vec3(0.84, 0.77, 0.58), nDetail);
  vec3 rockCol  = mix(vec3(0.24, 0.25, 0.27), vec3(0.42, 0.41, 0.39), nFine);
  vec3 grassCol = mix(vec3(0.11, 0.26, 0.08), vec3(0.22, 0.42, 0.12), nDetail);

  vec3 albedo = mix(sandCol, grassCol, smoothstep(1.6, 5.2, y) * (1.0 - smoothstep(0.32, 0.62, slope)));
  albedo = mix(albedo, rockCol, smoothstep(0.28, 0.58, slope) + smoothstep(26.0, 48.0, y) * 0.65);

  // Zone humide au bord de l'eau
  float wet = 1.0 - smoothstep(-0.2, 1.35, y);
  albedo *= mix(1.0, 0.58, wet);

  // Éclairage direct + hémisphérique
  float NoL = max(dot(N, L), 0.0);
  vec3 amb = mix(uAmbGnd, uAmbSky, N.y * 0.5 + 0.5) * 0.72;
  vec3 col = albedo * (amb + uSunCol * NoL * 0.92);

  // Caustiques sous-marines et absorption
  if (y < 0.0) {
    float caust = pow(0.5 + 0.5 * sin(vWP.x * 1.4 + uTime * 2.1 + vn(vWP.xz * 0.8) * 3.0) *
                                    sin(vWP.z * 1.3 - uTime * 1.8), 3.0);
    col += uSunCol * caust * exp(y * 0.22) * 0.55 * (1.0 - uNight * 0.8);
    float absF = exp(y * 0.16);
    col = mix(mix(uDeep, uShal, absF), col, clamp(absF, 0.12, 1.0));
  }

  float dist = length(uCamPos - vWP);
  float fogF = clamp(1.0 - exp(-pow(dist * uFogDens, 1.55)), 0.0, 1.0);
  fragColor = vec4(mix(col, uFogCol, fogF), 1.0);
}
)";

// ------------------------------------------------------------
// Shader PBR unifié (planche, voile, foil, rider, îlots, yachts)
// ------------------------------------------------------------
inline const char* VS_LIT = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNrm;
layout(location=2) in vec2 aUv;
uniform mat4 uModel;
uniform mat4 uViewProj;
uniform mat4 uShadowMat;
uniform vec4 uClipPlane;
out vec3 vWP;
out vec3 vWN;
out vec2 vUv;
out vec4 vShPos;
void main() {
  vec4 wp = uModel * vec4(aPos, 1.0);
  vWP = wp.xyz;
  vWN = normalize(mat3(uModel) * aNrm);
  vUv = aUv;
  vShPos = uShadowMat * wp;
  gl_ClipDistance[0] = dot(wp, uClipPlane);
  gl_Position = uViewProj * wp;
}
)";

inline const char* FS_LIT = R"(#version 330 core
in vec3 vWP;
in vec3 vWN;
in vec2 vUv;
in vec4 vShPos;
out vec4 fragColor;

uniform vec3 uColor;
uniform vec3 uEmissive;
uniform float uRough;
uniform float uMetal;
uniform float uAlpha;
uniform float uUseTex;
uniform float uTranslucency;
uniform float uWetLine;
uniform sampler2D uAlbedoTex;
uniform sampler2D uShadowTex;
uniform float uHasShadow;
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uAmbSky;
uniform vec3 uAmbGnd;
uniform vec3 uFogCol;
uniform float uFogDens;
uniform float uNight;

float sampleShadow(vec4 sp, float bias) {
  if (uHasShadow < 0.5) return 1.0;
  vec3 proj = sp.xyz / max(sp.w, 1e-4) * 0.5 + 0.5;
  if (proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0 || proj.z > 1.0) return 1.0;
  float sh = 0.0;
  vec2 texel = vec2(1.0 / 1024.0);
  for (int x = -1; x <= 1; x++) {
    for (int y = -1; y <= 1; y++) {
      float pcf = texture(uShadowTex, proj.xy + vec2(x, y) * texel).r;
      sh += (proj.z - bias > pcf) ? 0.35 : 1.0;
    }
  }
  return sh / 9.0;
}

void main() {
  vec4 base = vec4(uColor, uAlpha);
  if (uUseTex > 0.5) {
    vec4 t = texture(uAlbedoTex, vUv);
    base.rgb *= t.rgb;
    base.a *= t.a;
  }
  if (base.a < 0.03) discard;

  vec3 N = normalize(vWN);
  if (!gl_FrontFacing) N = -N;
  vec3 L = normalize(uSunDir);
  vec3 V = normalize(uCamPos - vWP);
  vec3 H = normalize(L + V);

  if (uWetLine > 0.5) {
    float wet = 1.0 - smoothstep(-0.1, 0.9, vWP.y);
    base.rgb *= mix(1.0, 0.62, wet);
  }

  float NoL = max(dot(N, L), 0.0);
  float sh = sampleShadow(vShPos, 0.0028);

  // Speculaire GGX simple
  float r = clamp(uRough, 0.06, 1.0);
  float a2 = pow(r * r, 2.0);
  float NoH = max(dot(N, H), 0.0);
  float d = NoH * NoH * (a2 - 1.0) + 1.0;
  float spec = (a2 / max(3.14159265 * d * d, 1e-5)) * NoL * 0.25;
  vec3 f0 = mix(vec3(0.04), base.rgb, uMetal);

  vec3 amb = mix(uAmbGnd, uAmbSky, N.y * 0.5 + 0.5) * 0.78;
  vec3 col = base.rgb * (1.0 - uMetal * 0.65) * (amb + uSunCol * NoL * sh * 0.95)
           + (f0 + uSunCol * 0.5) * spec * sh;

  // Translucidité rétro-éclairée pour la voile et le feuillage
  if (uTranslucency > 0.01) {
    float bk = pow(max(dot(V, -L), 0.0), 2.5) * uTranslucency * (1.0 - uNight * 0.85);
    col += base.rgb * uSunCol * bk * 1.35;
  }

  col += uEmissive;

  float dist = length(uCamPos - vWP);
  float fogF = clamp(1.0 - exp(-pow(dist * uFogDens, 1.55)), 0.0, 1.0);
  fragColor = vec4(mix(col, uFogCol, fogF), base.a);
}
)";

// ------------------------------------------------------------
// Ruban de sillage / écume
// ------------------------------------------------------------
inline const char* VS_WAKE = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUv;
layout(location=2) in float aAlpha;
layout(location=3) in float aFoil;
uniform mat4 uViewProj;
out vec2 vUv;
out float vA;
out float vF;
void main() {
  vUv = aUv;
  vA = aAlpha;
  vF = aFoil;
  gl_Position = uViewProj * vec4(aPos, 1.0);
}
)";

inline const char* FS_WAKE = R"(#version 330 core
in vec2 vUv;
in float vA;
in float vF;
out vec4 fragColor;
uniform float uTime;
uniform float uNight;
uniform vec3 uFoam;
uniform vec3 uSSS;
void main() {
  float e = abs(vUv.x - 0.5) * 2.0;
  float fade = 1.0 - smoothstep(0.72, 1.0, e);
  float rail = smoothstep(0.45, 0.78, e) * (1.0 - smoothstep(0.84, 1.0, e));
  float n = 0.5 + 0.5 * sin(vUv.x * 16.0 + vUv.y * 8.0 - uTime * 4.0) * cos(vUv.y * 14.0 - uTime * 2.5);
  float alpha = clamp((rail * 0.95 + (1.0 - vF * 0.55) * (1.0 - e) * 0.45) * (0.55 + n * 0.45) * fade * vA, 0.0, 0.85);
  if (alpha < 0.02) discard;
  vec3 col = mix(uSSS, uFoam, clamp(rail * 0.7 + n * 0.4, 0.0, 1.0));
  col = mix(col, vec3(0.08, 1.25, 1.35), uNight * 0.85);
  fragColor = vec4(col, alpha);
}
)";

// ------------------------------------------------------------
// Particules d'embruns / gouttelettes
// ------------------------------------------------------------
inline const char* VS_PARTICLE = R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in float aSize;
layout(location=2) in float aAlpha;
uniform mat4 uViewProj;
uniform vec3 uCamPos;
uniform float uScale;
out float vA;
void main() {
  vA = aAlpha;
  if (aAlpha < 0.01) {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    gl_PointSize = 0.0;
    return;
  }
  float d = max(length(uCamPos - aPos), 0.6);
  gl_PointSize = clamp(aSize * uScale / d, 2.0, 64.0);
  gl_Position = uViewProj * vec4(aPos, 1.0);
}
)";

inline const char* FS_PARTICLE = R"(#version 330 core
in float vA;
out vec4 fragColor;
uniform vec3 uSunCol;
uniform float uNight;
void main() {
  float d = length(gl_PointCoord - 0.5);
  float a = (1.0 - smoothstep(0.10, 0.48, d)) * vA;
  if (a < 0.02) discard;
  vec3 col = mix(vec3(0.92, 0.97, 1.0) * (0.65 + uSunCol * 0.35), vec3(0.08, 1.15, 1.25), uNight * 0.75);
  fragColor = vec4(col, a);
}
)";

// ------------------------------------------------------------
// Occlusion ambiante SSAO (profondeur) + Flou bilatéral
// ------------------------------------------------------------
inline const char* FS_SSAO = R"(#version 330 core
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D uDepthTex;
uniform vec2 uTexel;
uniform float uNear;
uniform float uFar;

float linD(float d) {
  float z = d * 2.0 - 1.0;
  return (2.0 * uNear * uFar) / max(uFar + uNear - z * (uFar - uNear), 1e-4);
}

void main() {
  float d0 = linD(texture(uDepthTex, vUv).r);
  if (d0 > uFar * 0.8) { fragColor = vec4(1.0); return; }
  float occ = 0.0;
  float rad = clamp(6.0 / d0, 1.0, 5.0);
  const vec2 dirs[8] = vec2[8](
    vec2(1,0), vec2(-1,0), vec2(0,1), vec2(0,-1),
    vec2(0.7,0.7), vec2(-0.7,0.7), vec2(0.7,-0.7), vec2(-0.7,-0.7)
  );
  for (int i = 0; i < 8; i++) {
    float ds = linD(texture(uDepthTex, vUv + dirs[i] * uTexel * rad).r);
    float diff = d0 - ds;
    if (diff > 0.15 && diff < 6.0) occ += smoothstep(6.0, 0.25, diff);
  }
  float ao = clamp(1.0 - occ * 0.11, 0.45, 1.0);
  fragColor = vec4(ao, ao, ao, 1.0);
}
)";

inline const char* FS_BILATERAL = R"(#version 330 core
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D uTex;
uniform sampler2D uDepthTex;
uniform vec2 uDir;
uniform float uNear;
uniform float uFar;

float linD(float d) {
  float z = d * 2.0 - 1.0;
  return (2.0 * uNear * uFar) / max(uFar + uNear - z * (uFar - uNear), 1e-4);
}

void main() {
  float d0 = linD(texture(uDepthTex, vUv).r);
  vec4 acc = texture(uTex, vUv);
  float wSum = 1.0;
  for (int i = -2; i <= 2; i++) {
    if (i == 0) continue;
    vec2 uv = vUv + uDir * float(i);
    float ds = linD(texture(uDepthTex, uv).r);
    float w = exp(-abs(d0 - ds) * 0.35) * exp(-float(i * i) * 0.25);
    acc += texture(uTex, uv) * w;
    wSum += w;
  }
  fragColor = acc / wSum;
}
)";

// ------------------------------------------------------------
// Rayons volumétriques (god rays écran) + Bloom + Composite AgX
// ------------------------------------------------------------
inline const char* FS_VOL = R"(#version 330 core
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D uDepthTex;
uniform vec2 uSunUV;
uniform float uSunVis;
uniform vec3 uSunCol;
uniform float uVolScale;

void main() {
  if (uSunVis <= 0.01 || uVolScale <= 0.01) { fragColor = vec4(0.0); return; }
  vec2 delta = (uSunUV - vUv) * (1.0 / 12.0) * 0.85;
  vec2 uv = vUv;
  float decay = 1.0, acc = 0.0;
  for (int i = 0; i < 12; i++) {
    uv += delta;
    float d = texture(uDepthTex, clamp(uv, 0.002, 0.998)).r;
    float sky = smoothstep(0.994, 0.9998, d);
    acc += sky * decay * 0.085;
    decay *= 0.92;
  }
  float rad = 1.0 - clamp(length(vUv - uSunUV) * 1.15, 0.0, 1.0);
  fragColor = vec4(uSunCol * acc * rad * uSunVis * uVolScale * 0.52, 1.0);
}
)";

inline const char* FS_BLOOM_EXTRACT = R"(#version 330 core
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D uScene;
uniform float uThresh;
void main() {
  vec3 c = texture(uScene, vUv).rgb;
  float lum = dot(c, vec3(0.2126, 0.7152, 0.0722));
  float soft = smoothstep(uThresh * 0.75, uThresh * 1.35, lum);
  fragColor = vec4(c * soft, 1.0);
}
)";

inline const char* FS_BLUR = R"(#version 330 core
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D uTex;
uniform vec2 uDir;
void main() {
  vec3 c = texture(uTex, vUv).rgb * 0.227027;
  c += texture(uTex, vUv + uDir * 1.384615).rgb * 0.316216;
  c += texture(uTex, vUv - uDir * 1.384615).rgb * 0.316216;
  c += texture(uTex, vUv + uDir * 3.230769).rgb * 0.070270;
  c += texture(uTex, vUv - uDir * 3.230769).rgb * 0.070270;
  fragColor = vec4(c, 1.0);
}
)";

inline const char* FS_COMPOSITE = R"(#version 330 core
in vec2 vUv;
out vec4 fragColor;
uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform sampler2D uVol;
uniform sampler2D uSSAO;
uniform float uBloomInt;
uniform float uExposure;
uniform float uUnder;
uniform float uSpeed;
uniform vec3 uDeep;
uniform vec3 uShal;

// Approximation AgX (courbe filmique)
vec3 agxDefaultContrast(vec3 x) {
  vec3 x2 = x * x;
  vec3 x4 = x2 * x2;
  return + 15.5 * x4 * x2
         - 40.14 * x4 * x
         + 31.96 * x4
         - 6.868 * x2 * x
         + 0.4298 * x2
         + 0.1191 * x
         - 0.00232;
}
vec3 agxToneMap(vec3 col) {
  col = max(col, vec3(0.0));
  const mat3 agxIn = mat3(
    0.84247906, 0.04232824, 0.04237565,
    0.07843360, 0.87846864, 0.07843360,
    0.07922375, 0.07916613, 0.87914297
  );
  const mat3 agxOut = mat3(
    1.19687900, -0.05289685, -0.05297164,
    -0.09802088, 1.15190313, -0.09804345,
    -0.09902975, -0.09896118, 1.15107368
  );
  col = agxIn * col;
  col = clamp((log2(max(col, vec3(1e-5))) + 12.47393) / 16.5, 0.0, 1.0);
  col = agxDefaultContrast(col);
  col = agxOut * col;
  return clamp(col, 0.0, 1.0);
}

void main() {
  vec2 uv = vUv;
  // Légère aberration chromatique à haute vitesse
  float speedAmt = clamp((uSpeed - 22.0) / 28.0, 0.0, 1.0);
  vec2 dir = (uv - 0.5) * speedAmt * 0.004;
  vec3 col;
  col.r = texture(uScene, uv + dir).r;
  col.g = texture(uScene, uv).g;
  col.b = texture(uScene, uv - dir).b;

  float ao = texture(uSSAO, uv).r;
  col *= mix(1.0, ao, 0.42);
  col += texture(uBloom, uv).rgb * uBloomInt;
  col += texture(uVol, uv).rgb;

  // Voile sous-marin
  if (uUnder > 0.01) {
    vec3 tint = mix(uDeep, uShal, 0.45);
    col = mix(col, tint * 0.85, clamp(uUnder * 0.65, 0.0, 0.72));
  }

  col = agxToneMap(col * uExposure);
  // Vignette discrète
  float v = length(uv - 0.5);
  col *= mix(1.0, 0.82, smoothstep(0.42, 0.92, v));
  // Conversion linéaire -> sRGB
  col = pow(max(col, vec3(0.0)), vec3(1.0 / 2.2));
  fragColor = vec4(col, 1.0);
}
)";

} // namespace w3d
