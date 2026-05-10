#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Shader.h"
#include "Camera.h"
#include "Model.h"

// =============================================================================
// ANCHOR KOORDINAT
//   AZ  = pusat Z scene
//   AY  = Y dasar meja
//   TS  = Y permukaan meja (table surface) — acuan Y semua objek
//
// Kamera start : (0.0, 0.8, 2.0) → menghadap meja di Z=-4, sedikit ke bawah
// =============================================================================
static constexpr float AZ = -4.0f;
static constexpr float AY = -1.0f;
static constexpr float TS  = AY + 0.06f;   // ≈ -0.94

// =============================================================================
// SKALA OBJEK
//
// garnek.obj  BBox H_raw=101.456  → scale=0.003745 → H_scene≈0.38 (panci sedang)
// Bowl.obj    BBox H_raw=  2.071  → scale=0.106229 → H_scene≈0.22 (mangkuk)
// spoon.obj   BBox L_raw=  7.977  → scale=0.035105 → L_scene≈0.28 (sendok)
// Gas_Stove   : dikalibrasi ~setinggi panci = 0.040
// kitchen     : backdrop jauh, skala besar
// =============================================================================
inline glm::vec3 scaleKitchen  = { 0.10f,     0.10f,     0.10f    };
inline glm::vec3 scaleKompor   = { 0.040f,    0.040f,    0.040f   };
inline glm::vec3 scalePanci    = { 0.003745f, 0.003745f, 0.003745f};
// Mangkuk diperbesar agar mie jadi / bumbu proporsional; kompensasi alas × faktor sama
inline constexpr float SCALE_MANGKUK_MUL = 1.75f;
inline glm::vec3 scaleMangkuk =
    glm::vec3(0.106229f * SCALE_MANGKUK_MUL);
inline glm::vec3 scaleSendok   = { 0.035105f, 0.035105f, 0.035105f};

// Render mesh panci: lewati N mesh pertama (0=yg tertutup; bila masih dua panci coba N=2).
inline constexpr int PANCI_SKIP_FIRST_N              = 1;
inline constexpr int PANCI_ONLY_OPEN_MESH_IDX        = -1;
// Perbesar sedikit agar proporsional dengan mangkok/kompor
inline constexpr float PANCI_UNIFORM_SCALE_MUL      = 1.28f;

// =============================================================================
// POSISI OBJEK
// =============================================================================
inline glm::vec3 posKitchen    = {  0.0f,  AY - 0.2f,  AZ - 5.0f };

// --- Satu rantai koordinat: kompor → panci (garnek bbox) → efek masak sama XZ ---
inline constexpr float KompX       = -0.50f;
inline constexpr float KompZ       = AZ;
inline glm::vec3       posKompor   = { KompX, TS, KompZ };

// Offset dari origin mesh garnek (−306,−15…) ke tungku; sama untuk model + api + air
inline constexpr float POT_X       = KompX + 0.0575f;
inline constexpr float POT_Z       = KompZ + 0.0575f;

// Turunkan alas panci ke slab (kurangi Y bila pancake melayang)
inline glm::vec3 posPanci = { POT_X, TS + 0.19f, POT_Z };

inline glm::vec3 posPanciCook = { POT_X, TS + 0.19f, POT_Z };
inline glm::vec3 posPanciRest = { KompX - 1.15f, TS + 0.19f, POT_Z };

inline glm::vec3 posBungkus = { KompX + 1.15f, TS + 0.015f, KompZ };

inline constexpr float LayoutBowlDX = 0.26f;
inline constexpr float LayoutBowlDZ = 0.03f;

inline glm::vec3 posMangkuk = {
    posBungkus.x + 0.38f,
    TS + 0.26f,
    posBungkus.z
};

// Mangkuk biasanya sudah berdiri; rotasi besar (-88° dll.) membuat miring/upside-down
inline constexpr float MangkukRXdeg = 0.f;
inline constexpr float MangkukRYdeg = 0.f;
inline constexpr float MangkukRZdeg = 0.f;

// Sendok di permukaan meja, sisi kanan-depan mangkok (referensi: mendatar)
inline glm::vec3 posSendokRest = {
    posMangkuk.x + 0.10f,
    TS + 0.018f,
    posMangkuk.z - 0.06f,
};

// =============================================================================
// TARGET ANIMASI
// =============================================================================
inline constexpr float PotWaterYOffset  = 0.21f - 0.19f;
inline constexpr float PotInsideYOffset = 0.125f - 0.19f;
inline glm::vec3 potWater  = { posPanci.x, posPanci.y + PotWaterYOffset,  posPanci.z };
inline glm::vec3 potInside = { posPanci.x, posPanci.y + PotInsideYOffset, posPanci.z };

inline constexpr float PotFireY = TS + 0.07f;
inline constexpr float FireOffsetX = 0.02f;
inline constexpr float FireOffsetZ = 0.00f;
inline constexpr float FireScaleX  = 0.012f;
inline constexpr float FireScaleY  = 0.018f;

// Tinggi bibir mangkuk relatif alas (ikut skala mangkuk)
inline constexpr float MangkukRimYOffset = 0.15f * SCALE_MANGKUK_MUL;

inline glm::vec3 bowlAbove  = {
    posMangkuk.x,
    posMangkuk.y + MangkukRimYOffset + 0.12f,
    posMangkuk.z,
};
inline glm::vec3 bowlInside = {
    posMangkuk.x,
    posMangkuk.y + MangkukRimYOffset * 0.42f + 0.04f,
    posMangkuk.z,
};

// =============================================================================
// STATE MEMASAK
// =============================================================================
struct CookState {
    int  step = 0;
    bool k1=false, k2=false, k3=false, k4=false,
         k5=false, k6=false, k7=false;

    // Mie kering di meja: depan mangkok, satu bidang Z dengan setup dapur
    float mX = posMangkuk.x - 0.10f,
          mY = TS + 0.045f,
          mZ = posMangkuk.z - 0.14f,
          mScale = 1.f;
    bool  mieInPot   = false;
    bool  mieInBowl  = false;
    bool  mieArrived = false;
    bool  mieLifted  = false;
    bool  potArrived = false;

    float b1X = posMangkuk.x - 0.06f,
          b1Y = TS + 0.055f,
          b1Z = posMangkuk.z + 0.06f;
    float b2X = posMangkuk.x + 0.08f,
          b2Y = TS + 0.055f,
          b2Z = posMangkuk.z + 0.02f;
    bool  bumbuGone  = false;
    float bumbuPartY = 0.f;

    // ── SENDOK ────────────────────────────────────────────────────────────────
    // Fase animasi step 7:
    //   0. Istirahat di posSendokRest
    //   1. Terbang ke mangkuk (spoonInBowl = false → true)
    //   2. Berputar 720° (spoonAngle 0→720)
    //   3. Kembali ke tempat semula (spoonReturning = true)
    //   4. Selesai (spoonDone = true)
    float spX = posSendokRest.x,
          spY = posSendokRest.y,
          spZ = posSendokRest.z;
    bool  spoonInBowl    = false;
    bool  spoonReturning = false;
    bool  spoonDone      = false;
    float spoonAngle     = 0.f;

    // Efek api & pencahayaan
    bool      renderFire = false;
    glm::vec3 fireTint   = { 1.f, 1.f, 1.f };

    const float SPD = 1.4f;
};

// =============================================================================
// HELPER ANIMASI
// =============================================================================
inline bool mvTo(float& v, float t, float spd, float dt) {
    float d = t - v, s = spd * dt;
    if (fabsf(d) <= s) { v = t; return true; }
    v += (d > 0 ? s : -s);
    return false;
}
inline void clampTo(float& v, float t, float thr = 0.02f) {
    if (fabsf(v - t) < thr) v = t;
}

// =============================================================================
// DEKLARASI FUNGSI RENDER PRIMITIF
// =============================================================================
extern GLuint gCubeVAO, gQuadVAO;
void   initPrimitives();
void   destroyPrimitives();
GLuint loadTex(const char* path);
void   drawCube(Shader&, const glm::mat4&, const glm::vec3&, bool, GLuint);
void   drawQuad(Shader&, const glm::mat4&, const glm::vec3&, bool, GLuint);

// Render model dengan tekstur Assimp (.mtl)
inline void drawModel(Shader& sh, const Model& m, const glm::mat4& M) {
    sh.setMat4("uModel", M);
    sh.setBool("uUseAssimpTexture", true);
    sh.setBool("uUseTexture", false);
    sh.setVec3("uObjectColor", 0.9f, 0.9f, 0.9f);
    m.draw(sh);
}

// Render model dengan tekstur manual (override .mtl)
inline void drawModelManual(Shader& sh, const Model& m, const glm::mat4& M, GLuint tex) {
    sh.setMat4("uModel", M);
    sh.setBool("uUseAssimpTexture", false);
    sh.setBool("uUseTexture", true);
    sh.setVec3("uObjectColor", 1.f, 1.f, 1.f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    sh.setInt("uTexture", 0);
    m.draw(sh);
}

// Render sub-mesh tertentu (filter duplikat)
inline void drawModelMeshIdx(Shader& sh, const Model& m, const glm::mat4& M,
                              GLuint tex, int idx) {
    const auto& meshes = m.getMeshes();
    if (meshes.empty()) return;
    int i = (idx >= 0 && idx < (int)meshes.size()) ? idx : 0;
    sh.setMat4("uModel", M);
    sh.setBool("uUseAssimpTexture", false);
    sh.setBool("uUseTexture", true);
    sh.setVec3("uObjectColor", 1.f, 1.f, 1.f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    sh.setInt("uTexture", 0);
    meshes[i].draw(sh);
}

inline bool meshHasDiffuse(const Mesh& mesh) {
    for (const auto& t : mesh.textures)
        if (t.type == "texture_diffuse") return true;
    return false;
}

// Satu mesh: pakai material Assimp (+tekstur .mtl) bila ada, else fallback manual
inline void drawModelMeshIdxAssimp(Shader& sh, const Model& m, const glm::mat4& M, int idx) {
    const auto& meshes = m.getMeshes();
    if (meshes.empty() || idx < 0 || idx >= (int)meshes.size()) return;
    sh.setMat4("uModel", M);
    sh.setBool("uUseAssimpTexture", true);
    sh.setBool("uUseTexture", false);
    sh.setVec3("uObjectColor", 0.92f, 0.92f, 0.92f);
    meshes[idx].draw(sh);
}

inline void drawModelMeshDiffuseOrFallback(Shader& sh, const Model& m, const glm::mat4& M,
                                           GLuint fallbackTex, int idx) {
    const auto& meshes = m.getMeshes();
    if (meshes.empty() || idx < 0 || idx >= (int)meshes.size()) return;
    if (meshHasDiffuse(meshes[idx]))
        drawModelMeshIdxAssimp(sh, m, M, idx);
    else if (fallbackTex != 0)
        drawModelMeshIdx(sh, m, M, fallbackTex, idx);
    else
        drawModelMeshIdxAssimp(sh, m, M, idx);
}