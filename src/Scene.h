#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Shader.h"
#include "Camera.h"
#include "Model.h"

// Anchor: semua objek relatif Z=-5, table surface Y=-0.94
static constexpr float AZ  = -5.0f;
static constexpr float AY  = -1.0f;
static constexpr float TS  = AY + 0.06f; // table surface = -0.94

// ── SKALA — kalibrasi utama ───────────────────────────────────────────────
inline glm::vec3 scaleKompor  = {0.030f,0.030f,0.030f};
inline glm::vec3 scalePanci   = {0.008f,0.008f,0.008f};
inline glm::vec3 scaleMangkuk = {0.008f,0.008f,0.008f};
inline glm::vec3 scaleSendok  = {0.080f,0.080f,0.080f};
inline glm::vec3 scaleKitchen = {0.030f,0.030f,0.030f};

// ── POSISI — semua di atas table surface ─────────────────────────────────
inline glm::vec3 posKompor    = { 0.0f, TS,        AZ       };
inline glm::vec3 posPanci     = { 0.0f, TS+0.40f,  AZ       };
inline glm::vec3 posMangkuk   = { 2.5f, TS,        AZ+0.5f  };
inline glm::vec3 posSendokRest= { 3.3f, TS,        AZ+0.6f  };

// target animasi
inline glm::vec3 potWater  = { 0.0f, TS+0.60f, AZ       };
inline glm::vec3 potInside = { 0.0f, TS+0.50f, AZ       };
inline glm::vec3 bowlAbove = { 2.5f, TS+1.20f, AZ+0.5f  };
inline glm::vec3 bowlInside= { 2.5f, TS+0.20f, AZ+0.5f  };

// ── STATE ─────────────────────────────────────────────────────────────────
struct CookState {
    int  step=0;
    bool k1=0,k2=0,k3=0,k4=0,k5=0,k6=0,k7=0;

    float mX=0,mY=TS+0.10f,mZ=AZ, mScale=1.f;
    bool  mieInPot=false, mieInBowl=false;

    float b1X=-1.2f,b1Y=TS+0.10f,b1Z=AZ+0.3f;
    float b2X=-1.8f,b2Y=TS+0.10f,b2Z=AZ;
    bool  bumbuGone=false;
    float bumbuPartY=0.f;

    float spX=3.3f,spY=TS,spZ=AZ+0.6f;
    bool  spoonInBowl=false;
    float spoonAngle=0.f;

    bool  renderFire=false;
    glm::vec3 fireTint{1.f,1.f,1.f};
    const float SPD=1.8f;
};

inline bool mvTo(float& v,float t,float spd,float dt){
    float d=t-v,s=spd*dt;
    if(fabsf(d)<=s){v=t;return true;}
    v+=(d>0?s:-s);return false;
}

extern GLuint gCubeVAO,gQuadVAO;
void   initPrimitives();
void   destroyPrimitives();
GLuint loadTex(const char* path);
void   drawCube(Shader&,const glm::mat4&,const glm::vec3&,bool,GLuint);
void   drawQuad(Shader&,const glm::mat4&,const glm::vec3&,bool,GLuint);

inline void drawModel(Shader& sh,const Model& m,const glm::mat4& M){
    sh.setMat4("uModel",M);
    sh.setBool("uUseAssimpTexture",true);
    sh.setBool("uUseTexture",false);
    sh.setVec3("uObjectColor",0.8f,0.8f,0.8f);
    m.draw(sh);
}
inline void drawModelManual(Shader& sh,const Model& m,const glm::mat4& M,GLuint tex){
    sh.setMat4("uModel",M);
    sh.setBool("uUseAssimpTexture",false);
    sh.setBool("uUseTexture",true);
    sh.setVec3("uObjectColor",1,1,1);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);
    sh.setInt("uTexture",0);
    m.draw(sh);
}
