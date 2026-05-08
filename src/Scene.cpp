#include "Scene.h"
#include <stb_image.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

GLuint gCubeVAO=0,gCubeVBO=0;
GLuint gQuadVAO=0,gQuadVBO=0;

static const float CUBE[]={
 -0.5f,-0.5f,-0.5f,0,0,-1,0,0, 0.5f,-0.5f,-0.5f,0,0,-1,1,0,
  0.5f, 0.5f,-0.5f,0,0,-1,1,1, 0.5f,0.5f,-0.5f,0,0,-1,1,1,
 -0.5f, 0.5f,-0.5f,0,0,-1,0,1,-0.5f,-0.5f,-0.5f,0,0,-1,0,0,
 -0.5f,-0.5f, 0.5f,0,0,1,0,0,  0.5f,-0.5f,0.5f,0,0,1,1,0,
  0.5f, 0.5f, 0.5f,0,0,1,1,1,  0.5f,0.5f,0.5f,0,0,1,1,1,
 -0.5f, 0.5f, 0.5f,0,0,1,0,1, -0.5f,-0.5f,0.5f,0,0,1,0,0,
 -0.5f, 0.5f, 0.5f,-1,0,0,1,0,-0.5f,0.5f,-0.5f,-1,0,0,1,1,
 -0.5f,-0.5f,-0.5f,-1,0,0,0,1,-0.5f,-0.5f,-0.5f,-1,0,0,0,1,
 -0.5f,-0.5f, 0.5f,-1,0,0,0,0,-0.5f,0.5f,0.5f,-1,0,0,1,0,
  0.5f, 0.5f, 0.5f,1,0,0,1,0,  0.5f,0.5f,-0.5f,1,0,0,1,1,
  0.5f,-0.5f,-0.5f,1,0,0,0,1,  0.5f,-0.5f,-0.5f,1,0,0,0,1,
  0.5f,-0.5f, 0.5f,1,0,0,0,0,  0.5f,0.5f,0.5f,1,0,0,1,0,
 -0.5f,-0.5f,-0.5f,0,-1,0,0,1, 0.5f,-0.5f,-0.5f,0,-1,0,1,1,
  0.5f,-0.5f, 0.5f,0,-1,0,1,0, 0.5f,-0.5f,0.5f,0,-1,0,1,0,
 -0.5f,-0.5f, 0.5f,0,-1,0,0,0,-0.5f,-0.5f,-0.5f,0,-1,0,0,1,
 -0.5f, 0.5f,-0.5f,0,1,0,0,1,  0.5f,0.5f,-0.5f,0,1,0,1,1,
  0.5f, 0.5f, 0.5f,0,1,0,1,0,  0.5f,0.5f,0.5f,0,1,0,1,0,
 -0.5f, 0.5f, 0.5f,0,1,0,0,0, -0.5f,0.5f,-0.5f,0,1,0,0,1
};
static const float QUAD[]={
 -0.5f,-0.5f,0,0,0,1,0,0, 0.5f,-0.5f,0,0,0,1,1,0,
  0.5f, 0.5f,0,0,0,1,1,1, 0.5f,0.5f,0,0,0,1,1,1,
 -0.5f, 0.5f,0,0,0,1,0,1,-0.5f,-0.5f,0,0,0,1,0,0
};

static void makeVAO(GLuint& vao,GLuint& vbo,const float* d,int sz){
    glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,sz,d,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*4,(void*)0);glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*4,(void*)(3*4));glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*4,(void*)(6*4));glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void initPrimitives(){
    makeVAO(gCubeVAO,gCubeVBO,CUBE,sizeof(CUBE));
    makeVAO(gQuadVAO,gQuadVBO,QUAD,sizeof(QUAD));
}
void destroyPrimitives(){
    glDeleteVertexArrays(1,&gCubeVAO);glDeleteBuffers(1,&gCubeVBO);
    glDeleteVertexArrays(1,&gQuadVAO);glDeleteBuffers(1,&gQuadVBO);
}

GLuint loadTex(const char* path){
    int w,h,ch;stbi_set_flip_vertically_on_load(true);
    unsigned char* d=stbi_load(path,&w,&h,&ch,0);
    if(!d){std::cerr<<"[tex] fail: "<<path<<"\n";return 0;}
    GLenum fmt=(ch==4?GL_RGBA:ch==1?GL_RED:GL_RGB);
    GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    glTexImage2D(GL_TEXTURE_2D,0,fmt,w,h,0,fmt,GL_UNSIGNED_BYTE,d);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    stbi_image_free(d);return id;
}

static void setTex(Shader& sh,bool assimp,bool manual,GLuint tex){
    sh.setBool("uUseAssimpTexture",assimp);
    sh.setBool("uUseTexture",manual);
    if(manual&&tex){glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);sh.setInt("uTexture",0);}
}

void drawCube(Shader& sh,const glm::mat4& M,const glm::vec3& col,bool useTex,GLuint tex){
    sh.setMat4("uModel",M);setTex(sh,false,useTex,tex);sh.setVec3("uObjectColor",col);
    glBindVertexArray(gCubeVAO);glDrawArrays(GL_TRIANGLES,0,36);
}
void drawQuad(Shader& sh,const glm::mat4& M,const glm::vec3& col,bool useTex,GLuint tex){
    sh.setMat4("uModel",M);setTex(sh,false,useTex,tex);sh.setVec3("uObjectColor",col);
    glBindVertexArray(gQuadVAO);glDrawArrays(GL_TRIANGLES,0,6);
}
