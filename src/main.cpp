#pragma once
// Chargeur OpenGL 3.3 Core minimaliste sans dépendance externe (remplace GLAD/GLEW).
// Sur macOS, utilise directement <OpenGL/gl3.h>.
// Sur Windows/Linux, charge dynamiquement les fonctions via glfwGetProcAddress.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#ifdef __APPLE__
  #define GL_SILENCE_DEPRECATION
  #include <OpenGL/gl3.h>
  inline bool wglLoadGL() { return true; }
#else
  #if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
      #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
      #define NOMINMAX
    #endif
    #include <windows.h>
  #endif
  #include <GLFW/glfw3.h>
  #include <GL/gl.h>

  // Types manquants dans gl.h 1.1 sous Windows
  #ifndef GL_VERSION_1_5
    typedef ptrdiff_t GLsizeiptr;
    typedef ptrdiff_t GLintptr;
  #endif
  #ifndef GL_VERSION_2_0
    typedef char GLchar;
  #endif

  // Constantes OpenGL 3.3 Core
  #ifndef GL_ARRAY_BUFFER
    #define GL_ARRAY_BUFFER                   0x8892
    #define GL_ELEMENT_ARRAY_BUFFER           0x8893
    #define GL_STATIC_DRAW                    0x88E4
    #define GL_DYNAMIC_DRAW                   0x88E8
    #define GL_STREAM_DRAW                    0x88E0
  #endif
  #ifndef GL_FRAGMENT_SHADER
    #define GL_FRAGMENT_SHADER                0x8B30
    #define GL_VERTEX_SHADER                  0x8B31
    #define GL_COMPILE_STATUS                 0x8B81
    #define GL_LINK_STATUS                    0x8B82
    #define GL_INFO_LOG_LENGTH                0x8B84
  #endif
  #ifndef GL_TEXTURE0
    #define GL_TEXTURE0                       0x84C0
  #endif
  #ifndef GL_CLAMP_TO_EDGE
    #define GL_CLAMP_TO_EDGE                  0x812F
  #endif
  #ifndef GL_FRAMEBUFFER
    #define GL_FRAMEBUFFER                    0x8D40
    #define GL_RENDERBUFFER                   0x8D41
    #define GL_COLOR_ATTACHMENT0              0x8CE0
    #define GL_DEPTH_ATTACHMENT               0x8D00
    #define GL_FRAMEBUFFER_COMPLETE           0x8CD5
  #endif
  #ifndef GL_RGBA16F
    #define GL_RGBA16F                        0x881A
    #define GL_RGB16F                         0x881B
    #define GL_DEPTH_COMPONENT24              0x81A6
    #define GL_DEPTH_COMPONENT32F             0x8CAC
    #define GL_HALF_FLOAT                     0x140B
  #endif
  #ifndef GL_RG
    #define GL_RG                             0x8227
    #define GL_R16F                           0x822D
    #define GL_RG16F                          0x822F
  #endif
  #ifndef GL_CLIP_DISTANCE0
    #define GL_CLIP_DISTANCE0                 0x3000
  #endif
  #ifndef GL_PROGRAM_POINT_SIZE
    #define GL_PROGRAM_POINT_SIZE             0x8642
  #endif
  #ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
    #define GL_TEXTURE_MAX_ANISOTROPY_EXT     0x84FE
    #define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
  #endif
  #ifndef GL_MULTISAMPLE
    #define GL_MULTISAMPLE                    0x809D
  #endif
  #ifndef GL_UNSIGNED_INT_24_8
    #define GL_UNSIGNED_INT_24_8              0x84FA
  #endif
  #ifndef GL_DEPTH_COMPONENT
    #define GL_DEPTH_COMPONENT                0x1902
  #endif

  #ifndef APIENTRYP
    #ifdef APIENTRY
      #define APIENTRYP APIENTRY *
    #else
      #define APIENTRYP *
    #endif
  #endif

  // Liste des fonctions OpenGL 3.3 Core préfixées wgl_ pour éviter les collisions avec gl.h
  #define WGL_GL_LIST(X) \
    X(void,      GenBuffers,              (GLsizei n, GLuint* buffers)) \
    X(void,      DeleteBuffers,           (GLsizei n, const GLuint* buffers)) \
    X(void,      BindBuffer,              (GLenum target, GLuint buffer)) \
    X(void,      BufferData,              (GLenum target, GLsizeiptr size, const void* data, GLenum usage)) \
    X(void,      BufferSubData,           (GLenum target, GLintptr offset, GLsizeiptr size, const void* data)) \
    X(void,      GenVertexArrays,         (GLsizei n, GLuint* arrays)) \
    X(void,      DeleteVertexArrays,      (GLsizei n, const GLuint* arrays)) \
    X(void,      BindVertexArray,         (GLuint array)) \
    X(void,      EnableVertexAttribArray, (GLuint index)) \
    X(void,      VertexAttribPointer,     (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)) \
    X(void,      VertexAttribDivisor,     (GLuint index, GLuint divisor)) \
    X(void,      DrawArraysInstanced,     (GLenum mode, GLint first, GLsizei count, GLsizei instancecount)) \
    X(void,      DrawElementsInstanced,   (GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei instancecount)) \
    X(GLuint,    CreateShader,            (GLenum type)) \
    X(void,      DeleteShader,            (GLuint shader)) \
    X(void,      ShaderSource,            (GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length)) \
    X(void,      CompileShader,           (GLuint shader)) \
    X(void,      GetShaderiv,             (GLuint shader, GLenum pname, GLint* params)) \
    X(void,      GetShaderInfoLog,        (GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(GLuint,    CreateProgram,           (void)) \
    X(void,      DeleteProgram,           (GLuint program)) \
    X(void,      AttachShader,            (GLuint program, GLuint shader)) \
    X(void,      LinkProgram,             (GLuint program)) \
    X(void,      UseProgram,              (GLuint program)) \
    X(void,      GetProgramiv,            (GLuint program, GLenum pname, GLint* params)) \
    X(void,      GetProgramInfoLog,       (GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(GLint,     GetUniformLocation,      (GLuint program, const GLchar* name)) \
    X(void,      Uniform1i,               (GLint loc, GLint v0)) \
    X(void,      Uniform1f,               (GLint loc, GLfloat v0)) \
    X(void,      Uniform2f,               (GLint loc, GLfloat v0, GLfloat v1)) \
    X(void,      Uniform3f,               (GLint loc, GLfloat v0, GLfloat v1, GLfloat v2)) \
    X(void,      Uniform4f,               (GLint loc, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3)) \
    X(void,      Uniform2fv,              (GLint loc, GLsizei count, const GLfloat* value)) \
    X(void,      Uniform3fv,              (GLint loc, GLsizei count, const GLfloat* value)) \
    X(void,      Uniform4fv,              (GLint loc, GLsizei count, const GLfloat* value)) \
    X(void,      UniformMatrix3fv,        (GLint loc, GLsizei count, GLboolean transpose, const GLfloat* value)) \
    X(void,      UniformMatrix4fv,        (GLint loc, GLsizei count, GLboolean transpose, const GLfloat* value)) \
    X(void,      ActiveTexture,           (GLenum texture)) \
    X(void,      GenerateMipmap,          (GLenum target)) \
    X(void,      GenFramebuffers,         (GLsizei n, GLuint* fbos)) \
    X(void,      DeleteFramebuffers,      (GLsizei n, const GLuint* fbos)) \
    X(void,      BindFramebuffer,         (GLenum target, GLuint fbo)) \
    X(void,      FramebufferTexture2D,    (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
    X(void,      GenRenderbuffers,        (GLsizei n, GLuint* rbos)) \
    X(void,      DeleteRenderbuffers,     (GLsizei n, const GLuint* rbos)) \
    X(void,      BindRenderbuffer,        (GLenum target, GLuint rbo)) \
    X(void,      RenderbufferStorage,     (GLenum target, GLenum internalformat, GLsizei width, GLsizei height)) \
    X(void,      FramebufferRenderbuffer, (GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint rbo)) \
    X(GLenum,    CheckFramebufferStatus,  (GLenum target))

  #define WGL_DECL(ret, name, args) using PFN_wgl_##name = ret (APIENTRYP) args; inline PFN_wgl_##name wgl_##name = nullptr;
  WGL_GL_LIST(WGL_DECL)
  #undef WGL_DECL

  inline bool wglLoadGL() {
    bool ok = true;
    #define WGL_LOAD(ret, name, args) \
      wgl_##name = reinterpret_cast<PFN_wgl_##name>(glfwGetProcAddress("gl" #name)); \
      if (!wgl_##name) { std::fprintf(stderr, "[GL] Fonction manquante: gl%s\n", #name); ok = false; }
    WGL_GL_LIST(WGL_LOAD)
    #undef WGL_LOAD
    return ok;
  }

  #define glGenBuffers              wgl_GenBuffers
  #define glDeleteBuffers           wgl_DeleteBuffers
  #define glBindBuffer              wgl_BindBuffer
  #define glBufferData              wgl_BufferData
  #define glBufferSubData           wgl_BufferSubData
  #define glGenVertexArrays         wgl_GenVertexArrays
  #define glDeleteVertexArrays      wgl_DeleteVertexArrays
  #define glBindVertexArray         wgl_BindVertexArray
  #define glEnableVertexAttribArray wgl_EnableVertexAttribArray
  #define glVertexAttribPointer     wgl_VertexAttribPointer
  #define glVertexAttribDivisor     wgl_VertexAttribDivisor
  #define glDrawArraysInstanced     wgl_DrawArraysInstanced
  #define glDrawElementsInstanced   wgl_DrawElementsInstanced
  #define glCreateShader            wgl_CreateShader
  #define glDeleteShader            wgl_DeleteShader
  #define glShaderSource            wgl_ShaderSource
  #define glCompileShader           wgl_CompileShader
  #define glGetShaderiv             wgl_GetShaderiv
  #define glGetShaderInfoLog        wgl_GetShaderInfoLog
  #define glCreateProgram           wgl_CreateProgram
  #define glDeleteProgram           wgl_DeleteProgram
  #define glAttachShader            wgl_AttachShader
  #define glLinkProgram             wgl_LinkProgram
  #define glUseProgram              wgl_UseProgram
  #define glGetProgramiv            wgl_GetProgramiv
  #define glGetProgramInfoLog       wgl_GetProgramInfoLog
  #define glGetUniformLocation      wgl_GetUniformLocation
  #define glUniform1i               wgl_Uniform1i
  #define glUniform1f               wgl_Uniform1f
  #define glUniform2f               wgl_Uniform2f
  #define glUniform3f               wgl_Uniform3f
  #define glUniform4f               wgl_Uniform4f
  #define glUniform2fv              wgl_Uniform2fv
  #define glUniform3fv              wgl_Uniform3fv
  #define glUniform4fv              wgl_Uniform4fv
  #define glUniformMatrix3fv        wgl_UniformMatrix3fv
  #define glUniformMatrix4fv        wgl_UniformMatrix4fv
  #define glActiveTexture           wgl_ActiveTexture
  #define glGenerateMipmap          wgl_GenerateMipmap
  #define glGenFramebuffers         wgl_GenFramebuffers
  #define glDeleteFramebuffers      wgl_DeleteFramebuffers
  #define glBindFramebuffer         wgl_BindFramebuffer
  #define glFramebufferTexture2D    wgl_FramebufferTexture2D
  #define glGenRenderbuffers        wgl_GenRenderbuffers
  #define glDeleteRenderbuffers     wgl_DeleteRenderbuffers
  #define glBindRenderbuffer        wgl_BindRenderbuffer
  #define glRenderbufferStorage     wgl_RenderbufferStorage
  #define glFramebufferRenderbuffer wgl_FramebufferRenderbuffer
  #define glCheckFramebufferStatus  wgl_CheckFramebufferStatus
#endif

// Utilitaire de compilation de shaders OpenGL 3.3 Core
struct GLShader {
  GLuint prog = 0;

  bool compile(const char* vsSrc, const char* fsSrc, const char* debugName = "shader") {
    auto compileOne = [&](GLenum type, const char* src, const char* stage) -> GLuint {
      GLuint s = glCreateShader(type);
      glShaderSource(s, 1, &src, nullptr);
      glCompileShader(s);
      GLint ok = 0;
      glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
      if (!ok) {
        char log[4096] = {};
        glGetShaderInfoLog(s, sizeof(log) - 1, nullptr, log);
        std::fprintf(stderr, "[GLSL] Erreur (%s / %s):\n%s\n", debugName, stage, log);
      }
      return s;
    };

    GLuint vs = compileOne(GL_VERTEX_SHADER, vsSrc, "VS");
    GLuint fs = compileOne(GL_FRAGMENT_SHADER, fsSrc, "FS");
    prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
      char log[4096] = {};
      glGetProgramInfoLog(prog, sizeof(log) - 1, nullptr, log);
      std::fprintf(stderr, "[GLSL] Erreur de liaison (%s):\n%s\n", debugName, log);
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return ok != 0;
  }

  void destroy() {
    if (prog) { glDeleteProgram(prog); prog = 0; }
  }

  void use() const { glUseProgram(prog); }
  GLint loc(const char* name) const { return glGetUniformLocation(prog, name); }
  void setInt(const char* n, int v) const { GLint l = loc(n); if (l >= 0) glUniform1i(l, v); }
  void setFloat(const char* n, float v) const { GLint l = loc(n); if (l >= 0) glUniform1f(l, v); }
  void setVec2(const char* n, const glm::vec2& v) const { GLint l = loc(n); if (l >= 0) glUniform2f(l, v.x, v.y); }
  void setVec3(const char* n, const glm::vec3& v) const { GLint l = loc(n); if (l >= 0) glUniform3f(l, v.x, v.y, v.z); }
  void setVec4(const char* n, const glm::vec4& v) const { GLint l = loc(n); if (l >= 0) glUniform4f(l, v.x, v.y, v.z, v.w); }
  void setMat3(const char* n, const glm::mat3& m) const { GLint l = loc(n); if (l >= 0) glUniformMatrix3fv(l, 1, GL_FALSE, glm::value_ptr(m)); }
  void setMat4(const char* n, const glm::mat4& m) const { GLint l = loc(n); if (l >= 0) glUniformMatrix4fv(l, 1, GL_FALSE, glm::value_ptr(m)); }
};

struct RenderTarget {
  GLuint fbo = 0;
  GLuint colorTex = 0;
  GLuint depthTex = 0;
  GLuint depthRbo = 0;
  int w = 0, h = 0;
  bool hasDepthTex = false;

  void create(int width, int height, bool hdr, bool withDepthTex, bool depthOnly = false) {
    destroy();
    w = width < 64 ? 64 : width;
    h = height < 64 ? 64 : height;
    hasDepthTex = withDepthTex;

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    if (!depthOnly) {
      glGenTextures(1, &colorTex);
      glBindTexture(GL_TEXTURE_2D, colorTex);
      glTexImage2D(GL_TEXTURE_2D, 0, hdr ? GL_RGBA16F : GL_RGBA8, w, h, 0, GL_RGBA,
                   hdr ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTex, 0);
    }

    if (withDepthTex || depthOnly) {
      glGenTextures(1, &depthTex);
      glBindTexture(GL_TEXTURE_2D, depthTex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex, 0);
    } else {
      glGenRenderbuffers(1, &depthRbo);
      glBindRenderbuffer(GL_RENDERBUFFER, depthRbo);
      glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
      glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRbo);
    }

    if (depthOnly) {
      glDrawBuffer(GL_NONE);
      glReadBuffer(GL_NONE);
    }

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
      std::fprintf(stderr, "[GL] FBO incomplet: 0x%x (%dx%d)\n", status, w, h);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }

  void destroy() {
    if (fbo)      { glDeleteFramebuffers(1, &fbo); fbo = 0; }
    if (colorTex) { glDeleteTextures(1, &colorTex); colorTex = 0; }
    if (depthTex) { glDeleteTextures(1, &depthTex); depthTex = 0; }
    if (depthRbo) { glDeleteRenderbuffers(1, &depthRbo); depthRbo = 0; }
    w = h = 0;
  }
};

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

#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include "imgui.h"
#include "gl_min.hpp"
#include "core.hpp"
#include "shaders.hpp"
#include "world.hpp"
#include "geometry.hpp"
#include "audio.hpp"

namespace w3d {

class Renderer {
public:
  int fbW = 1280, fbH = 720;
  float camNear = 0.25f, camFar = 2200.0f;
  glm::vec3 camPos{0, 4, 12};

  bool init(int w, int h, const World& world) {
    fbW = std::max(w, 320);
    fbH = std::max(h, 200);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Compilation de tous les shaders
    sSky.compile(VS_SKY, FS_SKY, "sky");
    sOcean.compile(VS_OCEAN, FS_OCEAN, "ocean");
    sTerrain.compile(VS_TERRAIN, FS_TERRAIN, "terrain");
    sLit.compile(VS_LIT, FS_LIT, "lit");
    sWake.compile(VS_WAKE, FS_WAKE, "wake");
    sPart.compile(VS_PARTICLE, FS_PARTICLE, "particle");
    sSSAO.compile(VS_FULLSCREEN, FS_SSAO, "ssao");
    sBiBlur.compile(VS_FULLSCREEN, FS_BILATERAL, "bilateral");
    sVol.compile(VS_FULLSCREEN, FS_VOL, "vol");
    sBloomEx.compile(VS_FULLSCREEN, FS_BLOOM_EXTRACT, "bloom_extract");
    sBlur.compile(VS_FULLSCREEN, FS_BLUR, "blur");
    sComp.compile(VS_FULLSCREEN, FS_COMPOSITE, "composite");

    createFullscreenQuad();
    createSkyCube();
    createOceanGrids();
    createDynamicBuffers();

    // Textures procédurales & bathymétrie
    boardTex = makeBoardTexture();
    sailTex = makeSailTexture();
    glGenTextures(1, &bathyTex);
    glBindTexture(GL_TEXTURE_2D, bathyTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, BATHY_SZ, BATHY_SZ, 0, GL_RGBA, GL_UNSIGNED_BYTE, world.bathyRGBA.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Maillages du jeu
    boardMesh = makeBoardMesh();
    mastMesh  = makeMastMesh();
    sail.init();
    boxMesh   = makeBoxMesh(1, 1, 1);
    cylMesh   = makeCylinderMesh(1, 1, 1, 12);
    sphMesh   = makeSphereMesh(1, 10, 12);
    terrainMesh = buildTerrainMesh(world);

    resize(fbW, fbH, false);
    return true;
  }

  void resize(int w, int h, bool highQuality) {
    fbW = std::max(w, 320);
    fbH = std::max(h, 200);
    highQ_ = highQuality;

    // Tailles calibrées pour GPU intégré (8 Go RAM)
    float reflScale = highQ_ ? 0.50f : 0.35f;
    float volScale  = highQ_ ? 0.40f : 0.28f;
    int shadowSz    = highQ_ ? 2048  : 1024;

    sceneRT.create(fbW, fbH, true, true);
    refractRT.create(static_cast<int>(fbW * 0.50f), static_cast<int>(fbH * 0.50f), true, false);
    reflRT.create(static_cast<int>(fbW * reflScale), static_cast<int>(fbH * reflScale), true, false);
    ssaoRT.create(static_cast<int>(fbW * 0.50f), static_cast<int>(fbH * 0.50f), false, false);
    ssaoBlurRT.create(static_cast<int>(fbW * 0.50f), static_cast<int>(fbH * 0.50f), false, false);
    volRT.create(static_cast<int>(fbW * volScale), static_cast<int>(fbH * volScale), true, false);
    volBlurRT.create(static_cast<int>(fbW * volScale), static_cast<int>(fbH * volScale), true, false);
    bloomRT1.create(static_cast<int>(fbW * 0.25f), static_cast<int>(fbH * 0.25f), true, false);
    bloomRT2.create(static_cast<int>(fbW * 0.25f), static_cast<int>(fbH * 0.25f), true, false);
    shadowRT.create(shadowSz, shadowSz, false, true, true);
  }

  void shutdown() {
    sceneRT.destroy(); refractRT.destroy(); reflRT.destroy();
    ssaoRT.destroy(); ssaoBlurRT.destroy();
    volRT.destroy(); volBlurRT.destroy();
    bloomRT1.destroy(); bloomRT2.destroy();
    shadowRT.destroy();
    boardMesh.destroy(); mastMesh.destroy(); sail.destroy();
    boxMesh.destroy(); cylMesh.destroy(); sphMesh.destroy(); terrainMesh.destroy();
    sSky.destroy(); sOcean.destroy(); sTerrain.destroy(); sLit.destroy();
    sWake.destroy(); sPart.destroy(); sSSAO.destroy(); sBiBlur.destroy();
    sVol.destroy(); sBloomEx.destroy(); sBlur.destroy(); sComp.destroy();
    if (bathyTex) glDeleteTextures(1, &bathyTex);
    if (boardTex) glDeleteTextures(1, &boardTex);
    if (sailTex)  glDeleteTextures(1, &sailTex);
    if (fsVAO) glDeleteVertexArrays(1, &fsVAO);
    if (fsVBO) glDeleteBuffers(1, &fsVBO);
    if (skyVAO) glDeleteVertexArrays(1, &skyVAO);
    if (skyVBO) glDeleteBuffers(1, &skyVBO);
    if (oceanVAO) glDeleteVertexArrays(1, &oceanVAO);
    if (oceanVBO) glDeleteBuffers(1, &oceanVBO);
    if (oceanEBO) glDeleteBuffers(1, &oceanEBO);
    if (outerVAO) glDeleteVertexArrays(1, &outerVAO);
    if (outerVBO) glDeleteBuffers(1, &outerVBO);
    if (outerEBO) glDeleteBuffers(1, &outerEBO);
    if (wakeVAO) glDeleteVertexArrays(1, &wakeVAO);
    if (wakeVBO) glDeleteBuffers(1, &wakeVBO);
    if (partVAO) glDeleteVertexArrays(1, &partVAO);
    if (partVBO) glDeleteBuffers(1, &partVBO);
  }

  void render(World& world, const Config& cfg, State& S) {
    if (cfg.highQuality != highQ_) resize(fbW, fbH, cfg.highQuality);

    if (world.terrainDirty) {
      terrainMesh = buildTerrainMesh(world);
      world.terrainDirty = false;
    }
    if (world.bathyDirty) {
      glBindTexture(GL_TEXTURE_2D, bathyTex);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, BATHY_SZ, BATHY_SZ, GL_RGBA, GL_UNSIGNED_BYTE, world.bathyRGBA.data());
      world.bathyDirty = false;
    }

    const Mood& mood = getMoods()[static_cast<int>(cfg.timeOfDay)];

    // Mise à jour caméra (4 vues)
    glm::vec3 target(S.x, S.y + (S.camMode == 2 ? 0.3f : 1.55f), S.z);
    if (S.mode == GameMode::Title) {
      float a = S.t * 0.14f;
      camPos = glm::vec3(S.x + std::sin(a) * 10.5f, S.y + 3.8f, S.z + std::cos(a) * 10.5f);
    } else if (S.camMode == 0) { // Poursuite
      camPos = target + glm::vec3(-std::sin(S.yaw + S.camYaw) * S.camDist, S.camHeight, -std::cos(S.yaw + S.camYaw) * S.camDist);
    } else if (S.camMode == 1) { // Rapprochée
      camPos = target + glm::vec3(-std::sin(S.yaw + S.camYaw) * 5.2f, 2.1f, -std::cos(S.yaw + S.camYaw) * 5.2f);
    } else if (S.camMode == 2) { // Foil Cam
      camPos = glm::vec3(S.x + std::cos(S.yaw) * 2.7f - std::sin(S.yaw) * 2.2f, S.y + 0.55f,
                         S.z - std::sin(S.yaw) * 2.7f - std::cos(S.yaw) * 2.2f);
    } else { // Hélico
      camPos = target + glm::vec3(-std::sin(S.yaw + S.camYaw) * 18.0f, 11.5f, -std::cos(S.yaw + S.camYaw) * 18.0f);
    }
    float waterUnderCam = world.waveH(camPos.x, camPos.z, S.t, cfg);
    S.underwater = clampf((waterUnderCam - camPos.y + 0.12f) * 2.0f, 0.0f, 1.0f);

    float aspect = static_cast<float>(fbW) / static_cast<float>(fbH);
    glm::mat4 proj = glm::perspective(glm::radians(60.0f), aspect, camNear, camFar);
    glm::mat4 view = glm::lookAt(camPos, target, glm::vec3(0, 1, 0));
    glm::mat4 vp = proj * view;

    // Caméra d'ombre solaire centrée sur le rider
    glm::vec3 shCenter(S.x, S.y, S.z);
    glm::mat4 shView = glm::lookAt(shCenter + mood.sd * 45.0f, shCenter, glm::vec3(0, 1, 0));
    glm::mat4 shProj = glm::ortho(-22.0f, 22.0f, -22.0f, 22.0f, 4.0f, 95.0f);
    glm::mat4 shadowMat = shProj * shView;

    // Mise à jour géométrie voile
    sail.update(S.sailCamb, S.sailFlut, S.sailTwist, S.t);

    // 1. Passe ombre solaire (board + rig uniquement pour performance iGPU)
    glBindFramebuffer(GL_FRAMEBUFFER, shadowRT.fbo);
    glViewport(0, 0, shadowRT.w, shadowRT.h);
    glClear(GL_DEPTH_BUFFER_BIT);
    drawRig(shadowMat, shadowMat, mood, S, cfg, glm::vec4(0, 1, 0, 1000.0f), true);

    // 2. Passe réflexion planaire (miroir autour de y = 0)
    glm::vec3 reflPos(camPos.x, -camPos.y, camPos.z);
    glm::vec3 reflTgt(target.x, -target.y, target.z);
    glm::mat4 reflView = glm::lookAt(reflPos, reflTgt, glm::vec3(0, 1, 0));
    glm::mat4 reflVP = proj * reflView;
    glBindFramebuffer(GL_FRAMEBUFFER, reflRT.fbo);
    glViewport(0, 0, reflRT.w, reflRT.h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CLIP_DISTANCE0);
    drawSky(reflView, proj, mood, S.t);
    drawTerrain(reflVP, mood, S.t, glm::vec4(0, 1, 0, 0.25f));
    drawWorldProps(reflVP, shadowMat, mood, world, S, glm::vec4(0, 1, 0, 0.25f));
    glDisable(GL_CLIP_DISTANCE0);

    // 3. Passe réfraction sous-marine
    glBindFramebuffer(GL_FRAMEBUFFER, refractRT.fbo);
    glViewport(0, 0, refractRT.w, refractRT.h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawTerrain(vp, mood, S.t, glm::vec4(0, -1, 0, 0.6f));
    drawWorldProps(vp, shadowMat, mood, world, S, glm::vec4(0, -1, 0, 0.6f));

    // 4. Passe scène principale HDR
    glBindFramebuffer(GL_FRAMEBUFFER, sceneRT.fbo);
    glViewport(0, 0, sceneRT.w, sceneRT.h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawSky(view, proj, mood, S.t);
    drawTerrain(vp, mood, S.t, glm::vec4(0, 1, 0, 1000.0f));
    drawOcean(vp, reflVP, mood, world, cfg, S);
    drawWorldProps(vp, shadowMat, mood, world, S, glm::vec4(0, 1, 0, 1000.0f));
    drawRig(vp, shadowMat, mood, S, cfg, glm::vec4(0, 1, 0, 1000.0f), false);
    drawWakeAndSpray(vp, mood, world, S);

    // 5. SSAO + flou bilatéral guidé par la profondeur
    glDisable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoRT.fbo);
    glViewport(0, 0, ssaoRT.w, ssaoRT.h);
    sSSAO.use();
    bindTex(0, sceneRT.depthTex);
    sSSAO.setInt("uDepthTex", 0);
    sSSAO.setVec2("uTexel", glm::vec2(1.0f / ssaoRT.w, 1.0f / ssaoRT.h));
    sSSAO.setFloat("uNear", camNear);
    sSSAO.setFloat("uFar", camFar);
    drawQuad();

    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurRT.fbo);
    glViewport(0, 0, ssaoBlurRT.w, ssaoBlurRT.h);
    sBiBlur.use();
    bindTex(0, ssaoRT.colorTex);
    bindTex(1, sceneRT.depthTex);
    sBiBlur.setInt("uTex", 0);
    sBiBlur.setInt("uDepthTex", 1);
    sBiBlur.setVec2("uDir", glm::vec2(1.0f / ssaoBlurRT.w, 0.0f));
    sBiBlur.setFloat("uNear", camNear);
    sBiBlur.setFloat("uFar", camFar);
    drawQuad();

    // 6. Rayons volumétriques (God rays) + flou bilatéral
    glm::vec4 sunClip = vp * glm::vec4(camPos + mood.sd * 500.0f, 1.0f);
    glm::vec2 sunUV(0.5f, 0.5f);
    float sunVis = 0.0f;
    if (sunClip.w > 0.1f) {
      sunUV = glm::vec2(sunClip.x / sunClip.w, sunClip.y / sunClip.w) * 0.5f + 0.5f;
      sunVis = (1.0f - mood.storm * 0.8f) * clampf(1.2f - glm::length(sunUV - glm::vec2(0.5f)), 0.0f, 1.0f);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, volRT.fbo);
    glViewport(0, 0, volRT.w, volRT.h);
    sVol.use();
    bindTex(0, sceneRT.depthTex);
    sVol.setInt("uDepthTex", 0);
    sVol.setVec2("uSunUV", sunUV);
    sVol.setFloat("uSunVis", sunVis);
    sVol.setVec3("uSunCol", mood.sc);
    sVol.setFloat("uVolScale", cfg.volScale);
    drawQuad();

    glBindFramebuffer(GL_FRAMEBUFFER, volBlurRT.fbo);
    glViewport(0, 0, volBlurRT.w, volBlurRT.h);
    sBiBlur.use();
    bindTex(0, volRT.colorTex);
    bindTex(1, sceneRT.depthTex);
    sBiBlur.setInt("uTex", 0);
    sBiBlur.setInt("uDepthTex", 1);
    sBiBlur.setVec2("uDir", glm::vec2(1.0f / volBlurRT.w, 1.0f / volBlurRT.h));
    sBiBlur.setFloat("uNear", camNear);
    sBiBlur.setFloat("uFar", camFar);
    drawQuad();

    // 7. Bloom HDR (extraction + blur H/V)
    glBindFramebuffer(GL_FRAMEBUFFER, bloomRT1.fbo);
    glViewport(0, 0, bloomRT1.w, bloomRT1.h);
    sBloomEx.use();
    bindTex(0, sceneRT.colorTex);
    sBloomEx.setInt("uScene", 0);
    sBloomEx.setFloat("uThresh", mood.thresh);
    drawQuad();

    glBindFramebuffer(GL_FRAMEBUFFER, bloomRT2.fbo);
    glViewport(0, 0, bloomRT2.w, bloomRT2.h);
    sBlur.use();
    bindTex(0, bloomRT1.colorTex);
    sBlur.setInt("uTex", 0);
    sBlur.setVec2("uDir", glm::vec2(1.0f / bloomRT2.w, 0.0f));
    drawQuad();

    glBindFramebuffer(GL_FRAMEBUFFER, bloomRT1.fbo);
    glViewport(0, 0, bloomRT1.w, bloomRT1.h);
    sBlur.use();
    bindTex(0, bloomRT2.colorTex);
    sBlur.setInt("uTex", 0);
    sBlur.setVec2("uDir", glm::vec2(0.0f, 1.0f / bloomRT1.h));
    drawQuad();

    // 8. Composite AgX vers l'écran
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, fbW, fbH);
    sComp.use();
    bindTex(0, sceneRT.colorTex);
    bindTex(1, bloomRT1.colorTex);
    bindTex(2, volBlurRT.colorTex);
    bindTex(3, ssaoBlurRT.colorTex);
    sComp.setInt("uScene", 0);
    sComp.setInt("uBloom", 1);
    sComp.setInt("uVol", 2);
    sComp.setInt("uSSAO", 3);
    sComp.setFloat("uBloomInt", mood.bloom);
    sComp.setFloat("uExposure", mood.ex);
    sComp.setFloat("uUnder", S.underwater);
    sComp.setFloat("uSpeed", S.speed * KTS);
    sComp.setVec3("uDeep", mood.wd);
    sComp.setVec3("uShal", mood.ws);
    drawQuad();

    glEnable(GL_DEPTH_TEST);
  }

  // ------------------------------------------------------------
  // Interface Dear ImGui (Écran titre, HUD, compas, réglages, fin)
  // ------------------------------------------------------------
  void drawUI(World& world, Config& cfg, InputState& in, State& S, WindAudio& audio) {
    ImGuiIO& io = ImGui::GetIO();
    float W = io.DisplaySize.x, H = io.DisplaySize.y;

    // Écran titre
    if (S.mode == GameMode::Title) {
      ImGui::SetNextWindowPos(ImVec2(W * 0.5f, H * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
      ImGui::SetNextWindowSize(ImVec2(520, 0), ImGuiCond_Always);
      ImGui::Begin("##Title", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
      ImGui::SetWindowFontScale(1.8f);
      ImGui::TextColored(ImVec4(0.53f, 0.92f, 1.0f, 1.0f), "WIND 3D");
      ImGui::SetWindowFontScale(1.0f);
      ImGui::TextWrapped("Portage natif C++17 / OpenGL 3.3 Core optimise pour GPU integre.");
      ImGui::Separator();

      ImGui::Text("Support :"); ImGui::SameLine();
      if (ImGui::RadioButton("Aileron (Slalom)", cfg.setup == SetupType::Fin)) cfg.setup = SetupType::Fin;
      ImGui::SameLine();
      if (ImGui::RadioButton("Foil (IQFoil)", cfg.setup == SetupType::Foil)) cfg.setup = SetupType::Foil;

      ImGui::Text("Realisme :"); ImGui::SameLine();
      if (ImGui::RadioButton("Simu Pro", cfg.simMode == SimMode::Pro)) cfg.simMode = SimMode::Pro;
      ImGui::SameLine();
      if (ImGui::RadioButton("Confort", cfg.simMode == SimMode::Comfort)) cfg.simMode = SimMode::Comfort;

      ImGui::Spacing();
      if (ImGui::Button("Course Slalom (+ Ghost)", ImVec2(240, 42))) world.startGame(GameMode::Race, S, cfg);
      ImGui::SameLine();
      if (ImGui::Button("Exploration Infinie", ImVec2(240, 42))) world.startGame(GameMode::Free, S, cfg);
      if (ImGui::Button("Reglages Vent & Meteo", ImVec2(490, 32))) in.showSettings = !in.showSettings;
      ImGui::End();
    } else {
      // HUD Vitesse (haut gauche)
      ImGui::SetNextWindowPos(ImVec2(14, 14), ImGuiCond_Always);
      ImGui::Begin("##SpeedHUD", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
      ImGui::SetWindowFontScale(2.0f);
      ImGui::Text("%.1f", S.speed * KTS);
      ImGui::SetWindowFontScale(1.0f);
      ImGui::SameLine();
      ImGui::TextColored(ImVec4(0.49f, 0.91f, 1.0f, 1.0f), "kts");
      ImGui::Text("%s  |  %s", cfg.setup == SetupType::Foil ? "FOIL" : "AILERON", cfg.simMode == SimMode::Pro ? "PRO" : "CONFORT");
      const char* stateLbl = S.wipeout ? "WATERSTART" : (S.inAir ? "EN VOL" : (S.foiling ? "VOL FOIL" : (S.planing ? "PLANING" : "DEPLACEMENT")));
      ImGui::TextColored(S.foiling ? ImVec4(0.25f, 1.0f, 0.88f, 1.0f) : ImVec4(1.0f, 0.88f, 0.42f, 1.0f), "%s", stateLbl);
      if (S.venturi) ImGui::TextColored(ImVec4(1.0f, 0.62f, 0.34f, 1.0f), "EFFET VENTURI");
      if (S.inLee)   ImGui::TextColored(ImVec4(0.75f, 0.85f, 0.95f, 1.0f), "DEVENTE ILE");
      ImGui::Separator();
      ImGui::Text("Points: %d", S.score);
      ImGui::Text("Profondeur: %.1f m", S.depth);
      ImGui::Text("Vmax: %.1f kts", S.vmaxKts);
      ImGui::Text("Record saut: %.1f m", S.bestJump);
      ImGui::ProgressBar(S.rampCharge, ImVec2(170, 10), "Tremplin");
      ImGui::End();

      // Barre Course (haut centre)
      if (S.mode == GameMode::Race) {
        ImGui::SetNextWindowPos(ImVec2(W * 0.5f, 14), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
        ImGui::Begin("##RaceHUD", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
        ImGui::Text("Portes %d/%d   |   %s   |   Record %s",
                    S.gateIdx, NUM_GATES, fmtTime(S.raceTime).c_str(),
                    S.bestRace > 0.0f ? fmtTime(S.bestRace).c_str() : "--:--.-");
        const auto& g = world.gates[std::min(S.gateIdx, NUM_GATES - 1)];
        ImGui::Text("Porte %d : %.0f m", S.gateIdx + 1, std::hypot(g.x - S.x, g.z - S.z));
        ImGui::End();
      }

      // Compas vectoriel vent (haut droite)
      ImGui::SetNextWindowPos(ImVec2(W - 14, 14), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
      ImGui::Begin("##Compass", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize);
      ImDrawList* dl = ImGui::GetWindowDrawList();
      ImVec2 c = ImGui::GetCursorScreenPos();
      float rad = 46.0f;
      ImVec2 ctr(c.x + rad + 6.0f, c.y + rad + 4.0f);
      dl->AddCircleFilled(ctr, rad, IM_COL32(6, 28, 46, 200));
      dl->AddCircle(ctr, rad, IM_COL32(130, 220, 255, 160), 32, 1.5f);
      float wRel = normA(S.wFrom - S.yaw);
      ImVec2 twEnd(ctr.x + std::sin(wRel) * (rad - 10.0f), ctr.y - std::cos(wRel) * (rad - 10.0f));
      dl->AddLine(ctr, twEnd, IM_COL32(124, 232, 255, 255), 3.0f);
      ImGui::Dummy(ImVec2(rad * 2.0f + 12.0f, rad * 2.0f + 8.0f));
      ImGui::Text("VR %.0f kts | VA %.0f kts", S.twKts, S.awKts);
      if (ImGui::SmallButton("Reglages")) in.showSettings = !in.showSettings;
      ImGui::SameLine();
      if (ImGui::SmallButton("Vue (C)")) S.camMode = (S.camMode + 1) % 4;
      ImGui::SameLine();
      if (ImGui::SmallButton("Menu")) S.mode = GameMode::Title;
      ImGui::End();

      // Incidence & écoute (bas droite)
      ImGui::SetNextWindowPos(ImVec2(W - 14, H - 14), ImGuiCond_Always, ImVec2(1.0f, 1.0f));
      ImGui::Begin("##Trim", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
      ImGui::Text("Incidence: %.0f deg  |  Ecoute: %.0f deg", S.aoaDeg, S.sheet * R2D);
      ImGui::ProgressBar(clampf(S.aoaDeg / 50.0f, 0.0f, 1.0f), ImVec2(200, 10), "");
      ImGui::TextColored(S.luffing ? ImVec4(0.8f, 0.85f, 0.9f, 1.0f) : (S.stalling ? ImVec4(1.0f, 0.55f, 0.55f, 1.0f) : ImVec4(0.52f, 0.94f, 0.67f, 1.0f)),
                         "%s  |  %s", S.luffing ? "FASEYEMENT" : (S.stalling ? "DECROCHAGE" : "OPTIMAL"),
                         cfg.autoTrim ? "AUTO" : "MANUEL");
      ImGui::End();
    }

    // Toast central temporaire
    if (S.toastT > 0.0f && !S.toastText.empty()) {
      ImGui::SetNextWindowPos(ImVec2(W * 0.5f, H * 0.22f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
      ImGui::Begin("##Toast", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs);
      ImGui::SetWindowFontScale(1.35f);
      ImGui::TextColored(ImVec4(1.0f, 0.90f, 0.50f, 1.0f), "%s", S.toastText.c_str());
      ImGui::SetWindowFontScale(1.0f);
      ImGui::End();
    }

    // Panneau réglages
    if (in.showSettings) {
      ImGui::SetNextWindowPos(ImVec2(W - 18, H * 0.5f), ImGuiCond_Once, ImVec2(1.0f, 0.5f));
      ImGui::SetNextWindowSize(ImVec2(310, 0), ImGuiCond_Once);
      if (ImGui::Begin("Simulation & Meteo", &in.showSettings)) {
        const char* moods[4] = { "Soleil", "Doree", "Grain", "Nuit" };
        int mIdx = static_cast<int>(cfg.timeOfDay);
        if (ImGui::Combo("Ambiance", &mIdx, moods, 4)) cfg.timeOfDay = static_cast<TimeOfDay>(mIdx);

        bool waveChanged = false;
        waveChanged |= ImGui::SliderFloat("Vent (kts)", &cfg.windKts, 6.0f, 38.0f, "%.0f kts");
        waveChanged |= ImGui::SliderFloat("Direction", &cfg.windDirDeg, 0.0f, 355.0f, "%.0f deg");
        ImGui::SliderFloat("Rafales", &cfg.gustIntensity, 0.0f, 1.0f, "%.2f");
        ImGui::Separator();
        waveChanged |= ImGui::SliderFloat("Houle", &cfg.swellScale, 0.0f, 2.0f, "%.2fx");
        waveChanged |= ImGui::SliderFloat("Clapot", &cfg.chopScale, 0.0f, 1.8f, "%.2fx");
        waveChanged |= ImGui::SliderFloat("Desordre", &cfg.waveChaos, 0.0f, 1.0f, "%.2f");
        waveChanged |= ImGui::SliderFloat("Cambrure", &cfg.waveSteep, 0.3f, 1.6f, "%.2fx");
        ImGui::SliderFloat("God Rays", &cfg.volScale, 0.0f, 1.8f, "%.2f");
        if (ImGui::Checkbox("Profil Ultra (sinon Equilibre)", &cfg.highQuality)) resize(fbW, fbH, cfg.highQuality);
        ImGui::Checkbox("Audio coupe", &cfg.muted);
        ImGui::Checkbox("Trim auto (T)", &cfg.autoTrim);
        if (ImGui::Button("Nouveau motif de vagues")) {
          cfg.waveSeed = (cfg.waveSeed + 17) % 997;
          world.buildWaveSpectrum(cfg.waveSeed);
          waveChanged = true;
        }
        if (waveChanged) world.syncWaveParams(cfg);
      }
      ImGui::End();
    }

    // Modal de fin de course
    if (S.mode == GameMode::Finished) {
      ImGui::SetNextWindowPos(ImVec2(W * 0.5f, H * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
      ImGui::Begin("##Finish", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize);
      ImGui::SetWindowFontScale(1.5f);
      ImGui::TextColored(ImVec4(1.0f, 0.88f, 0.40f, 1.0f), "Tour Termine !");
      ImGui::SetWindowFontScale(1.0f);
      ImGui::Text("Temps : %s", fmtTime(S.raceTime).c_str());
      ImGui::Text("Record : %s", fmtTime(S.bestRace).c_str());
      ImGui::Text("Points : %d | Vmax : %.1f kts", S.score, S.vmaxKts);
      if (ImGui::Button("Rejouer", ImVec2(120, 36))) world.startGame(GameMode::Race, S, cfg);
      ImGui::SameLine();
      if (ImGui::Button("Libre", ImVec2(120, 36))) world.startGame(GameMode::Free, S, cfg);
      ImGui::End();
    }

    // Gouttelettes d'embruns sur l'objectif
    if (S.lensSpray > 0.02f) {
      ImDrawList* bg = ImGui::GetBackgroundDrawList();
      uint32_t alpha = static_cast<uint32_t>(clampf(S.lensSpray * 90.0f, 0.0f, 95.0f));
      for (int i = 0; i < 16; ++i) {
        float px = hash2(i, 42, 3) * W;
        float py = hash2(i, 19, 9) * H;
        float r = 6.0f + hash2(i, 7, 1) * 18.0f;
        bg->AddCircleFilled(ImVec2(px, py), r, IM_COL32(225, 246, 255, alpha));
      }
    }
    (void)audio;
  }

private:
  bool highQ_ = false;
  GLShader sSky, sOcean, sTerrain, sLit, sWake, sPart, sSSAO, sBiBlur, sVol, sBloomEx, sBlur, sComp;
  RenderTarget sceneRT, refractRT, reflRT, ssaoRT, ssaoBlurRT, volRT, volBlurRT, bloomRT1, bloomRT2, shadowRT;
  GLuint fsVAO = 0, fsVBO = 0;
  GLuint skyVAO = 0, skyVBO = 0;
  GLuint oceanVAO = 0, oceanVBO = 0, oceanEBO = 0;
  GLsizei oceanIdxCount = 0;
  GLuint outerVAO = 0, outerVBO = 0, outerEBO = 0;
  GLsizei outerIdxCount = 0;
  GLuint wakeVAO = 0, wakeVBO = 0;
  GLuint partVAO = 0, partVBO = 0;
  GLuint bathyTex = 0, boardTex = 0, sailTex = 0;
  Mesh boardMesh, mastMesh, boxMesh, cylMesh, sphMesh, terrainMesh;
  DynamicSail sail;

  static void bindTex(int unit, GLuint tex) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, tex);
  }

  void drawQuad() const {
    glBindVertexArray(fsVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  }

  void createFullscreenQuad() {
    float q[8] = { -1,-1, 1,-1, -1,1, 1,1 };
    glGenVertexArrays(1, &fsVAO);
    glGenBuffers(1, &fsVBO);
    glBindVertexArray(fsVAO);
    glBindBuffer(GL_ARRAY_BUFFER, fsVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(q), q, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
  }

  void createSkyCube() {
    static const float v[] = {
      -1,1,-1,-1,-1,-1,1,-1,-1,1,-1,-1,1,1,-1,-1,1,-1,
      -1,-1,1,-1,-1,-1,-1,1,-1,-1,1,-1,-1,1,1,-1,-1,1,
      1,-1,-1,1,-1,1,1,1,1,1,1,1,1,1,-1,1,-1,-1,
      -1,-1,1,-1,1,1,1,1,1,1,1,1,1,-1,1,-1,-1,1,
      -1,1,-1,1,1,-1,1,1,1,1,1,1,-1,1,1,-1,1,-1,
      -1,-1,-1,-1,-1,1,1,-1,-1,1,-1,-1,-1,-1,1,1,-1,1
    };
    glGenVertexArrays(1, &skyVAO);
    glGenBuffers(1, &skyVBO);
    glBindVertexArray(skyVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
  }

  void buildGrid(int N, float span, GLuint& vao, GLuint& vbo, GLuint& ebo, GLsizei& count) {
    std::vector<float> verts;
    std::vector<uint32_t> idx;
    for (int z = 0; z <= N; ++z) {
      for (int x = 0; x <= N; ++x) {
        verts.push_back((static_cast<float>(x) / N - 0.5f) * span);
        verts.push_back((static_cast<float>(z) / N - 0.5f) * span);
      }
    }
    int rw = N + 1;
    for (int z = 0; z < N; ++z) {
      for (int x = 0; x < N; ++x) {
        uint32_t a = z * rw + x, b = a + 1, c = a + rw, d = c + 1;
        idx.insert(idx.end(), { a, c, b, b, c, d });
      }
    }
    count = static_cast<GLsizei>(idx.size());
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(uint32_t), idx.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
  }

  void createOceanGrids() {
    buildGrid(110, 240.0f, oceanVAO, oceanVBO, oceanEBO, oceanIdxCount);
    buildGrid(56, 2800.0f, outerVAO, outerVBO, outerEBO, outerIdxCount);
  }

  void createDynamicBuffers() {
    glGenVertexArrays(1, &wakeVAO);
    glGenBuffers(1, &wakeVBO);
    glBindVertexArray(wakeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, wakeVBO);
    glBufferData(GL_ARRAY_BUFFER, MAX_WAKE * 6 * 7 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 7 * sizeof(float), reinterpret_cast<void*>(5 * sizeof(float)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, 7 * sizeof(float), reinterpret_cast<void*>(6 * sizeof(float)));

    glGenVertexArrays(1, &partVAO);
    glGenBuffers(1, &partVBO);
    glBindVertexArray(partVAO);
    glBindBuffer(GL_ARRAY_BUFFER, partVBO);
    glBufferData(GL_ARRAY_BUFFER, MAX_PART * 5 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void*>(4 * sizeof(float)));
  }

  void drawSky(const glm::mat4& view, const glm::mat4& proj, const Mood& m, float t) const {
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    sSky.use();
    glm::mat4 rot = glm::mat4(glm::mat3(view));
    sSky.setMat4("uViewRot", rot);
    sSky.setMat4("uProj", proj);
    sSky.setVec3("uSunDir", m.sd);
    sSky.setVec3("uSunCol", m.sc);
    sSky.setVec3("uSkyTop", m.st);
    sSky.setVec3("uSkyMid", m.sm);
    sSky.setVec3("uSkyHor", m.sh);
    sSky.setVec3("uCloudLit", m.cl);
    sSky.setVec3("uCloudShd", m.cs);
    sSky.setFloat("uTime", t);
    sSky.setFloat("uNight", m.night);
    sSky.setFloat("uStorm", m.storm);
    sSky.setFloat("uCloudCov", m.cloudCov);
    glBindVertexArray(skyVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
  }

  void drawTerrain(const glm::mat4& vp, const Mood& m, float t, const glm::vec4& clipPlane) const {
    if (!terrainMesh.indexCount) return;
    sTerrain.use();
    sTerrain.setMat4("uModel", glm::mat4(1.0f));
    sTerrain.setMat4("uViewProj", vp);
    sTerrain.setVec4("uClipPlane", clipPlane);
    sTerrain.setVec3("uCamPos", camPos);
    sTerrain.setVec3("uSunDir", m.sd);
    sTerrain.setVec3("uSunCol", m.sc * m.si);
    sTerrain.setVec3("uAmbSky", m.hs * m.hi);
    sTerrain.setVec3("uAmbGnd", m.hg * m.hi);
    sTerrain.setVec3("uFogCol", m.fg);
    sTerrain.setFloat("uFogDens", m.fd);
    sTerrain.setFloat("uTime", t);
    sTerrain.setFloat("uNight", m.night);
    sTerrain.setVec3("uDeep", m.wd);
    sTerrain.setVec3("uShal", m.ws);
    terrainMesh.draw();
  }

  void drawOcean(const glm::mat4& vp, const glm::mat4& reflVP, const Mood& m, const World& world, const Config& cfg, const State& S) const {
    sOcean.use();
    sOcean.setMat4("uViewProj", vp);
    sOcean.setMat4("uReflVP", reflVP);
    sOcean.setFloat("uTime", S.t);
    sOcean.setInt("uNumW", NUM_W);
    for (int i = 0; i < NUM_W; ++i) {
      const auto& w = world.waves[i];
      char b[32];
      std::snprintf(b, sizeof(b), "uWaveDirAmp[%d]", i); sOcean.setVec4(b, glm::vec4(w.dx, w.dz, w.amp, w.k));
      std::snprintf(b, sizeof(b), "uWaveParams[%d]", i); sOcean.setVec4(b, glm::vec4(w.spd, w.lean, w.kp, world.wavePh[i]));
      std::snprintf(b, sizeof(b), "uWaveMisc[%d]", i);   sOcean.setVec4(b, glm::vec4(w.nrm, w.avg, w.q, static_cast<float>(w.ch)));
    }
    for (int i = 0; i < 3; ++i) {
      char b[32];
      std::snprintf(b, sizeof(b), "uEnv[%d]", i); sOcean.setVec4(b, glm::vec4(world.env[i].dx, world.env[i].dz, world.env[i].k, world.env[i].spd));
      std::snprintf(b, sizeof(b), "uEnvPh[%d]", i); sOcean.setFloat(b, world.envPh[i]);
    }
    for (int i = 0; i < 2; ++i) {
      char b[32];
      std::snprintf(b, sizeof(b), "uWarp[%d]", i); sOcean.setVec4(b, glm::vec4(world.warp[i].dx, world.warp[i].dz, world.warp[i].k, world.warp[i].amp));
      std::snprintf(b, sizeof(b), "uWarpSpdPh[%d]", i); sOcean.setVec2(b, glm::vec2(world.warp[i].spd, world.warpPh[i]));
    }
    for (int i = 0; i < CARVE_N; ++i) {
      char b[32];
      std::snprintf(b, sizeof(b), "uCarve[%d]", i); sOcean.setVec4(b, world.carveU[i]);
    }

    sOcean.setFloat("uSwellScale", cfg.swellScale);
    sOcean.setFloat("uChopScale", cfg.chopScale);
    sOcean.setFloat("uWaveChaos", cfg.waveChaos);
    sOcean.setFloat("uWaveGroup", cfg.waveGroup);
    sOcean.setVec2("uBathyCtr", glm::vec2(world.bathyCX, world.bathyCZ));
    sOcean.setFloat("uBathySpan", BATHY_SPAN);
    sOcean.setVec3("uCamPos", camPos);
    sOcean.setVec3("uSunDir", m.sd);
    sOcean.setVec3("uSunCol", m.sc * m.si);
    sOcean.setVec3("uSkyTop", m.st);
    sOcean.setVec3("uSkyHor", m.sh);
    sOcean.setVec3("uDeep", m.wd);
    sOcean.setVec3("uShal", m.ws);
    sOcean.setVec3("uSSS", m.ss);
    sOcean.setVec3("uFogCol", m.fg);
    sOcean.setFloat("uFogDens", m.fd);
    sOcean.setFloat("uNight", m.night);
    sOcean.setFloat("uStorm", m.storm);
    sOcean.setFloat("uUnder", S.underwater);
    sOcean.setFloat("uHasRefr", 1.0f);
    sOcean.setFloat("uHasRefl", 1.0f);
    sOcean.setVec2("uScreenSz", glm::vec2(static_cast<float>(fbW), static_cast<float>(fbH)));
    sOcean.setFloat("uHasSailSh", 1.0f);
    sOcean.setVec3("uSailSh0", glm::vec3(S.x, S.y + 0.3f, S.z));
    sOcean.setVec3("uSailSh1", glm::vec3(S.x, S.y + 4.5f, S.z));
    sOcean.setVec3("uSailSh2", glm::vec3(S.x - std::sin(S.yaw) * 2.1f, S.y + 1.4f, S.z - std::cos(S.yaw) * 2.1f));

    bindTex(0, bathyTex);      sOcean.setInt("uBathy", 0);
    bindTex(1, refractRT.colorTex); sOcean.setInt("uRefrTex", 1);
    bindTex(2, reflRT.colorTex);    sOcean.setInt("uReflTex", 2);

    // Grille détaillée proche (centrée sur le joueur)
    sOcean.setVec2("uCenter", glm::vec2(std::floor(S.x / 2.0f) * 2.0f, std::floor(S.z / 2.0f) * 2.0f));
    sOcean.setFloat("uOuter", 0.0f);
    glBindVertexArray(oceanVAO);
    glDrawElements(GL_TRIANGLES, oceanIdxCount, GL_UNSIGNED_INT, nullptr);

    // Couronne lointaine
    sOcean.setVec2("uCenter", glm::vec2(std::floor(S.x / 40.0f) * 40.0f, std::floor(S.z / 40.0f) * 40.0f));
    sOcean.setFloat("uOuter", 1.0f);
    glBindVertexArray(outerVAO);
    glDrawElements(GL_TRIANGLES, outerIdxCount, GL_UNSIGNED_INT, nullptr);
  }

  void bindLit(const glm::mat4& model, const glm::mat4& vp, const glm::mat4& shMat, const Mood& m,
               const glm::vec3& col, float rough, float metal, float alpha, bool useTex, GLuint tex,
               float translucency, const glm::vec3& emissive, const glm::vec4& clipPlane) const {
    sLit.use();
    sLit.setMat4("uModel", model);
    sLit.setMat4("uViewProj", vp);
    sLit.setMat4("uShadowMat", shMat);
    sLit.setVec4("uClipPlane", clipPlane);
    sLit.setVec3("uColor", col);
    sLit.setVec3("uEmissive", emissive);
    sLit.setFloat("uRough", rough);
    sLit.setFloat("uMetal", metal);
    sLit.setFloat("uAlpha", alpha);
    sLit.setFloat("uUseTex", useTex ? 1.0f : 0.0f);
    sLit.setFloat("uTranslucency", translucency);
    sLit.setFloat("uWetLine", 1.0f);
    sLit.setVec3("uCamPos", camPos);
    sLit.setVec3("uSunDir", m.sd);
    sLit.setVec3("uSunCol", m.sc * m.si);
    sLit.setVec3("uAmbSky", m.hs * m.hi);
    sLit.setVec3("uAmbGnd", m.hg * m.hi);
    sLit.setVec3("uFogCol", m.fg);
    sLit.setFloat("uFogDens", m.fd);
    sLit.setFloat("uNight", m.night);
    sLit.setFloat("uHasShadow", 1.0f);
    bindTex(1, shadowRT.depthTex);
    sLit.setInt("uShadowTex", 1);
    if (useTex) { bindTex(0, tex); sLit.setInt("uAlbedoTex", 0); }
  }

  void drawRig(const glm::mat4& vp, const glm::mat4& shMat, const Mood& m, const State& S,
               const Config& cfg, const glm::vec4& clipPlane, bool shadowPass) const {
    glm::mat4 root = glm::translate(glm::mat4(1.0f), glm::vec3(S.x, S.y, S.z));
    root = glm::rotate(root, S.yaw, glm::vec3(0, 1, 0));
    root = glm::rotate(root, S.pitch, glm::vec3(1, 0, 0));
    root = glm::rotate(root, S.heel, glm::vec3(0, 0, 1));

    // Planche
    bindLit(root, vp, shMat, m, glm::vec3(1.0f), 0.22f, 0.12f, 1.0f, true, boardTex, 0.0f, glm::vec3(0.0f), clipPlane);
    boardMesh.draw();

    // Foil ou aileron
    if (cfg.setup == SetupType::Foil) {
      glm::mat4 fm = glm::translate(root, glm::vec3(0, -FOIL_MST * 0.5f, 0.98f));
      fm = glm::scale(fm, glm::vec3(0.03f, FOIL_MST, 0.12f));
      bindLit(fm, vp, shMat, m, hexLin(0x161b24), 0.35f, 0.45f, 1.0f, false, 0, 0.0f, glm::vec3(0.0f), clipPlane);
      boxMesh.draw();

      glm::mat4 wing = glm::translate(root, glm::vec3(0, -FOIL_MST, 0.48f));
      wing = glm::scale(wing, glm::vec3(0.96f, 0.025f, 0.16f));
      bindLit(wing, vp, shMat, m, hexLin(0xff5a26), 0.32f, 0.25f, 1.0f, false, 0, 0.0f, glm::vec3(0.0f), clipPlane);
      boxMesh.draw();
    } else {
      glm::mat4 fin = glm::translate(root, glm::vec3(0, -0.24f, 1.22f));
      fin = glm::scale(fin, glm::vec3(0.02f, 0.48f, 0.18f));
      bindLit(fin, vp, shMat, m, hexLin(0x121720), 0.3f, 0.35f, 1.0f, false, 0, 0.0f, glm::vec3(0.0f), clipPlane);
      boxMesh.draw();
    }

    // Gréement & voile dynamique
    glm::mat4 rig = glm::translate(root, glm::vec3(0, 0.11f, -0.26f));
    rig = glm::rotate(rig, -S.sheet * S.tack, glm::vec3(0, 1, 0));

    bindLit(rig, vp, shMat, m, hexLin(0x141820), 0.35f, 0.4f, 1.0f, false, 0, 0.0f, glm::vec3(0.0f), clipPlane);
    mastMesh.draw();

    if (!shadowPass) glDisable(GL_CULL_FACE);
    bindLit(rig, vp, shMat, m, glm::vec3(1.0f), 0.18f, 0.05f, 0.96f, true, sailTex, 1.0f, glm::vec3(0.0f), clipPlane);
    sail.mesh.draw();
    if (!shadowPass) glEnable(GL_CULL_FACE);

    // Rider simplifié (combinaison + harnais + casque)
    glm::mat4 rd = glm::translate(root, glm::vec3(-S.tack * 0.48f, 0.96f, 0.12f));
    rd = glm::rotate(rd, -S.tack * 0.25f, glm::vec3(0, 0, 1));
    glm::mat4 torso = glm::scale(rd, glm::vec3(0.32f, 0.62f, 0.22f));
    bindLit(torso, vp, shMat, m, hexLin(0xe84a1e), 0.45f, 0.05f, 1.0f, false, 0, 0.0f, glm::vec3(0.0f), clipPlane);
    boxMesh.draw();
    glm::mat4 head = glm::scale(glm::translate(rd, glm::vec3(0, 0.48f, 0)), glm::vec3(0.14f));
    bindLit(head, vp, shMat, m, hexLin(0xf2c8a2), 0.55f, 0.0f, 1.0f, false, 0, 0.0f, glm::vec3(0.0f), clipPlane);
    sphMesh.draw();
  }

  void drawWorldProps(const glm::mat4& vp, const glm::mat4& shMat, const Mood& m, const World& world, const State& S, const glm::vec4& clipPlane) const {
    // Bouées des portes slalom
    for (int i = 0; i < NUM_GATES; ++i) {
      const auto& g = world.gates[i];
      bool next = (S.mode == GameMode::Race && i == S.gateIdx);
      glm::vec3 col = next ? hexLin(0xffe042) : hexLin(0xff5a26);
      glm::vec3 em  = next ? col * 1.4f : glm::vec3(0.0f);
      glm::mat4 bm = glm::translate(glm::mat4(1.0f), glm::vec3(g.x, 1.25f + std::sin(S.t * 2.2f + i) * 0.22f, g.z));
      bm = glm::scale(bm, glm::vec3(0.75f, 2.8f, 0.75f));
      bindLit(bm, vp, shMat, m, col, 0.4f, 0.1f, 1.0f, false, 0, 0.0f, em, clipPlane);
      cylMesh.draw();
    }

    // Phare sur le premier massif
    if (!world.heroMassifs.empty()) {
      const auto& hm = world.heroMassifs[0];
      float lx = hm.wx - world.worldOX, lz = hm.wz - world.worldOZ;
      float ly = world.terrainH(hm.wx, hm.wz);
      glm::mat4 tw = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(lx, ly + 10.0f, lz)), glm::vec3(2.8f, 20.0f, 2.8f));
      bindLit(tw, vp, shMat, m, hexLin(0xf4f7fb), 0.55f, 0.0f, 1.0f, false, 0, 0.0f, glm::vec3(0.0f), clipPlane);
      cylMesh.draw();
      glm::mat4 lamp = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(lx, ly + 21.0f, lz)), glm::vec3(1.8f));
      bindLit(lamp, vp, shMat, m, glm::vec3(1.0f), 0.2f, 0.0f, 1.0f, false, 0, 0.0f, glm::vec3(4.5f, 4.0f, 2.1f), clipPlane);
      sphMesh.draw();
    }

    // Ghost en mode course
    if (S.mode == GameMode::Race && world.ghostBest.size() > 2) {
      size_t idx = 0;
      while (idx + 1 < world.ghostBest.size() && world.ghostBest[idx + 1].t < S.raceTime) idx++;
      const auto& gs = world.ghostBest[idx];
      glm::mat4 gm = glm::translate(glm::mat4(1.0f), glm::vec3(gs.x - world.worldOX, gs.y + 1.8f, gs.z - world.worldOZ));
      gm = glm::rotate(gm, gs.yaw, glm::vec3(0, 1, 0));
      gm = glm::scale(gm, glm::vec3(0.4f, 3.6f, 1.6f));
      bindLit(gm, vp, shMat, m, hexLin(0x43fff2), 0.2f, 0.0f, 0.35f, false, 0, 0.5f, hexLin(0x43fff2) * 0.6f, clipPlane);
      boxMesh.draw();
    }
  }

  void drawWakeAndSpray(const glm::mat4& vp, const Mood& m, const World& world, const State& S) const {
    // Ruban de sillage
    if (world.wake.size() >= 2) {
      std::vector<float> buf;
      buf.reserve(world.wake.size() * 6 * 7);
      for (size_t i = 0; i + 1 < world.wake.size(); ++i) {
        const auto& a = world.wake[i];
        const auto& b = world.wake[i + 1];
        float wa = a.width * (1.0f + a.age * 0.45f);
        float wb = b.width * (1.0f + b.age * 0.45f);
        float ya = 0.06f, yb = 0.06f;
        float v0 = static_cast<float>(i) * 0.25f, v1 = static_cast<float>(i + 1) * 0.25f;
        float p0[7] = { a.x - a.nx * wa, ya, a.z - a.nz * wa, 0.0f, v0, a.alpha, a.foil };
        float p1[7] = { a.x + a.nx * wa, ya, a.z + a.nz * wa, 1.0f, v0, a.alpha, a.foil };
        float p2[7] = { b.x - b.nx * wb, yb, b.z - b.nz * wb, 0.0f, v1, b.alpha, b.foil };
        float p3[7] = { b.x + b.nx * wb, yb, b.z + b.nz * wb, 1.0f, v1, b.alpha, b.foil };
        buf.insert(buf.end(), p0, p0 + 7); buf.insert(buf.end(), p1, p1 + 7); buf.insert(buf.end(), p2, p2 + 7);
        buf.insert(buf.end(), p1, p1 + 7); buf.insert(buf.end(), p3, p3 + 7); buf.insert(buf.end(), p2, p2 + 7);
      }
      glDepthMask(GL_FALSE);
      glDisable(GL_CULL_FACE);
      glBindBuffer(GL_ARRAY_BUFFER, wakeVBO);
      glBufferSubData(GL_ARRAY_BUFFER, 0, buf.size() * sizeof(float), buf.data());
      sWake.use();
      sWake.setMat4("uViewProj", vp);
      sWake.setFloat("uTime", S.t);
      sWake.setFloat("uNight", m.night);
      sWake.setVec3("uFoam", glm::vec3(0.92f, 0.98f, 1.0f));
      sWake.setVec3("uSSS", m.ss);
      glBindVertexArray(wakeVAO);
      glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(buf.size() / 7));
      glEnable(GL_CULL_FACE);
      glDepthMask(GL_TRUE);
    }

    // Particules d'embruns
    std::vector<float> pbuf;
    pbuf.reserve(MAX_PART * 5);
    int nAlive = 0;
    for (const auto& p : world.particles) {
      if (!p.alive) continue;
      float fade = 1.0f - (p.life / p.maxLife);
      pbuf.push_back(p.x); pbuf.push_back(p.y); pbuf.push_back(p.z);
      pbuf.push_back(p.size); pbuf.push_back(p.alpha * fade);
      nAlive++;
    }
    if (nAlive > 0) {
      glDepthMask(GL_FALSE);
      glBindBuffer(GL_ARRAY_BUFFER, partVBO);
      glBufferSubData(GL_ARRAY_BUFFER, 0, pbuf.size() * sizeof(float), pbuf.data());
      sPart.use();
      sPart.setMat4("uViewProj", vp);
      sPart.setVec3("uCamPos", camPos);
      sPart.setFloat("uScale", static_cast<float>(fbH) * 0.6f);
      sPart.setVec3("uSunCol", m.sc);
      sPart.setFloat("uNight", m.night);
      glBindVertexArray(partVAO);
      glDrawArrays(GL_POINTS, 0, nAlive);
      glDepthMask(GL_TRUE);
    }
  }
};

} // namespace w3d

#include <cstdio>
#include <cstdlib>
#include <ctime>

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#ifdef __APPLE__
  #define GL_SILENCE_DEPRECATION
#endif
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "gl_min.hpp"
#include "core.hpp"
#include "audio.hpp"
#include "world.hpp"
#include "renderer.hpp"

struct AppCtx {
  w3d::Config     cfg;
  w3d::InputState in;
  w3d::State      state;
  w3d::World      world;
  w3d::WindAudio  audio;
  w3d::Renderer   renderer;
};

static void onKey(GLFWwindow* win, int key, int, int action, int) {
  auto* ctx = static_cast<AppCtx*>(glfwGetWindowUserPointer(win));
  if (!ctx) return;
  bool down = (action == GLFW_PRESS || action == GLFW_REPEAT);
  bool pressed = (action == GLFW_PRESS);

  if (pressed && key == GLFW_KEY_ESCAPE) {
    if (ctx->in.showSettings) ctx->in.showSettings = false;
    else ctx->state.mode = (ctx->state.mode == w3d::GameMode::Title) ? w3d::GameMode::Free : w3d::GameMode::Title;
  }

  // Z/W/Flèche haut : border la voile / frontloop
  if (key == GLFW_KEY_W || key == GLFW_KEY_Z || key == GLFW_KEY_UP)    ctx->in.sheetIn  = down;
  // S/Flèche bas : choquer / backloop
  if (key == GLFW_KEY_S || key == GLFW_KEY_DOWN)                       ctx->in.sheetOut = down;
  // Q/A/Flèche gauche & D/Flèche droite : carve / direction
  if (key == GLFW_KEY_A || key == GLFW_KEY_Q || key == GLFW_KEY_LEFT)  ctx->in.left     = down;
  if (key == GLFW_KEY_D || key == GLFW_KEY_RIGHT)                      ctx->in.right    = down;

  if (!pressed) return;
  if (key == GLFW_KEY_SPACE) ctx->in.jumpBuf = 0.16f;
  if (key == GLFW_KEY_C)     ctx->state.camMode = (ctx->state.camMode + 1) % 4;
  if (key == GLFW_KEY_R && ctx->state.mode != w3d::GameMode::Title)
    ctx->world.startGame(ctx->state.mode == w3d::GameMode::Finished ? w3d::GameMode::Race : ctx->state.mode, ctx->state, ctx->cfg);
  if (key == GLFW_KEY_T) {
    ctx->cfg.autoTrim = !ctx->cfg.autoTrim;
    ctx->state.showToast(ctx->cfg.autoTrim ? "TRIM AUTO" : "TRIM MANUEL", 1.1f);
  }
  if (key == GLFW_KEY_V) ctx->world.triggerManeuver(ctx->state, ctx->audio);
  if (key == GLFW_KEY_F) {
    ctx->cfg.setup = (ctx->cfg.setup == w3d::SetupType::Fin) ? w3d::SetupType::Foil : w3d::SetupType::Fin;
    ctx->state.showToast(ctx->cfg.setup == w3d::SetupType::Foil ? "HYDROFOIL IQFOIL" : "AILERON SLALOM", 1.3f);
  }
  if (key == GLFW_KEY_M) {
    ctx->cfg.simMode = (ctx->cfg.simMode == w3d::SimMode::Pro) ? w3d::SimMode::Comfort : w3d::SimMode::Pro;
    ctx->state.showToast(ctx->cfg.simMode == w3d::SimMode::Pro ? "MODE SIMU PRO" : "MODE CONFORT", 1.3f);
  }
  if (key == GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT || key == GLFW_KEY_P)
    ctx->world.triggerPump(ctx->state, ctx->cfg, ctx->audio);
}

static void onScroll(GLFWwindow* win, double, double yoff) {
  auto* ctx = static_cast<AppCtx*>(glfwGetWindowUserPointer(win));
  if (!ctx) return;
  ctx->state.camDist = w3d::clampf(ctx->state.camDist - static_cast<float>(yoff) * 0.65f, 4.2f, 24.0f);
}

static void onFramebufferSize(GLFWwindow* win, int w, int h) {
  auto* ctx = static_cast<AppCtx*>(glfwGetWindowUserPointer(win));
  if (!ctx || w <= 0 || h <= 0) return;
  ctx->renderer.resize(w, h, ctx->cfg.highQuality);
}

int main() {
  std::srand(static_cast<unsigned int>(std::time(nullptr)));

  if (!glfwInit()) {
    std::fprintf(stderr, "Impossible d'initialiser GLFW.\n");
    return 1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

  GLFWwindow* win = glfwCreateWindow(1280, 720, "WIND 3D — C++17 / OpenGL 3.3 Core", nullptr, nullptr);
  if (!win) {
    std::fprintf(stderr, "Impossible de creer la fenetre OpenGL 3.3 Core.\n");
    glfwTerminate();
    return 1;
  }

  glfwMakeContextCurrent(win);
  glfwSwapInterval(1);

  if (!wglLoadGL()) {
    std::fprintf(stderr, "Echec du chargement OpenGL 3.3 Core.\n");
    glfwDestroyWindow(win);
    glfwTerminate();
    return 1;
  }

  // Initialisation Dear ImGui
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::StyleColorsDark();
  ImGui::GetStyle().WindowRounding = 10.0f;
  ImGui::GetStyle().FrameRounding  = 6.0f;
  ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = ImVec4(0.03f, 0.11f, 0.19f, 0.72f);
  ImGui_ImplGlfw_InitForOpenGL(win, true);
  ImGui_ImplOpenGL3_Init("#version 330 core");

  AppCtx ctx;
  glfwSetWindowUserPointer(win, &ctx);
  glfwSetKeyCallback(win, onKey);
  glfwSetScrollCallback(win, onScroll);
  glfwSetFramebufferSizeCallback(win, onFramebufferSize);

  ctx.audio.init();
  ctx.world.init(ctx.cfg, ctx.state);

  int fbW = 1280, fbH = 720;
  glfwGetFramebufferSize(win, &fbW, &fbH);
  ctx.renderer.init(fbW, fbH, ctx.world);

  double lastTime = glfwGetTime();
  while (!glfwWindowShouldClose(win)) {
    glfwPollEvents();

    double now = glfwGetTime();
    float dt = static_cast<float>(now - lastTime);
    lastTime = now;

    ctx.world.step(dt, ctx.cfg, ctx.in, ctx.state, ctx.audio);
    ctx.renderer.render(ctx.world, ctx.cfg, ctx.state);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ctx.renderer.drawUI(ctx.world, ctx.cfg, ctx.in, ctx.state, ctx.audio);
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(win);
  }

  ctx.renderer.shutdown();
  ctx.audio.shutdown();
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  glfwDestroyWindow(win);
  glfwTerminate();
  return 0;
}
