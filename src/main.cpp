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
