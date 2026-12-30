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
