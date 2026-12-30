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
