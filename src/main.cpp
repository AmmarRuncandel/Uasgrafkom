#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <cmath>
#include <vector>
#include <string>
#include <filesystem>
#include <cctype>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include "Shader.h"
#include "Camera.h"
#include "Model.h"
#include "Scene.h"

// =============================================================================
// GLOBAL
// Kamera: (0, 0.8, 2.0) → pitch -10° → menghadap meja di Z=-4
// =============================================================================
static int   gW = 1280, gH = 720;
static float gLX = 640.f, gLY = 360.f;
static bool  gFirst = true;
// Pandangan seperti referensi: sedikit dari kanan-depan mengarah ke countertop
static Camera gCam(glm::vec3(0.12f, 0.90f, 1.58f),
                   glm::vec3(0.f, 1.f, 0.f),
                   -94.f,
                   -20.f);
static CookState gCS;
static float gDT = 0.f, gLF = 0.f;
static GLFWwindow* gWin = nullptr;

// =============================================================================
// CALLBACKS
// =============================================================================
static void cbSize(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h); gW = w; gH = h;
}
static void cbMouse(GLFWwindow*, double x, double y) {
    float fx=(float)x, fy=(float)y;
    if (gFirst) { gLX=fx; gLY=fy; gFirst=false; }
    gCam.processMouseMovement(fx-gLX, gLY-fy);
    gLX=fx; gLY=fy;
}
static void cbScroll(GLFWwindow*, double, double y) {
    gCam.processMouseScroll((float)y);
}

// =============================================================================
// PATH RESOLVER
// =============================================================================
static std::string rp(const char* rel) {
    const char* bases[] = {"./","../","../../","../../../"};
    for (auto b : bases) {
        std::string p = std::string(b)+rel;
        if (FILE* f=fopen(p.c_str(),"rb")) { fclose(f); return p; }
    }
    std::cerr<<"[WARN] Tidak ditemukan: "<<rel<<"\n";
    return rel;
}

// Tekstur panci: coba beberapa nama biasa di folder yang sama dengan .obj → aset disertakan bersama mesh
static GLuint loadPanciDiffuseTexture(const char* objRelativePath) {
    namespace fs = std::filesystem;
    fs::path objPath(rp(objRelativePath));
    fs::path dir = objPath.parent_path();
    static const char* names[] = {
        "1.jpg","1.jpeg","1.png","diffuse.jpg","diffuse.png","panci.jpg","panci.png",
        "texture.jpg","texture.png","garnek.jpg","garnek.png","albedo.jpg","albedo.png","basecolor.png"
    };
    for (const char* name : names) {
        fs::path f = dir / name;
        if (fs::exists(f)) {
            GLuint t = loadTex(f.string().c_str());
            if (t != 0) return t;
        }
    }
    std::error_code ec;
    if (fs::exists(dir, ec)) {
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            for (auto& ch : ext) ch = (char)std::tolower((unsigned char)ch);
            if (ext != ".jpg" && ext != ".jpeg" && ext != ".png") continue;
            GLuint t = loadTex(entry.path().string().c_str());
            if (t != 0) return t;
        }
    }
    std::cerr << "[tex] Tidak ada gambar diffuse di folder panci (" << dir.string() << ")\n";
    return 0;
}

// =============================================================================
// INPUT HANDLER
// =============================================================================
static void handleInput() {
    CookState& s = gCS; float dt = gDT;

    if (glfwGetKey(gWin,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(gWin,true);
    if (glfwGetKey(gWin,GLFW_KEY_W)==GLFW_PRESS) gCam.processKeyboard(CameraMovement::FORWARD,  dt);
    if (glfwGetKey(gWin,GLFW_KEY_S)==GLFW_PRESS) gCam.processKeyboard(CameraMovement::BACKWARD, dt);
    if (glfwGetKey(gWin,GLFW_KEY_A)==GLFW_PRESS) gCam.processKeyboard(CameraMovement::LEFT,     dt);
    if (glfwGetKey(gWin,GLFW_KEY_D)==GLFW_PRESS) gCam.processKeyboard(CameraMovement::RIGHT,    dt);
    if (glfwGetKey(gWin,GLFW_KEY_Q)==GLFW_PRESS) gCam.processKeyboard(CameraMovement::UP,       dt);
    if (glfwGetKey(gWin,GLFW_KEY_Z)==GLFW_PRESS) gCam.processKeyboard(CameraMovement::DOWN,     dt);

    // Edge-trigger: hanya aktif saat tombol baru ditekan (bukan hold)
    auto edge = [&](int key, bool& was, int need) -> bool {
        bool now = glfwGetKey(gWin,key)==GLFW_PRESS;
        bool fire = now && !was && s.step==need;
        was = now; return fire;
    };

    if (edge(GLFW_KEY_1,s.k1,0)) {
        s.step=1; s.renderFire=true; s.fireTint={1.5f,0.4f,0.05f};
    }
    if (edge(GLFW_KEY_2,s.k2,1)) {
        s.step=2;
        s.potArrived=false;
    }

    if (edge(GLFW_KEY_3,s.k3,2)) {
        s.step=3;
        s.mX=posMangkuk.x - 0.10f;
        s.mY=TS+0.045f;
        s.mZ=posMangkuk.z - 0.14f;
        s.b1X=posMangkuk.x - 0.06f; s.b1Y=TS+0.055f; s.b1Z=posMangkuk.z + 0.06f;
        s.b2X=posMangkuk.x + 0.08f; s.b2Y=TS+0.055f; s.b2Z=posMangkuk.z + 0.02f;
    }
    if (edge(GLFW_KEY_4,s.k4,3)) s.step=4;

    if (edge(GLFW_KEY_5,s.k5,4) && s.mieInPot) {
        s.step=5; s.bumbuPartY=bowlAbove.y;
    }
    if (edge(GLFW_KEY_6,s.k6,5) && s.bumbuGone) {
        s.step=6;
        s.renderFire=false; s.fireTint={1.f,1.f,1.f};
        s.mieLifted=false; s.mieArrived=false; s.mieInBowl=false;
    }
    // Step 7 unlock hanya bila mie sudah mendarat di mangkuk
    if (edge(GLFW_KEY_7,s.k7,6) && s.mieArrived) {
        s.step=7;
        s.renderFire=false; s.fireTint={1.f,1.f,1.f};
        // Reset state sendok agar animasi mulai dari awal
        s.spoonInBowl=false; s.spoonReturning=false;
        s.spoonDone=false;   s.spoonAngle=0.f;
    }
}

// =============================================================================
// UPDATE ANIMASI
// =============================================================================
static void updateAnim() {
    CookState& s = gCS; float dt = gDT;

    // Update anchor air/mie mengikuti posisi panci yang bergerak
    potWater  = { posPanci.x, posPanci.y + PotWaterYOffset,  posPanci.z };
    potInside = { posPanci.x, posPanci.y + PotInsideYOffset, posPanci.z };

    // ── STEP 2: panci berpindah dari kiri ke kompor ────────────────────────
    if (s.step==2 && !s.potArrived) {
        bool px = mvTo(posPanci.x, posPanciCook.x, s.SPD, dt);
        bool py = mvTo(posPanci.y, posPanciCook.y, s.SPD, dt);
        bool pz = mvTo(posPanci.z, posPanciCook.z, s.SPD, dt);
        clampTo(posPanci.x, posPanciCook.x);
        clampTo(posPanci.y, posPanciCook.y);
        clampTo(posPanci.z, posPanciCook.z);
        if (px && py && pz) {
            posPanci = posPanciCook;
            s.potArrived = true;
        }
        potWater  = { posPanci.x, posPanci.y + PotWaterYOffset,  posPanci.z };
        potInside = { posPanci.x, posPanci.y + PotInsideYOffset, posPanci.z };
    }

    // ── STEP 4: Mie masuk ke dalam panci ────────────────────────────────────
    if (s.step==4 && !s.mieInPot) {
        bool ax=mvTo(s.mX,potInside.x,s.SPD,dt);
        bool ay=mvTo(s.mY,potInside.y,s.SPD,dt);
        bool az=mvTo(s.mZ,potInside.z,s.SPD,dt);
        clampTo(s.mX,potInside.x); clampTo(s.mY,potInside.y); clampTo(s.mZ,potInside.z);
        if (ax&&ay&&az) { s.mX=potInside.x; s.mY=potInside.y; s.mZ=potInside.z; s.mieInPot=true; }
    }
    if (s.step>=4 && s.mieInPot && s.mScale<1.6f)
        s.mScale=std::min(s.mScale+0.15f*dt,1.6f);

    // ── STEP 5: Bumbu melayang ke atas mangkuk lalu hilang ──────────────────
    if (s.step==5 && !s.bumbuGone) {
        bool ok1 = mvTo(s.b1X,bowlAbove.x,s.SPD,dt)
                 & mvTo(s.b1Y,bowlAbove.y,s.SPD,dt)
                 & mvTo(s.b1Z,bowlAbove.z,s.SPD,dt);
        bool ok2 = mvTo(s.b2X,bowlAbove.x,s.SPD,dt)
                 & mvTo(s.b2Y,bowlAbove.y,s.SPD,dt)
                 & mvTo(s.b2Z,bowlAbove.z,s.SPD,dt);
        clampTo(s.b1X,bowlAbove.x); clampTo(s.b1Y,bowlAbove.y); clampTo(s.b1Z,bowlAbove.z);
        clampTo(s.b2X,bowlAbove.x); clampTo(s.b2Y,bowlAbove.y); clampTo(s.b2Z,bowlAbove.z);
        if (ok1&&ok2) s.bumbuGone=true;
    }
    if (s.bumbuGone && s.bumbuPartY>bowlInside.y)
        mvTo(s.bumbuPartY,bowlInside.y,1.2f,dt);

    // ── STEP 6: Mie diangkat dari panci → dibawa ke mangkuk (2 fase) ────────
    if (s.step==6 && !s.mieArrived) {
        const float LIFT_TARGET = potInside.y + 1.0f;

        if (!s.mieLifted) {
            // Fase 1: angkat vertikal
            bool up = mvTo(s.mY,LIFT_TARGET,s.SPD*2.f,dt);
            if (up || s.mY>=LIFT_TARGET-0.05f) { s.mY=LIFT_TARGET; s.mieLifted=true; }
        } else {
            // Fase 2: gerak horizontal lalu turun ke mangkuk
            mvTo(s.mX,bowlInside.x,s.SPD,dt);
            mvTo(s.mZ,bowlInside.z,s.SPD,dt);
            float dxz=sqrtf((s.mX-bowlInside.x)*(s.mX-bowlInside.x)
                           +(s.mZ-bowlInside.z)*(s.mZ-bowlInside.z));
            if (dxz<0.20f) mvTo(s.mY,bowlInside.y,s.SPD,dt);

            clampTo(s.mX,bowlInside.x,0.05f);
            clampTo(s.mY,bowlInside.y,0.05f);
            clampTo(s.mZ,bowlInside.z,0.05f);

            float dist=sqrtf((s.mX-bowlInside.x)*(s.mX-bowlInside.x)
                            +(s.mY-bowlInside.y)*(s.mY-bowlInside.y)
                            +(s.mZ-bowlInside.z)*(s.mZ-bowlInside.z));
            if (dist<0.10f) {
                s.mX=bowlInside.x; s.mY=bowlInside.y; s.mZ=bowlInside.z;
                s.mieArrived=true; s.mieInBowl=true;
            }
        }
    }

    // ── STEP 7: Sendok animasi 3 fase ────────────────────────────────────────
    // Fase A: Sendok terbang dari meja ke mangkuk
    // Fase B: Sendok berputar 720° (mengaduk)
    // Fase C: Sendok kembali ke posisi istirahat semula
    if (s.step==7 && !s.spoonDone) {

        if (!s.spoonInBowl && !s.spoonReturning) {
            // ── Fase A: Terbang ke mangkuk ──────────────────────────────────
            bool sx=mvTo(s.spX,bowlInside.x,       s.SPD*1.5f,dt);
            bool sy=mvTo(s.spY,bowlInside.y+0.15f, s.SPD*1.5f,dt);
            bool sz=mvTo(s.spZ,bowlInside.z,        s.SPD*1.5f,dt);
            clampTo(s.spX,bowlInside.x,        0.02f);
            clampTo(s.spY,bowlInside.y+0.15f,  0.02f);
            clampTo(s.spZ,bowlInside.z,         0.02f);
            if (sx&&sy&&sz) s.spoonInBowl=true;

        } else if (s.spoonInBowl && !s.spoonReturning) {
            // ── Fase B: Berputar 720° ────────────────────────────────────────
            s.spoonAngle += 120.f*dt;
            if (s.spoonAngle>=720.f) {
                s.spoonAngle=720.f;
                s.spoonReturning=true; // Selesai mengaduk, mulai kembali
            }

        } else if (s.spoonReturning) {
            // ── Fase C: Kembali ke posisi istirahat ─────────────────────────
            bool rx=mvTo(s.spX,posSendokRest.x,s.SPD,dt);
            bool ry=mvTo(s.spY,posSendokRest.y,s.SPD,dt);
            bool rz=mvTo(s.spZ,posSendokRest.z,s.SPD,dt);
            clampTo(s.spX,posSendokRest.x,0.02f);
            clampTo(s.spY,posSendokRest.y,0.02f);
            clampTo(s.spZ,posSendokRest.z,0.02f);
            // Kurangi angle putar pengadukan sebelum pose istirahat di meja
            if (s.spoonAngle>0.f) s.spoonAngle=std::max(0.f,s.spoonAngle-360.f*dt);
            if (rx&&ry&&rz) {
                s.spX=posSendokRest.x; s.spY=posSendokRest.y; s.spZ=posSendokRest.z;
                s.spoonAngle=0.f;
                s.spoonDone=true; // Seluruh animasi step 7 selesai
            }
        }
    }
}

// =============================================================================
// MAIN
// =============================================================================
int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    gWin=glfwCreateWindow(gW,gH,"Indomie Sim - Masak!",nullptr,nullptr);
    if (!gWin) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(gWin);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(gWin,cbSize);
    glfwSetCursorPosCallback(gWin,cbMouse);
    glfwSetScrollCallback(gWin,cbScroll);
    glfwSetInputMode(gWin,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
    if (!gladLoadGL(glfwGetProcAddress)) { glfwTerminate(); return -1; }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    Shader sh (rp("shaders/basic.vert").c_str(), rp("shaders/basic.frag").c_str());
    Shader wsh(rp("shaders/water.vert").c_str(), rp("shaders/water.frag").c_str());

    // ── Load Models ───────────────────────────────────────────────────────────
    Model mKompor (rp("assets/models/kompor_gas/Gas_Stove.obj"));
    Model mPanci  (rp("assets/models/panci/garnek.obj"));
    Model mMangkuk(rp("assets/models/mangkuk/Mia_017662_12cBowl_64k.obj"));
    Model mSendok (rp("assets/models/sendok/spoon.obj"));
    Model mKitchen(rp("assets/models/kitchen/tihnika.obj"));

    // ── Load Textures ─────────────────────────────────────────────────────────
    GLuint tPanci   = loadPanciDiffuseTexture("assets/models/panci/garnek.obj");
    GLuint tSendok  = loadTex(rp("assets/models/sendok/spoon_albedo.jpg").c_str());
    GLuint tBungkus = loadTex(rp("assets/textures/bungkus_indomie.png").c_str());
    GLuint tKering  = loadTex(rp("assets/textures/mie_kering.png").c_str());
    GLuint tMiePan  = loadTex(rp("assets/textures/masak_mie_dalam_panci.png").c_str());
    GLuint tJadi    = loadTex(rp("assets/textures/mie_yang_sudah_jadi.png").c_str());
    GLuint tBumbu1  = loadTex(rp("assets/textures/bumbu_1.png").c_str());
    GLuint tBumbu2  = loadTex(rp("assets/textures/bumbu_2.png").c_str());
    GLuint tGranite = loadTex(rp("assets/models/kompor_gas/granite_stone.jpg").c_str());

    initPrimitives();

    // ── Water Grid ────────────────────────────────────────────────────────────
    std::vector<float> pv;
    {
        const int G=10; const float SZ=0.5f, ST=SZ*2/G;
        for (int z=0;z<G;z++) for (int x=0;x<G;x++) {
            float x0=-SZ+x*ST,x1=x0+ST,z0=-SZ+z*ST,z1=z0+ST;
            float u0=(float)x/G,u1=(float)(x+1)/G,v0=(float)z/G,v1=(float)(z+1)/G;
            auto a=[&](float px,float pz,float u,float v){
                pv.insert(pv.end(),{px,0.f,pz,0.f,1.f,0.f,u,v});};
            a(x0,z1,u0,v1);a(x1,z1,u1,v1);a(x0,z0,u0,v0);
            a(x1,z1,u1,v1);a(x1,z0,u1,v0);a(x0,z0,u0,v0);
        }
    }
    GLuint plVAO,plVBO;
    glGenVertexArrays(1,&plVAO);glGenBuffers(1,&plVBO);
    glBindVertexArray(plVAO);glBindBuffer(GL_ARRAY_BUFFER,plVBO);
    glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)(pv.size()*4),pv.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,32,(void*)0);  glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,32,(void*)12); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,32,(void*)24); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    GLsizei plCnt=(GLsizei)(pv.size()/8);

    // =========================================================================
    // RENDER LOOP
    // =========================================================================
    while (!glfwWindowShouldClose(gWin)) {
        float now=(float)glfwGetTime();
        gDT=now-gLF; gLF=now;
        handleInput(); updateAnim();

        glClearColor(0.08f,0.08f,0.12f,1.f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        float asp=(float)gW/gH;
        glm::mat4 V=gCam.getViewMatrix();
        glm::mat4 P=gCam.getProjectionMatrix(asp);

        // Lampu: di atas-depan scene, sedikit ke kiri agar shadowing wajar
        glm::vec3 lightPos={0.05f, 2.85f, AZ + 3.05f};

        sh.use();
        sh.setMat4("uView",V); sh.setMat4("uProj",P);
        sh.setVec3("uLightPos",  lightPos);
        sh.setVec3("uViewPos",   gCam.position);
        sh.setVec3("uLightColor",{1.f,1.f,1.f});

        // ── MEJA (granite slab) ───────────────────────────────────────────────
        {
            glm::mat4 M=glm::translate(glm::mat4(1.f),{0.f, AY, AZ});
            M=glm::scale(M,{5.0f,0.12f,5.0f});
            drawCube(sh,M,{1,1,1},true,tGranite);
        }

        // ── KITCHEN (backdrop) ────────────────────────────────────────────────
        {
            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,0);
            glm::mat4 M=glm::translate(glm::mat4(1.f),posKitchen);
            M=glm::scale(M,scaleKitchen);
            drawModel(sh,mKitchen,M);
        }

        // ── KOMPOR ───────────────────────────────────────────────────────────
        {
            // Transform order: Translate -> Rotate -> Scale
            sh.setVec3("uLightColor",gCS.fireTint);
            glm::mat4 M=glm::translate(glm::mat4(1.f),posKompor);
            // Kompor saat ini tidak butuh rotasi tambahan.
            M=glm::scale(M,scaleKompor);
            drawModel(sh,mKompor,M);
            sh.setVec3("uLightColor",{1.f,1.f,1.f});
        }

        // ── PANCI: beberapa mesh → lewati N pertama (biasanya panci bertutup)
        {
            // Transform order: Translate -> Rotate -> Scale
            glm::mat4 M=glm::translate(glm::mat4(1.f),posPanci);
            M=glm::rotate(M,glm::radians(-90.f),{1.f,0.f,0.f});
            M=glm::scale(M,scalePanci * PANCI_UNIFORM_SCALE_MUL);
            const auto& pans = mPanci.getMeshes();
            if (pans.empty()) {}
            else if (PANCI_ONLY_OPEN_MESH_IDX >= 0
                     && pans.size() > (unsigned)PANCI_ONLY_OPEN_MESH_IDX) {
                drawModelMeshDiffuseOrFallback(sh,mPanci,M,tPanci,PANCI_ONLY_OPEN_MESH_IDX);
            } else if ((int)pans.size() > PANCI_SKIP_FIRST_N && PANCI_SKIP_FIRST_N >= 0) {
                for (size_t i=0;i<pans.size();++i) {
                    if ((int)i < PANCI_SKIP_FIRST_N) continue;
                    drawModelMeshDiffuseOrFallback(sh,mPanci,M,tPanci,(int)i);
                }
            } else
                drawModel(sh,mPanci,M);
        }

        // ── MANGKUK ──────────────────────────────────────────────────────────
        {
            // Transform order: Translate -> Rotate -> Scale
            glm::mat4 M=glm::translate(glm::mat4(1.f),posMangkuk);
            if (MangkukRXdeg!=0.f) M=glm::rotate(M,glm::radians(MangkukRXdeg),{1.f,0.f,0.f});
            if (MangkukRYdeg!=0.f) M=glm::rotate(M,glm::radians(MangkukRYdeg),{0.f,1.f,0.f});
            if (MangkukRZdeg!=0.f) M=glm::rotate(M,glm::radians(MangkukRZdeg),{0.f,0.f,1.f});
            M=glm::scale(M,scaleMangkuk);
            drawModel(sh,mMangkuk,M);
        }

        // ── SENDOK ─────────────────────────────────────────────────────────────
        // Lokal: sumbu “panjang” ~ +Y (tegak). Istirahat: +90° X → tergeletak di bidang XZ meja.
        {
            glm::mat4 M=glm::translate(glm::mat4(1.f),{gCS.spX,gCS.spY,gCS.spZ});
            const bool stir = gCS.step==7 && gCS.spoonInBowl && !gCS.spoonReturning;
            if (stir) {
                M=glm::rotate(M,glm::radians(gCS.spoonAngle),{0.f,1.f,0.f});
                M=glm::rotate(M,glm::radians(-90.f),{1.f,0.f,0.f});
            } else {
                M=glm::rotate(M,glm::radians(22.f),{0.f,1.f,0.f});
                M=glm::rotate(M,glm::radians(-90.f),{1.f,0.f,0.f});
                M=glm::rotate(M,glm::radians(-12.f),{0.f,0.f,1.f});
            }
            M=glm::scale(M,scaleSendok);
            drawModelManual(sh,mSendok,M,tSendok);
        }

        // ── BUNGKUS INDOMIE (step 0–2) ────────────────────────────────────────
        if (gCS.step<3) {
            // Bungkus Mi Goreng: di kanan baris (setelah mangkok/sendok), seperti referensi foto
            glm::mat4 M=glm::translate(glm::mat4(1.f),posBungkus);
            M=glm::rotate(M,glm::radians(-8.f),{0.f,1.f,0.f});
            M=glm::scale(M,{0.50f,0.03f,0.70f});
            drawCube(sh,M,{1,1,1},true,tBungkus);
        }

        // ── MIE (step 3+) ─────────────────────────────────────────────────────
        if (gCS.step>=3) {
            GLuint mt = tKering;
            if      (gCS.mieInBowl||gCS.step>=6) mt=tJadi;
            else if (gCS.mieInPot)                mt=tMiePan;

            // Mie sebagai bidang pipih; lebih tipis/gecil di mangkuk agar “di dalam”
            float sxz=0.17f*gCS.mScale;
            if (gCS.mieInBowl&&gCS.mieArrived) sxz*=0.72f;
            float th=gCS.mieInBowl&&gCS.mieArrived ? 0.028f : 0.04f;
            glm::mat4 M=glm::translate(glm::mat4(1.f),{gCS.mX,gCS.mY,gCS.mZ});
            M=glm::scale(M,{sxz,th,sxz});
            drawCube(sh,M,{1,1,1},true,mt);
        }

        // ── BUMBU BILLBOARD (step 3+, sebelum hilang) ─────────────────────────
        if (gCS.step>=3 && !gCS.bumbuGone) {
            auto bb=[&](float x,float y,float z,GLuint t){
                float ya=atan2f(gCam.position.x-x, gCam.position.z-z);
                glm::mat4 M=glm::translate(glm::mat4(1.f),{x,y,z});
                M=glm::rotate(M,ya,{0.f,1.f,0.f});
                M=glm::scale(M,{0.20f,0.28f,1.f});
                drawQuad(sh,M,{1,1,1},true,t);
            };
            bb(gCS.b1X,gCS.b1Y,gCS.b1Z,tBumbu1);
            bb(gCS.b2X,gCS.b2Y,gCS.b2Z,tBumbu2);
        }

        // ── PARTIKEL BUMBU JATUH (step 5+) ───────────────────────────────────
        if (gCS.bumbuGone && gCS.bumbuPartY>bowlInside.y+0.01f) {
            float ya=atan2f(gCam.position.x-bowlInside.x,
                            gCam.position.z-bowlInside.z);
            for (int i=0;i<6;i++) {
                float ox=(i-2.5f)*0.035f, oz=(i%3-1)*0.025f;
                float py=gCS.bumbuPartY-(float)i*0.05f;
                if (py<bowlInside.y) continue;
                glm::mat4 M=glm::translate(glm::mat4(1.f),
                    {bowlInside.x+ox,py,bowlInside.z+oz});
                M=glm::rotate(M,ya,{0.f,1.f,0.f});
                M=glm::scale(M,{0.05f,0.05f,1.f});
                drawQuad(sh,M,{0.85f,0.42f,0.08f},false,0);
            }
        }

        // ── API (step 1–6, padam di step 7) ──────────────────────────────────
        if (gCS.renderFire) {
            float fl=0.65f+0.35f*sinf(now*17.f)+0.10f*sinf(now*29.f);
            // Api di tengah burner kompor, bukan di area panci
            float fY = PotFireY;
            float fX = posKompor.x + FireOffsetX;
            float fZ = posKompor.z + FireOffsetZ;
            float ya=atan2f(gCam.position.x-fX, gCam.position.z-fZ);
            glm::mat4 F=glm::translate(glm::mat4(1.f),{fX,fY,fZ});
            F=glm::rotate(F,ya,{0.f,1.f,0.f});
            F=glm::scale(F,{FireScaleX*fl,FireScaleY*fl,1.f});
            drawQuad(sh,F,{1.f,0.30f*fl,0.f},false,0);
        }

        // ── AIR MENDIDIH (step 2+) ────────────────────────────────────────────
        if (gCS.step>=2 && gCS.step<6 && wsh.id) {
            wsh.use();
            wsh.setMat4("uView",V); wsh.setMat4("uProj",P);
            wsh.setFloat("uTime",now);
            wsh.setVec3("uLightPos",  lightPos);
            wsh.setVec3("uViewPos",   gCam.position);
            wsh.setVec3("uLightColor",{1,1,1});
            // Air di dalam panci: posisi & scale disesuaikan dengan posPanci
            glm::mat4 WM=glm::translate(glm::mat4(1.f),potWater);
            WM=glm::scale(WM,{0.27f,1.f,0.27f});
            wsh.setMat4("uModel",WM);
            glDepthMask(GL_FALSE);
            glBindVertexArray(plVAO); glDrawArrays(GL_TRIANGLES,0,plCnt);
            glDepthMask(GL_TRUE);
            sh.use();
            sh.setMat4("uView",V); sh.setMat4("uProj",P);
            sh.setVec3("uLightPos",  lightPos);
            sh.setVec3("uViewPos",   gCam.position);
            sh.setVec3("uLightColor",{1.f,1.f,1.f});
        }

        // ── UAP (step 2+) ─────────────────────────────────────────────────────
        if (gCS.step>=2 && gCS.step<6) {
            float oX[]={0.f,.06f,-.06f,.03f,-.03f};
            float oZ[]={0.f,.03f, .05f,-.05f,-.03f};
            float ph[]={0.f,.6f, 1.2f,  1.8f,  2.4f};
            float ya=atan2f(gCam.position.x-potWater.x,
                            gCam.position.z-potWater.z);
            for (int i=0;i<5;i++) {
                float cy=fmodf(now*0.75f+ph[i],2.5f);
                float br=0.5f+(1.f-cy/2.5f)*0.5f;
                float sz=0.04f+(cy/2.5f)*0.08f;
                glm::mat4 SM=glm::translate(glm::mat4(1.f),
                    {potWater.x+oX[i], potWater.y+0.04f+cy, potWater.z+oZ[i]});
                SM=glm::rotate(SM,ya,{0.f,1.f,0.f});
                SM=glm::scale(SM,{sz,sz*1.6f,sz});
                drawQuad(sh,SM,{br,br,br},false,0);
            }
        }

        glfwSwapBuffers(gWin); glfwPollEvents();
    }

    // ── Cleanup ───────────────────────────────────────────────────────────────
    destroyPrimitives();
    glDeleteVertexArrays(1,&plVAO); glDeleteBuffers(1,&plVBO);
    for (GLuint t:{tPanci,tSendok,tBungkus,tKering,tMiePan,tJadi,
                   tBumbu1,tBumbu2,tGranite})
        if (t) glDeleteTextures(1,&t);
    glfwDestroyWindow(gWin);
    glfwTerminate();
    return 0;
}