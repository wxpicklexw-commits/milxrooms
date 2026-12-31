#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct Vertex { glm::vec3 p; glm::vec3 n; glm::vec3 c; };
struct Cube { glm::vec3 p; glm::vec3 s; glm::vec3 c; };

static const char* vertexSource = R"GLSL(#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec3 aColor;
uniform mat4 uViewProjection;
out vec3 vWorld;
out vec3 vNormal;
out vec3 vColor;
void main(){ vWorld=aPosition; vNormal=aNormal; vColor=aColor; gl_Position=uViewProjection*vec4(aPosition,1.0); }
)GLSL";

static const char* fragmentSource = R"GLSL(#version 330 core
in vec3 vWorld;
in vec3 vNormal;
in vec3 vColor;
uniform vec3 uEye;
uniform float uTime;
uniform float uExposure;
uniform int uPhase;
out vec4 FragColor;
float hash(vec3 p){ p=fract(p*.1031); p+=dot(p,p.yxz+33.33); return fract((p.x+p.y)*p.z); }
void main(){
 vec3 n=normalize(vNormal);
 vec3 lightDir=normalize(vec3(-.35,.92,.22));
 float diffuse=max(dot(n,lightDir),0.0);
 float distanceToEye=length(vWorld-uEye);
 float noise=hash(floor(vWorld*7.0)+floor(uTime*1.7))-.5;
 float flicker=1.0;
 if(uPhase>=2) flicker=.91+.09*sin(uTime*43.0)+.025*sin(uTime*7.0);
 vec3 base=vColor*(.31+diffuse*.54)*flicker;
 float damp= smoothstep(0.0,1.0,noise*.24+.12);
 base*=1.0-damp*.22;
 float fog=1.0-exp(-distanceToEye*.018);
 vec3 fogColor=uPhase<2?vec3(.018,.022,.028):vec3(.19,.17,.105);
 base=mix(base,fogColor,clamp(fog,0.0,.84));
 FragColor=vec4(base*uExposure,1.0);
}
)GLSL";

static const char* postVertexSource = R"GLSL(#version 330 core
out vec2 uv;
void main(){
 vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
 uv=p;
 gl_Position=vec4(p*2.0-1.0,0.0,1.0);
}
)GLSL";
static const char* postFragmentSource = R"GLSL(#version 330 core
in vec2 uv;
out vec4 FragColor;
uniform sampler2D uScene;
uniform vec2 uResolution;
uniform float uTime;
uniform float uExposure;
uniform int uNote;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
void main(){
 vec2 p=uv;
 vec2 centered=p-.5;
 float vignette=1.0-smoothstep(.28,.78,length(centered));
 float ca=.0012+length(centered)*.0024;
 vec3 col;
 col.r=texture(uScene,p+vec2(ca,0)).r;
 col.g=texture(uScene,p).g;
 col.b=texture(uScene,p-vec2(ca,0)).b;
 float grain=(hash(floor(p*uResolution+uTime*31.0))-.5)*.035;
 float scan=sin(p.y*uResolution.y*1.7)*.006;
 col=(col+grain+scan)*(.72+.28*vignette);
 col=vec3(1.0)-exp(-col*uExposure);
 col=pow(max(col,vec3(0)),vec3(.94));
 if(uNote==1){
  vec2 q=(p-.5)*vec2(uResolution.x/uResolution.y,1.0);
  vec2 paperSize=vec2(.36,.39);
  float inside=step(abs(q.x),paperSize.x)*step(abs(q.y),paperSize.y);
  vec3 paper=vec3(.72,.66,.51);
  float fibers=(hash(floor((q+1.0)*uResolution*.75))-.5)*.035;
  paper+=fibers;
  float edge=1.0-smoothstep(.0,.018,min(paperSize.x-abs(q.x),paperSize.y-abs(q.y)));
  float lineY=fract((q.y+paperSize.y)*19.0);
  float writing=step(.91,lineY)*step(abs(q.x),paperSize.x*.78)*step(abs(q.y),paperSize.y*.83);
  float title=step(abs(q.y-paperSize.y*.76),.009)*step(abs(q.x),paperSize.x*.52);
  float ink=max(writing*.25,title*.75);
  vec3 inkColor=vec3(.16,.13,.10);
  col=mix(col,vec3(.025,.022,.018),inside*.25);
  col=mix(col,paper,inside*(1.0-edge*.12));
  col=mix(col,inkColor,inside*ink);
 }
 FragColor=vec4(col,1.0);
}
)GLSL";
static GLuint makeShader(GLenum type,const char* source){
 GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s);
 GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){ char log[4096]{}; glGetShaderInfoLog(s,sizeof(log),nullptr,log); std::fprintf(stderr,"%s\n",log); }
 return s;
}
static GLuint makeProgram(){
 GLuint v=makeShader(GL_VERTEX_SHADER,vertexSource), f=makeShader(GL_FRAGMENT_SHADER,fragmentSource);
 GLuint p=glCreateProgram(); glAttachShader(p,v); glAttachShader(p,f); glLinkProgram(p); glDeleteShader(v); glDeleteShader(f);
 GLint ok=0; glGetProgramiv(p,GL_LINK_STATUS,&ok); if(!ok){char log[4096]{};glGetProgramInfoLog(p,sizeof(log),nullptr,log);std::fprintf(stderr,"%s\n",log);}
 return p;
}
static GLuint makePostProgram(){
 GLuint v=makeShader(GL_VERTEX_SHADER,postVertexSource),f=makeShader(GL_FRAGMENT_SHADER,postFragmentSource);
 GLuint p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);glDeleteShader(v);glDeleteShader(f);
 GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[4096]{};glGetProgramInfoLog(p,sizeof(log),nullptr,log);std::fprintf(stderr,"%s\\n",log);}
 return p;
}
static void addQuad(std::vector<Vertex>& out,glm::vec3 a,glm::vec3 b,glm::vec3 c,glm::vec3 d,glm::vec3 n,glm::vec3 color){
 out.push_back({a,n,color});out.push_back({b,n,color});out.push_back({c,n,color});
 out.push_back({a,n,color});out.push_back({c,n,color});out.push_back({d,n,color});
}
static void addCube(std::vector<Vertex>& v,const Cube& b){
 glm::vec3 h=b.s*.5f,p=b.p,c=b.c;
 addQuad(v,p+glm::vec3(-h.x,-h.y,h.z),p+glm::vec3(h.x,-h.y,h.z),p+glm::vec3(h.x,h.y,h.z),p+glm::vec3(-h.x,h.y,h.z),{0,0,1},c);
 addQuad(v,p+glm::vec3(h.x,-h.y,-h.z),p+glm::vec3(-h.x,-h.y,-h.z),p+glm::vec3(-h.x,h.y,-h.z),p+glm::vec3(h.x,h.y,-h.z),{0,0,-1},c*.88f);
 addQuad(v,p+glm::vec3(-h.x,-h.y,-h.z),p+glm::vec3(-h.x,-h.y,h.z),p+glm::vec3(-h.x,h.y,h.z),p+glm::vec3(-h.x,h.y,-h.z),{-1,0,0},c*.82f);
 addQuad(v,p+glm::vec3(h.x,-h.y,h.z),p+glm::vec3(h.x,-h.y,-h.z),p+glm::vec3(h.x,h.y,-h.z),p+glm::vec3(h.x,h.y,h.z),{1,0,0},c*.9f);
 addQuad(v,p+glm::vec3(-h.x,h.y,h.z),p+glm::vec3(h.x,h.y,h.z),p+glm::vec3(h.x,h.y,-h.z),p+glm::vec3(-h.x,h.y,-h.z),{0,1,0},c*1.08f);
 addQuad(v,p+glm::vec3(-h.x,-h.y,-h.z),p+glm::vec3(h.x,-h.y,-h.z),p+glm::vec3(h.x,-h.y,h.z),p+glm::vec3(-h.x,-h.y,h.z),{0,-1,0},c*.72f);
}
static void buildRoom(std::vector<Vertex>& v){
 const glm::vec3 wall(.47f,.40f,.22f), carpet(.25f,.22f,.12f), ceiling(.36f,.33f,.23f);
 addCube(v,{{0,-.16f,0},{34,.3f,34},carpet});
 addCube(v,{{0,3.3f,0},{34,.25f,34},ceiling});
 addCube(v,{{0,1.55f,-17},{34,3.1f,.25f},wall});
 addCube(v,{{0,1.55f,17},{34,3.1f,.25f},wall});
 addCube(v,{{-17,1.55f,0},{.25f,3.1f,34},wall});
 addCube(v,{{17,1.55f,0},{.25f,3.1f,34},wall});
 for(int i=-2;i<=2;i++){
  float x=i*5.5f;
  addCube(v,{{x,3.12f,0},{2.0f,.10f,8.0f},{.72f,.68f,.48f}});
  addCube(v,{{x,3.02f,0},{.14f,.08f,8.2f},{.20f,.19f,.14f}});
 }
 for(int i=0;i<12;i++){
  float x=-13.0f+(i%4)*8.6f,z=-12.0f+(i/4)*11.0f;
  addCube(v,{{x,.03f,z},{1.1f,.05f,1.4f},{.35f,.28f,.16f}});
 }
 addCube(v,{{-4,.5f,-7},{1.2f,1.0f,.7f},{.24f,.23f,.18f}});
 addCube(v,{{5,.9f,5},{.18f,1.8f,.18f},{.30f,.26f,.17f}});
 addCube(v,{{5,1.8f,5},{1.4f,.18f,.18f},{.30f,.26f,.17f}});
}
static void buildRoad(std::vector<Vertex>& v){
 addCube(v,{{0,-.25f,-20},{80,.5f,180},{.045f,.052f,.06f}});
 addCube(v,{{0,2.0f,32},{2.6f,4.0f,2.0f},{.035f,.04f,.045f}});
 addCube(v,{{-1.3f,1.4f,31.0f},{.08f,1.1f,.06f},{.12f,.13f,.14f}});
 for(int i=0;i<16;i++) addCube(v,{{0,.01f,22.0f-i*9.0f},{.12f,.025f,3.4f},{.55f,.55f,.49f}});
 for(int side=-1;side<=1;side+=2){
  for(int i=0;i<8;i++) addCube(v,{{side*7.5f,1.0f,15.0f-i*20.0f},{.22f,2.0f,.22f},{.035f,.04f,.04f}});
 }
}
static void buildScene(std::vector<Vertex>& v,int phase){
 if(phase<2) buildRoad(v); else buildRoom(v);
}
static void text(GLFWwindow* w,const char* s){ glfwSetWindowTitle(w,s); }

int main(){
 if(!glfwInit()) return 1;
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 glfwWindowHint(GLFW_SAMPLES,4);
 GLFWwindow* window=glfwCreateWindow(1600,900,"MILXROOMS",nullptr,nullptr);
 if(!window){glfwTerminate();return 2;}
 glfwMakeContextCurrent(window);glfwSwapInterval(1);
 glewExperimental=GL_TRUE;if(glewInit()!=GLEW_OK){glfwTerminate();return 3;}
 glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glEnable(GL_MULTISAMPLE);
 GLuint program=makeProgram(),postProgram=makePostProgram(),vao=0,vbo=0,postVao=0,sceneFbo=0,sceneColor=0,sceneDepth=0;glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
 std::vector<Vertex> vertices;buildScene(vertices,0);\n glGenVertexArrays(1,&postVao);glGenFramebuffers(1,&sceneFbo);glGenTextures(1,&sceneColor);glGenRenderbuffers(1,&sceneDepth);
 glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,p));glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,n));glEnableVertexAttribArray(1);
 glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,c));glEnableVertexAttribArray(2);
 glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
 double lastX=800,lastY=450;bool first=true;float yaw=-90,pitch=0;glm::vec3 eye(0,1.55f,27);
 float clock=0,phaseTime=0;int phase=0;bool note=false,mouseLook=true;float crash=0;
 auto rebuild=[&](){vertices.clear();buildScene(vertices,phase);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);};
 double last=glfwGetTime();
 while(!glfwWindowShouldClose(window)){
  double now=glfwGetTime();float dt=std::min(float(now-last),.05f);last=now;clock+=dt;phaseTime+=dt;
  if(phase==0&&phaseTime>34){phase=1;phaseTime=0;crash=1;rebuild();}
  if(phase==1&&phaseTime>5){phase=2;phaseTime=0;eye={0,1.55f,12};yaw=-90;pitch=0;rebuild();}
  if(phase==2&&phaseTime>28){phase=3;phaseTime=0;}
  if(phase==3&&phaseTime>32){phase=4;phaseTime=0;}
  if(phase==4&&phaseTime>38){phase=5;phaseTime=0;}
  if(phase==0) text(window,"MILXROOMS | REC 00:00:34 | DASHCAM");
  if(phase==1) text(window,"MILXROOMS | SIGNAL LOST");
  if(phase==2) text(window,"MILXROOMS | RECOVERED FOOTAGE | LEVEL 0");
  if(phase>=3) text(window,note?"MILXROOMS | FIELD NOTE":"MILXROOMS | RECOVERED FOOTAGE");
  if(phase>=2){
   if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS){glfwSetWindowShouldClose(window,1);}
   if(glfwGetKey(window,GLFW_KEY_E)==GLFW_PRESS&&phase>=3) note=!note;
   double x,y;glfwGetCursorPos(window,&x,&y);if(first){lastX=x;lastY=y;first=false;}
   float dx=float(x-lastX)*.075f,dy=float(lastY-y)*.075f;lastX=x;lastY=y;
   yaw+=dx;pitch=std::clamp(pitch+dy,-82.0f,82.0f);
   glm::vec3 forward(cos(glm::radians(yaw))*cos(glm::radians(pitch)),sin(glm::radians(pitch)),sin(glm::radians(yaw))*cos(glm::radians(pitch)));
   glm::vec3 right=glm::normalize(glm::cross(forward,glm::vec3(0,1,0)));
   float speed=glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS?5.0f:2.7f;
   if(!note){if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)eye+=forward*speed*dt;if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)eye-=forward*speed*dt;if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)eye-=right*speed*dt;if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)eye+=right*speed*dt;}
   eye.y=std::clamp(eye.y,1.15f,2.0f);
  }
  int width,height;glfwGetFramebufferSize(window,&width,&height);\n glBindFramebuffer(GL_FRAMEBUFFER,sceneFbo);glBindTexture(GL_TEXTURE_2D,sceneColor);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,width,height,0,GL_RGBA,GL_FLOAT,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sceneColor,0);glBindRenderbuffer(GL_RENDERBUFFER,sceneDepth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,sceneDepth);\n glViewport(0,0,width,height);
  if(phase==1){float a=std::clamp(phaseTime/1.0f,0.0f,1.0f);glClearColor(.01f*(1-a),.012f*(1-a),.015f*(1-a),1);}else glClearColor(.035f,.032f,.025f,1);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  if(phase!=1){
   glm::vec3 forward(cos(glm::radians(yaw))*cos(glm::radians(pitch)),sin(glm::radians(pitch)),sin(glm::radians(yaw))*cos(glm::radians(pitch)));
   float sway=phase>=2?sin(float(now)*1.7f)*.018f:0.0f;
   glm::mat4 view=glm::lookAt(eye+glm::vec3(sway,0,0),eye+forward+glm::vec3(sway,0,0),glm::vec3(0,1,0));
   glm::mat4 projection=glm::perspective(glm::radians(phase>=2?76.0f:68.0f),float(width)/std::max(height,1),.05f,180.0f);
   glUseProgram(program);glUniformMatrix4fv(glGetUniformLocation(program,"uViewProjection"),1,GL_FALSE,&(projection*view)[0][0]);
   glUniform3fv(glGetUniformLocation(program,"uEye"),1,&eye[0]);glUniform1f(glGetUniformLocation(program,"uTime"),float(now));glUniform1f(glGetUniformLocation(program,"uExposure"),phase>=2?1.0f:.72f);glUniform1i(glGetUniformLocation(program,"uPhase"),phase);
   glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,(GLsizei)vertices.size());
  }
  glBindFramebuffer(GL_FRAMEBUFFER,0);glDisable(GL_DEPTH_TEST);glUseProgram(postProgram);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,sceneColor);glUniform1i(glGetUniformLocation(postProgram,"uScene"),0);glUniform2f(glGetUniformLocation(postProgram,"uResolution"),float(width),float(height));glUniform1f(glGetUniformLocation(postProgram,"uTime"),float(now));glUniform1f(glGetUniformLocation(postProgram,"uExposure"),phase>=2?1.12f:.88f);glUniform1i(glGetUniformLocation(postProgram,"uNote"),note?1:0);glBindVertexArray(postVao);glDrawArrays(GL_TRIANGLES,0,3);glEnable(GL_DEPTH_TEST);\n  glfwSwapBuffers(window);glfwPollEvents();
 }
 glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);glDeleteVertexArrays(1,&postVao);glDeleteTextures(1,&sceneColor);glDeleteRenderbuffers(1,&sceneDepth);glDeleteFramebuffers(1,&sceneFbo);glDeleteProgram(postProgram);glDeleteProgram(program);glfwDestroyWindow(window);glfwTerminate();return 0;
}
