#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <cmath>
#include <vector>
#include <string>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include "Shader.h"
#include "Camera.h"
#include "Model.h"
#include "Scene.h"

static int   gW=1280,gH=720;
static float gLX=640,gLY=360;
static bool  gFirst=true;
static Camera gCam(glm::vec3(0.f,1.2f,2.5f));
static CookState gCS;
static float gDT=0,gLF=0;
static GLFWwindow* gWin=nullptr;

static void cbSize(GLFWwindow*,int w,int h){glViewport(0,0,w,h);gW=w;gH=h;}
static void cbMouse(GLFWwindow*,double x,double y){
    float fx=x,fy=y;
    if(gFirst){gLX=fx;gLY=fy;gFirst=false;}
    gCam.processMouseMovement(fx-gLX,gLY-fy);gLX=fx;gLY=fy;
}
static void cbScroll(GLFWwindow*,double,double y){gCam.processMouseScroll(y);}

// Path resolver — cari aset dari lokasi exe maupun build/Release
static std::string rp(const char* rel){
    const char* bases[]={"./","../","../../","../../../"};
    for(auto b:bases){
        std::string p=std::string(b)+rel;
        if(FILE*f=fopen(p.c_str(),"rb")){fclose(f);return p;}
    }
    std::cerr<<"[WARN] Not found: "<<rel<<"\n";
    return rel;
}

static void handleInput(){
    CookState& s=gCS;float dt=gDT;
    if(glfwGetKey(gWin,GLFW_KEY_ESCAPE)==GLFW_PRESS)glfwSetWindowShouldClose(gWin,true);
    if(glfwGetKey(gWin,GLFW_KEY_W)==GLFW_PRESS)gCam.processKeyboard(CameraMovement::FORWARD,dt);
    if(glfwGetKey(gWin,GLFW_KEY_S)==GLFW_PRESS)gCam.processKeyboard(CameraMovement::BACKWARD,dt);
    if(glfwGetKey(gWin,GLFW_KEY_A)==GLFW_PRESS)gCam.processKeyboard(CameraMovement::LEFT,dt);
    if(glfwGetKey(gWin,GLFW_KEY_D)==GLFW_PRESS)gCam.processKeyboard(CameraMovement::RIGHT,dt);
    if(glfwGetKey(gWin,GLFW_KEY_Q)==GLFW_PRESS)gCam.processKeyboard(CameraMovement::UP,dt);
    if(glfwGetKey(gWin,GLFW_KEY_Z)==GLFW_PRESS)gCam.processKeyboard(CameraMovement::DOWN,dt);

    auto edge=[&](int key,bool& was,int need)->bool{
        bool now=glfwGetKey(gWin,key)==GLFW_PRESS;
        bool f=now&&!was&&s.step==need;was=now;return f;
    };
    if(edge(GLFW_KEY_1,s.k1,0)){s.step=1;s.renderFire=true;s.fireTint={1.5f,0.4f,0.05f};}
    if(edge(GLFW_KEY_2,s.k2,1)) s.step=2;
    if(edge(GLFW_KEY_3,s.k3,2)){s.step=3;s.mX=0;s.mY=TS+0.10f;s.mZ=AZ;}
    if(edge(GLFW_KEY_4,s.k4,3)) s.step=4;
    if(edge(GLFW_KEY_5,s.k5,4)&&s.mieInPot){s.step=5;s.bumbuPartY=bowlAbove.y;}
    if(edge(GLFW_KEY_6,s.k6,5)&&s.bumbuGone) s.step=6;
    if(edge(GLFW_KEY_7,s.k7,6)&&s.mieInBowl){
        s.step=7;s.renderFire=false;s.fireTint={1,1,1};
    }
}

static void updateAnim(){
    CookState& s=gCS;float dt=gDT;
    if(s.step==4&&!s.mieInPot){
        bool ok=mvTo(s.mX,potInside.x,s.SPD,dt)&mvTo(s.mY,potInside.y,s.SPD,dt)&mvTo(s.mZ,potInside.z,s.SPD,dt);
        if(ok)s.mieInPot=true;
    }
    if(s.step>=4&&s.mieInPot&&s.mScale<1.7f)s.mScale=std::min(s.mScale+0.2f*dt,1.7f);

    if(s.step==5&&!s.bumbuGone){
        bool ok=(mvTo(s.b1X,bowlAbove.x,s.SPD,dt)&mvTo(s.b1Y,bowlAbove.y,s.SPD,dt)&mvTo(s.b1Z,bowlAbove.z,s.SPD,dt))
               &(mvTo(s.b2X,bowlAbove.x,s.SPD,dt)&mvTo(s.b2Y,bowlAbove.y,s.SPD,dt)&mvTo(s.b2Z,bowlAbove.z,s.SPD,dt));
        if(ok)s.bumbuGone=true;
    }
    if(s.bumbuGone&&s.bumbuPartY>bowlInside.y)mvTo(s.bumbuPartY,bowlInside.y,1.5f,dt);

    if(s.step>=6&&!s.mieInBowl){
        if(s.mY<AY+2.0f){mvTo(s.mY,AY+2.2f,s.SPD*2,dt);}
        else{bool ok=mvTo(s.mX,bowlInside.x,s.SPD,dt)&mvTo(s.mY,bowlInside.y,s.SPD,dt)&mvTo(s.mZ,bowlInside.z,s.SPD,dt);if(ok)s.mieInBowl=true;}
    }
    if(s.step==7){
        if(!s.spoonInBowl){
            bool ok=mvTo(s.spX,bowlInside.x,s.SPD,dt)&mvTo(s.spY,bowlInside.y+0.2f,s.SPD,dt)&mvTo(s.spZ,bowlInside.z,s.SPD,dt);
            if(ok)s.spoonInBowl=true;
        }else if(s.spoonAngle<720.f)s.spoonAngle+=130.f*dt;
    }
}

int main(){
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    gWin=glfwCreateWindow(gW,gH,"Indomie Sim - Masak!",nullptr,nullptr);
    if(!gWin){glfwTerminate();return -1;}
    glfwMakeContextCurrent(gWin);glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(gWin,cbSize);
    glfwSetCursorPosCallback(gWin,cbMouse);
    glfwSetScrollCallback(gWin,cbScroll);
    glfwSetInputMode(gWin,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
    if(!gladLoadGL(glfwGetProcAddress)){glfwTerminate();return -1;}
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    Shader sh (rp("shaders/basic.vert").c_str(),rp("shaders/basic.frag").c_str());
    Shader wsh(rp("shaders/water.vert").c_str(),rp("shaders/water.frag").c_str());

    Model mKompor (rp("assets/models/kompor_gas/Gas_Stove.obj").c_str());
    Model mPanci  (rp("assets/models/panci/garnek.obj").c_str());
    Model mMangkuk(rp("assets/models/mangkuk/Mia_017662_12cBowl_64k.obj").c_str());
    Model mSendok (rp("assets/models/sendok/spoon.obj").c_str());
    Model mKitchen(rp("assets/models/kitchen/tihnika.obj").c_str());

    GLuint tPanci  =loadTex(rp("assets/models/panci/1.jpg").c_str());
    GLuint tSendok =loadTex(rp("assets/models/sendok/spoon_albedo.jpg").c_str());
    GLuint tBungkus=loadTex(rp("assets/textures/bungkus_indomie.png").c_str());
    GLuint tKering =loadTex(rp("assets/textures/mie_kering.png").c_str());
    GLuint tMiePan =loadTex(rp("assets/textures/masak_mie_dalam_panci.png").c_str());
    GLuint tJadi   =loadTex(rp("assets/textures/mie_yang_sudah_jadi.png").c_str());
    GLuint tBumbu1 =loadTex(rp("assets/textures/bumbu_1.png").c_str());
    GLuint tBumbu2 =loadTex(rp("assets/textures/bumbu_2.png").c_str());

    initPrimitives();

    // Water grid
    std::vector<float> pv;
    {const int G=8;const float SZ=0.5f,ST=SZ*2/G;
     for(int z=0;z<G;z++)for(int x=0;x<G;x++){
       float x0=-SZ+x*ST,x1=x0+ST,z0=-SZ+z*ST,z1=z0+ST;
       float u0=(float)x/G,u1=(float)(x+1)/G,v0=(float)z/G,v1=(float)(z+1)/G;
       auto a=[&](float px,float pz,float u,float v){pv.insert(pv.end(),{px,0,pz,0,1,0,u,v});};
       a(x0,z1,u0,v1);a(x1,z1,u1,v1);a(x0,z0,u0,v0);
       a(x1,z1,u1,v1);a(x1,z0,u1,v0);a(x0,z0,u0,v0);
    }}
    GLuint plVAO,plVBO;
    glGenVertexArrays(1,&plVAO);glGenBuffers(1,&plVBO);
    glBindVertexArray(plVAO);glBindBuffer(GL_ARRAY_BUFFER,plVBO);
    glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)(pv.size()*4),pv.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,0,32,(void*)0);glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,0,32,(void*)12);glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,0,32,(void*)24);glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    GLsizei plCnt=(GLsizei)(pv.size()/8);

    while(!glfwWindowShouldClose(gWin)){
        float now=(float)glfwGetTime();
        gDT=now-gLF;gLF=now;
        handleInput();updateAnim();

        glClearColor(0.06f,0.06f,0.09f,1);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        float asp=(float)gW/gH;
        auto V=gCam.getViewMatrix();
        auto P=gCam.getProjectionMatrix(asp);

        sh.use();
        sh.setMat4("uView",V);sh.setMat4("uProj",P);
        sh.setVec3("uLightPos",{1.5f,4.f,AZ+3.f});
        sh.setVec3("uViewPos",gCam.position);
        sh.setVec3("uLightColor",{1,1,1});

        // KITCHEN BACKGROUND
        {glm::mat4 M=glm::translate(glm::mat4(1),{0.f,AY-0.06f,AZ});
         M=glm::scale(M,scaleKitchen);
         drawModel(sh,mKitchen,M);}

        // MEJA
        {glm::mat4 M=glm::translate(glm::mat4(1),{0.f,AY,AZ});
         M=glm::scale(M,{12,.12f,8});
         drawCube(sh,M,{0.50f,0.36f,0.22f},false,0);}

        // KOMPOR
        {sh.setVec3("uLightColor",gCS.fireTint);
         glm::mat4 M=glm::translate(glm::mat4(1),posKompor);
         M=glm::scale(M,scaleKompor);
         drawModel(sh,mKompor,M);
         sh.setVec3("uLightColor",{1,1,1});}

        // PANCI (manual tex - no mtl)
        {glm::mat4 M=glm::translate(glm::mat4(1),posPanci);
         M=glm::scale(M,scalePanci);
         drawModelManual(sh,mPanci,M,tPanci);}

        // MANGKUK
        {glm::mat4 M=glm::translate(glm::mat4(1),posMangkuk);
         M=glm::scale(M,scaleMangkuk);
         drawModel(sh,mMangkuk,M);}

        // SENDOK
        {glm::mat4 M=glm::translate(glm::mat4(1),{gCS.spX,gCS.spY,gCS.spZ});
         if(gCS.spoonInBowl)
             M=glm::rotate(M,glm::radians(gCS.spoonAngle),{0.f,1.f,0.f});
         M=glm::rotate(M,glm::radians(-50.f),{0.f,0.f,1.f});
         M=glm::scale(M,scaleSendok);
         drawModelManual(sh,mSendok,M,tSendok);}

        // BUNGKUS (step 0-2)
        if(gCS.step<3){
            glm::mat4 M=glm::translate(glm::mat4(1),{-1.8f,TS+0.02f,AZ+0.5f});
            M=glm::rotate(M,glm::radians(10.f),{0,1,0});
            M=glm::scale(M,{1.1f,0.06f,1.5f});
            drawCube(sh,M,{1,1,1},true,tBungkus);
        }

        // MIE (step 3+)
        if(gCS.step>=3){
            GLuint mt=tKering;
            if(gCS.mieInBowl)mt=tJadi;
            else if(gCS.mieInPot)mt=tMiePan;
            float sxz=0.75f*gCS.mScale;
            glm::mat4 M=glm::translate(glm::mat4(1),{gCS.mX,gCS.mY,gCS.mZ});
            M=glm::scale(M,{sxz,0.13f,sxz});
            drawCube(sh,M,{1,1,1},true,mt);
        }

        // BUMBU QUAD billboard (step 3+, sebelum hilang)
        if(gCS.step>=3&&!gCS.bumbuGone){
            auto bb=[&](float x,float y,float z,GLuint t){
                float ya=atan2f(gCam.position.x-x,gCam.position.z-z);
                glm::mat4 M=glm::translate(glm::mat4(1),{x,y,z});
                M=glm::rotate(M,ya,{0,1,0});M=glm::scale(M,{0.55f,0.75f,1});
                drawQuad(sh,M,{1,1,1},true,t);
            };
            bb(gCS.b1X,gCS.b1Y,gCS.b1Z,tBumbu1);
            bb(gCS.b2X,gCS.b2Y,gCS.b2Z,tBumbu2);
        }

        // PARTIKEL BUMBU (step 5+)
        if(gCS.bumbuGone&&gCS.bumbuPartY>bowlInside.y+0.01f){
            float ya=atan2f(gCam.position.x-bowlInside.x,gCam.position.z-bowlInside.z);
            for(int i=0;i<6;i++){
                float ox=(i-2.5f)*0.07f,oz=(i%3-1)*0.05f;
                float py=gCS.bumbuPartY-(float)i*0.11f;
                if(py<bowlInside.y)continue;
                glm::mat4 M=glm::translate(glm::mat4(1),{bowlInside.x+ox,py,bowlInside.z+oz});
                M=glm::rotate(M,ya,{0,1,0});M=glm::scale(M,{0.10f,0.10f,1});
                drawQuad(sh,M,{0.85f,0.42f,0.08f},false,0);
            }
        }

        // API (step 1+, dimatikan step 7)
        if(gCS.renderFire){
            float fl=0.65f+0.35f*sinf(now*17)+0.10f*sinf(now*29);
            float ya=atan2f(gCam.position.x,gCam.position.z-AZ);
            glm::mat4 F=glm::translate(glm::mat4(1),{posKompor.x,TS+0.30f,posKompor.z});
            F=glm::rotate(F,ya,{0,1,0});F=glm::scale(F,{0.25f*fl,0.35f*fl,1});
            drawQuad(sh,F,{1.f,0.30f*fl,0.f},false,0);
        }

        // AIR MENDIDIH (step 2+)
        if(gCS.step>=2&&wsh.id){
            wsh.use();
            wsh.setMat4("uView",V);wsh.setMat4("uProj",P);
            wsh.setFloat("uTime",now);
            wsh.setVec3("uLightPos",{1.5f,4,AZ+3});
            wsh.setVec3("uViewPos",gCam.position);
            wsh.setVec3("uLightColor",{1,1,1});
            glm::mat4 WM=glm::translate(glm::mat4(1),potWater);
            WM=glm::scale(WM,{0.4f,1,0.4f});
            wsh.setMat4("uModel",WM);
            glDepthMask(GL_FALSE);
            glBindVertexArray(plVAO);glDrawArrays(GL_TRIANGLES,0,plCnt);
            glDepthMask(GL_TRUE);
            sh.use();
            sh.setMat4("uView",V);sh.setMat4("uProj",P);
            sh.setVec3("uLightPos",{1.5f,4,AZ+3});
            sh.setVec3("uViewPos",gCam.position);
            sh.setVec3("uLightColor",{1,1,1});
        }

        // UAP (step 2+)
        if(gCS.step>=2){
            float oX[]={0,.12f,-.12f,.06f,-.06f};
            float oZ[]={0,.06f,.10f,-.10f,-.06f};
            float ph[]={0,.6f,1.2f,1.8f,2.4f};
            float ya=atan2f(gCam.position.x,gCam.position.z-AZ);
            for(int i=0;i<5;i++){
                float cy=fmodf(now*0.75f+ph[i],2.5f);
                float br=0.5f+(1-cy/2.5f)*0.5f;
                float sz=0.07f+(cy/2.5f)*0.15f;
                glm::mat4 SM=glm::translate(glm::mat4(1),{oX[i],potWater.y+0.05f+cy,AZ+oZ[i]});
                SM=glm::rotate(SM,ya,{0,1,0});SM=glm::scale(SM,{sz,sz*1.6f,sz});
                drawQuad(sh,SM,{br,br,br},false,0);
            }
        }

        glfwSwapBuffers(gWin);glfwPollEvents();
    }

    destroyPrimitives();
    glDeleteVertexArrays(1,&plVAO);glDeleteBuffers(1,&plVBO);
    for(GLuint t:{tPanci,tSendok,tBungkus,tKering,tMiePan,tJadi,tBumbu1,tBumbu2})
        if(t)glDeleteTextures(1,&t);
    glfwDestroyWindow(gWin);glfwTerminate();
    return 0;
}
