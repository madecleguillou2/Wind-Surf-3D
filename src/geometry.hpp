#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include "gl_min.hpp"
#include "core.hpp"
#include "world.hpp"

namespace w3d {

struct Vertex {
  glm::vec3 pos;
  glm::vec3 nrm;
  glm::vec2 uv;
};

struct Mesh {
  GLuint vao = 0, vbo = 0, ebo = 0;
  GLsizei indexCount = 0;

  void upload(const std::vector<Vertex>& verts, const std::vector<uint32_t>& idx, bool dynamic = false) {
    destroy();
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(uint32_t), idx.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, pos)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, nrm)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glBindVertexArray(0);
    indexCount = static_cast<GLsizei>(idx.size());
  }

  void updateVerts(const std::vector<Vertex>& verts) const {
    if (!vbo) return;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, verts.size() * sizeof(Vertex), verts.data());
  }

  void draw() const {
    if (!vao || indexCount == 0) return;
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
  }

  void destroy() {
    if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
    if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
    if (ebo) { glDeleteBuffers(1, &ebo); ebo = 0; }
    indexCount = 0;
  }
};

inline void computeNormals(std::vector<Vertex>& verts, const std::vector<uint32_t>& idx) {
  for (auto& v : verts) v.nrm = glm::vec3(0.0f);
  for (size_t i = 0; i + 2 < idx.size(); i += 3) {
    auto& a = verts[idx[i + 0]];
    auto& b = verts[idx[i + 1]];
    auto& c = verts[idx[i + 2]];
    glm::vec3 n = glm::cross(b.pos - a.pos, c.pos - a.pos);
    a.nrm += n; b.nrm += n; c.nrm += n;
  }
  for (auto& v : verts) {
    float l = glm::length(v.nrm);
    v.nrm = (l > 1e-6f) ? (v.nrm / l) : glm::vec3(0.0f, 1.0f, 0.0f);
  }
}

// ============================================================
// Générateurs de primitives propres
// ============================================================
inline Mesh makeBoxMesh(float sx, float sy, float sz) {
  float x = sx * 0.5f, y = sy * 0.5f, z = sz * 0.5f;
  std::vector<Vertex> v = {
    {{-x,-y, z},{0,0,1},{0,0}}, {{ x,-y, z},{0,0,1},{1,0}}, {{ x, y, z},{0,0,1},{1,1}}, {{-x, y, z},{0,0,1},{0,1}},
    {{ x,-y,-z},{0,0,-1},{0,0}},{{-x,-y,-z},{0,0,-1},{1,0}},{{-x, y,-z},{0,0,-1},{1,1}},{{ x, y,-z},{0,0,-1},{0,1}},
    {{-x, y, z},{0,1,0},{0,0}}, {{ x, y, z},{0,1,0},{1,0}}, {{ x, y,-z},{0,1,0},{1,1}}, {{-x, y,-z},{0,1,0},{0,1}},
    {{-x,-y,-z},{0,-1,0},{0,0}},{{ x,-y,-z},{0,-1,0},{1,0}},{{ x,-y, z},{0,-1,0},{1,1}},{{-x,-y, z},{0,-1,0},{0,1}},
    {{ x,-y, z},{1,0,0},{0,0}}, {{ x,-y,-z},{1,0,0},{1,0}}, {{ x, y,-z},{1,0,0},{1,1}}, {{ x, y, z},{1,0,0},{0,1}},
    {{-x,-y,-z},{-1,0,0},{0,0}},{{-x,-y, z},{-1,0,0},{1,0}},{{-x, y, z},{-1,0,0},{1,1}},{{-x, y,-z},{-1,0,0},{0,1}}
  };
  std::vector<uint32_t> ix;
  for (uint32_t f = 0; f < 6; ++f) {
    uint32_t b = f * 4;
    ix.insert(ix.end(), { b, b+1, b+2, b, b+2, b+3 });
  }
  Mesh m; m.upload(v, ix); return m;
}

inline Mesh makeCylinderMesh(float rTop, float rBot, float h, int segs = 12) {
  std::vector<Vertex> v;
  std::vector<uint32_t> ix;
  for (int i = 0; i <= segs; ++i) {
    float u = static_cast<float>(i) / segs;
    float a = u * TAU;
    float ca = std::cos(a), sa = std::sin(a);
    v.push_back({ { ca * rBot, -h * 0.5f, sa * rBot }, { ca, 0, sa }, { u, 0 } });
    v.push_back({ { ca * rTop,  h * 0.5f, sa * rTop }, { ca, 0, sa }, { u, 1 } });
  }
  for (int i = 0; i < segs; ++i) {
    uint32_t b = i * 2;
    ix.insert(ix.end(), { b, b+2, b+1, b+1, b+2, b+3 });
  }
  computeNormals(v, ix);
  Mesh m; m.upload(v, ix); return m;
}

inline Mesh makeSphereMesh(float r, int stacks = 10, int slices = 14) {
  std::vector<Vertex> v;
  std::vector<uint32_t> ix;
  for (int i = 0; i <= stacks; ++i) {
    float tv = static_cast<float>(i) / stacks;
    float phi = tv * PI;
    for (int j = 0; j <= slices; ++j) {
      float tu = static_cast<float>(j) / slices;
      float th = tu * TAU;
      glm::vec3 n(std::sin(phi) * std::cos(th), std::cos(phi), std::sin(phi) * std::sin(th));
      v.push_back({ n * r, n, { tu, tv } });
    }
  }
  int rw = slices + 1;
  for (int i = 0; i < stacks; ++i) {
    for (int j = 0; j < slices; ++j) {
      uint32_t a = i * rw + j, b = a + 1, c = a + rw, d = c + 1;
      ix.insert(ix.end(), { a, c, b, b, c, d });
    }
  }
  Mesh m; m.upload(v, ix); return m;
}

// Planche de slalom / IQFoil sculptée avec rocker, rails et pont
inline Mesh makeBoardMesh() {
  const int NS = 32, NR = 28;
  std::vector<Vertex> v;
  std::vector<uint32_t> ix;
  for (int i = 0; i <= NS; ++i) {
    float t = static_cast<float>(i) / NS;
    float z = lerpf(Z_NOSE, Z_TAIL, t);
    float hw = std::max(boardHW(t), 0.002f);
    for (int j = 0; j <= NR; ++j) {
      float th = (static_cast<float>(j) / NR) * TAU;
      float ct = std::cos(th), st = std::sin(th);
      float x = (ct >= 0 ? 1.0f : -1.0f) * hw * std::pow(std::fabs(ct), 0.92f);
      float top = deckY(x, z), bot = boardBotY(x, z);
      float mid = (top + bot) * 0.5f, half = (top - bot) * 0.5f;
      float y = st >= 0.0f ? mid + half * std::pow(st, 0.56f) : lerpf(bot, mid, 1.0f - std::pow(-st, 0.42f));
      float uN = (x / std::max(hw, 0.001f)) * 0.5f + 0.5f;
      float u = st >= 0.0f ? lerpf(0.02f, 0.48f, clampf(uN, 0.0f, 1.0f)) : lerpf(0.52f, 0.98f, clampf(uN, 0.0f, 1.0f));
      v.push_back({ { x, y, z }, { 0, 1, 0 }, { u, 1.0f - t } });
    }
  }
  int rw = NR + 1;
  for (int i = 0; i < NS; ++i) {
    for (int j = 0; j < NR; ++j) {
      uint32_t a = i * rw + j, b = a + 1, c = a + rw, d = c + 1;
      ix.insert(ix.end(), { a, b, c, b, d, c });
    }
  }
  computeNormals(v, ix);
  Mesh m; m.upload(v, ix); return m;
}

// Voile dynamique mise à jour chaque frame selon le creux / twist / faseyement
struct DynamicSail {
  static constexpr int SU = 14, SV = 16;
  Mesh mesh;
  std::vector<Vertex> verts;
  std::vector<uint32_t> idx;

  void init() {
    verts.resize((SU + 1) * (SV + 1));
    idx.clear();
    for (int j = 0; j <= SV; ++j) {
      for (int i = 0; i <= SU; ++i) {
        verts[j * (SU + 1) + i].uv = { static_cast<float>(i) / SU, static_cast<float>(j) / SV };
      }
    }
    int rw = SU + 1;
    for (int j = 0; j < SV; ++j) {
      for (int i = 0; i < SU; ++i) {
        uint32_t a = j * rw + i, b = a + 1, c = a + rw, d = c + 1;
        idx.insert(idx.end(), { a, b, c, b, d, c });
      }
    }
    update(0.4f, 0.0f, 0.2f, 0.0f);
    mesh.upload(verts, idx, true);
  }

  void update(float camb, float flut, float tw, float tm) {
    for (int j = 0; j <= SV; ++j) {
      float v = static_cast<float>(j) / SV;
      for (int i = 0; i <= SU; ++i) {
        float u = static_cast<float>(i) / SU;
        verts[j * (SU + 1) + i].pos = sailPoint(u, v, camb, flut, tw, tm, 1.0f);
      }
    }
    computeNormals(verts, idx);
    if (mesh.vbo) mesh.updateVerts(verts);
  }

  void destroy() { mesh.destroy(); }
};

// Mât courbé dynamique
inline Mesh makeMastMesh() {
  const int SV = 18, SR = 8;
  std::vector<Vertex> v;
  std::vector<uint32_t> ix;
  for (int i = 0; i <= SV; ++i) {
    float tv = static_cast<float>(i) / SV;
    float my = 0, mz = 0;
    mastYZ(tv, 1.0f, my, mz);
    float r = lerpf(0.029f, 0.014f, tv);
    for (int j = 0; j <= SR; ++j) {
      float th = (static_cast<float>(j) / SR) * TAU;
      v.push_back({ { std::cos(th) * r, my, mz + std::sin(th) * r }, { std::cos(th), 0, std::sin(th) }, { static_cast<float>(j) / SR, tv } });
    }
  }
  int rw = SR + 1;
  for (int i = 0; i < SV; ++i) {
    for (int j = 0; j < SR; ++j) {
      uint32_t a = i * rw + j, b = a + 1, c = a + rw, d = c + 1;
      ix.insert(ix.end(), { a, b, c, b, d, c });
    }
  }
  computeNormals(v, ix);
  Mesh m; m.upload(v, ix); return m;
}

// Maillage terrain combiné pour les massifs actifs
inline Mesh buildTerrainMesh(const World& world) {
  std::vector<Vertex> v;
  std::vector<uint32_t> ix;
  uint32_t base = 0;
  for (const auto& m : world.activeMassifs) {
    if (m.shoal) continue;
    int seg = (std::hypot(m.wx, m.wz) < 520.0f) ? 56 : 36;
    float span = m.r * 3.0f;
    for (int iz = 0; iz <= seg; ++iz) {
      float lz = (static_cast<float>(iz) / seg - 0.5f) * span;
      for (int ix0 = 0; ix0 <= seg; ++ix0) {
        float lx = (static_cast<float>(ix0) / seg - 0.5f) * span;
        float wx = m.wx + lx, wz = m.wz + lz;
        float y = world.terrainH(wx, wz);
        v.push_back({ { wx - world.worldOX, y, wz - world.worldOZ }, { 0, 1, 0 },
                      { static_cast<float>(ix0) / seg, static_cast<float>(iz) / seg } });
      }
    }
    int rw = seg + 1;
    for (int iz = 0; iz < seg; ++iz) {
      for (int ix0 = 0; ix0 < seg; ++ix0) {
        uint32_t a = base + iz * rw + ix0, b = a + 1, c = a + rw, d = c + 1;
        ix.insert(ix.end(), { a, c, b, b, c, d });
      }
    }
    base = static_cast<uint32_t>(v.size());
  }
  computeNormals(v, ix);
  Mesh mesh;
  mesh.upload(v, ix);
  return mesh;
}

// ============================================================
// Textures procédurales CPU (planche AERO & voile FRA 07)
// ============================================================
inline GLuint makeBoardTexture() {
  const int W = 512, H = 512;
  std::vector<uint8_t> px(W * H * 4, 255);
  for (int y = 0; y < H; ++y) {
    for (int x = 0; x < W; ++x) {
      int idx = (y * W + x) * 4;
      bool deck = (x < W / 2);
      float u = deck ? (static_cast<float>(x) / (W / 2)) : (static_cast<float>(x - W / 2) / (W / 2));
      float v = static_cast<float>(y) / H;
      // Trame carbone subtile
      int carb = (((x >> 2) + (y >> 2)) & 1) ? 14 : 0;
      uint8_t r = 20 + carb, g = 28 + carb, b = 40 + carb;
      if (deck) {
        if (v < 0.36f) { // Nez orange / blanc
          r = 242; g = 245; b = 250;
          if (v < 0.22f) { r = 255; g = static_cast<uint8_t>(lerpf(76, 175, v / 0.22f)); b = 32; }
        } else if (v > 0.48f) { // Pad EVA sombre avec liserés
          r = 16; g = 21; b = 30;
          if (u < 0.08f || u > 0.92f) { r = 255; g = 88; b = 34; }
          if (std::fabs(u - 0.5f) < 0.02f) { r = 0; g = 205; b = 255; }
        }
      } else { // Carène
        if (std::fabs(u - 0.5f) < 0.14f) { r = 240; g = 246; b = 252; }
        if (std::fabs(std::fabs(u - 0.5f) - 0.14f) < 0.025f) { r = 255; g = 84; b = 34; }
      }
      px[idx] = r; px[idx + 1] = g; px[idx + 2] = b; px[idx + 3] = 255;
    }
  }
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  return tex;
}

inline GLuint makeSailTexture() {
  const int W = 512, H = 512;
  std::vector<uint8_t> px(W * H * 4, 255);
  for (int y = 0; y < H; ++y) {
    float v = static_cast<float>(y) / H; // 0 bas, 1 haut
    for (int x = 0; x < W; ++x) {
      float u = static_cast<float>(x) / W; // 0 guindant, 1 chute
      int idx = (y * W + x) * 4;
      // Monofilm translucide central
      uint8_t r = 215, g = 238, b = 252, a = 115;
      // Bandeau supérieur racing orange / or
      if (v > 0.62f) {
        r = 255; g = static_cast<uint8_t>(lerpf(92, 198, (v - 0.62f) / 0.38f)); b = 36; a = 248;
      } else if (v > 0.57f) {
        r = 0; g = 206; b = 255; a = 245;
      } else if (v < 0.24f) {
        r = 16; g = 24; b = 38; a = 248;
      }
      // Fourreau de mât & bordure
      if (u < 0.09f || u > 0.96f) { r = 14; g = 18; b = 26; a = 255; }
      // 7 lattes carbone
      const float bat[7] = { 0.085f, 0.205f, 0.355f, 0.51f, 0.665f, 0.81f, 0.935f };
      for (int i = 0; i < 7; ++i) {
        if (std::fabs(v - bat[i]) < 0.011f) { r = 14; g = 18; b = 24; a = 255; }
      }
      // Marquage stylisé "07" dans la fenêtre centrale
      if (v > 0.34f && v < 0.50f && u > 0.30f && u < 0.62f) {
        float lu = (u - 0.30f) / 0.32f, lv = (v - 0.34f) / 0.16f;
        bool d0 = (lu < 0.42f) && (lu < 0.09f || lu > 0.33f || lv < 0.18f || lv > 0.82f);
        bool d7 = (lu > 0.54f) && (lv > 0.80f || std::fabs((lu - 0.54f) - lv * 0.40f) < 0.08f);
        if (d0 || d7) { r = 14; g = 22; b = 36; a = 255; }
      }
      px[idx] = r; px[idx + 1] = g; px[idx + 2] = b; px[idx + 3] = a;
    }
  }
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return tex;
}

} // namespace w3d
