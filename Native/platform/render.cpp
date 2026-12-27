#include "render.hpp"
#include <cstddef>
namespace height {
#if defined(__ANDROID__) || defined(VISOTKI_GLES)
static const char* header="#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n";
#else
static const char* header="#version 330 core\n";
#endif
static const char* vs=R"(
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color;
layout(location=3) in vec3 surface;
uniform vec3 eye,rightAxis,upAxis,backAxis;
uniform vec4 frustum;
out vec3 localPos;
out vec3 N;
out vec4 tint;
out vec2 uv;
flat out int kind;
void main(){
    vec3 dp=position-eye;
    vec3 v=vec3(dot(dp,rightAxis),dot(dp,upAxis),-dot(dp,backAxis));
    vec2 span=vec2(frustum.y-frustum.x,frustum.w-frustum.z);
    vec2 center=vec2(frustum.y+frustum.x,frustum.w+frustum.z);
    const float zNear=.035,zFar=150.;
    gl_Position=vec4((2.*v.xy-center*v.z)/span,
        ((zFar+zNear)*v.z-2.*zFar*zNear)/(zFar-zNear),v.z);
    N=normal;localPos=position;tint=color;uv=surface.xy;kind=int(surface.z+.5);
}
)";
static const char* fs=R"(
in vec3 localPos;
in vec3 N;
in vec4 tint;
in vec2 uv;
flat in int kind;
uniform sampler2D letters,materials,shadows;
uniform vec3 eye;
uniform int linearOutput;
out vec4 fragColor;
const vec3 sun=vec3(.46227,.82548,.32194);
float sunlit(vec3 p){
    vec2 q=(p.xz-vec2(.56,.39)*p.y-vec2(6.,-7.))/52.+.5;
    float h=(p.y+.048)*.03125;
    vec2 tex=q*2048.-.5; vec2 blend=fract(tex);
    ivec2 ij=ivec2(clamp(floor(tex),vec2(0.),vec2(2046.)));
    vec4 blockers=vec4(texelFetch(shadows,ij,0).r,texelFetch(shadows,ij+ivec2(1,0),0).r,
                       texelFetch(shadows,ij+ivec2(0,1),0).r,texelFetch(shadows,ij+ivec2(1),0).r);
    vec4 samples=step(blockers,vec4(h));
    return mix(mix(samples.x,samples.y,blend.x),mix(samples.z,samples.w,blend.x),blend.y);
}
vec3 skyColor(vec3 ray){
    vec3 sky=mix(vec3(.82,.93,.98),vec3(.22,.58,.91),pow(clamp(ray.y*1.35,0.,1.),.68));
    vec2 cloud=ray.xz*.19/max(.14,ray.y+.08);
    float noise=texture(materials,cloud).a*.74+texture(materials,cloud*2.7+.3).a*.26;
    float bright=pow(max(0.,dot(ray,sun)),12.);
    sky=mix(sky,vec3(.99,.998,1.),smoothstep(.41,.72,noise)*.87);
    return sky+vec3(.26,.22,.15)*bright;
}
void main(){
    vec3 n=normalize(N);
    vec3 ray=localPos-eye;
    vec3 view=-normalize(ray);
    vec3 c=tint.rgb;
    float a=tint.a;
    if(kind==13&&dot(view,n)>0.0)discard;
    if(kind==10){a*=texture(letters,uv).r; if(a<.10)discard;}
    else if(kind==11) a*=pow(max(0.,1.-length(uv*2.-1.)),1.37);
    else if(kind==8) c=skyColor(-view);
    else if(kind<7||kind==12){
        vec4 mat=texture(materials,uv*.55);
        float glint=0.;
        if(kind==1){
            float grain=texture(materials,uv*2.65).r;
            c*=.81+mat.r*.22+grain*.16;
            c*=1.-.07*smoothstep(.467,.5,abs(fract(uv.x/3.)-.5));
        }
        if(kind==2)c*=.54+.81*texture(materials,uv*vec2(.63,1.24)).g;
        if(kind==3)c*=.94+.115*mat.b;
        if(kind==5)c*=.89+.11*smoothstep(-1.,1.,sin(uv.y*241.+uv.x*18.85));
        if(kind==12)c*=.95+.10*texture(materials,uv*4.).r;
        float diffuse=max(0.,dot(n,sun));
        float vis=sunlit(localPos);
        vec3 hemi=mix(vec3(.43,.47,.56),vec3(.83,.91,1.),n.y*.5+.5);
        vec3 direct=vec3(.48,.425,.30)*(diffuse*.87+.13)*vis;
        if(kind==3||kind==0||kind==6) {
            glint=pow(max(dot(n,normalize(sun+view)),0.),36.)*(.06+.39*vis);
            glint+=pow(1.-clamp(abs(dot(n,view)),0.,1.),3.)*.075;
        }
        if(kind==6){
            c+=vec3(.07,.12,.17)*smoothstep(-.4,.15,reflect(-view,n).y);
            c*=.91+.18*mat.r;
        }
        c=c*(hemi*.91+direct)+glint;
        c=mix(c,vec3(.66,.80,.89),min(.32,length(ray)*.0048));
    }
    if(linearOutput!=0)c=pow(max(c,vec3(0.)),vec3(2.2));
    fragColor=vec4(c,a);
}
)";
static GLuint compileStage(GLenum type,const char* src){
    const char* lines[]={header,src};
    GLuint s=glCreateShader(type);
    glShaderSource(s,2,lines,nullptr);glCompileShader(s);
    GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char log[4096]{};glGetShaderInfoLog(s,sizeof(log),nullptr,log);
        VT_LOG("Shader compile error: %s",log);glDeleteShader(s);return 0;
    }
    return s;
}
static GLuint texture(int w,int h,const void* bytes,bool font){
    GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,font?GL_CLAMP_TO_EDGE:GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,font?GL_CLAMP_TO_EDGE:GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D,0,font?GL_R8:GL_RGBA8,w,h,0,font?GL_RED:GL_RGBA,GL_UNSIGNED_BYTE,bytes);
    glGenerateMipmap(GL_TEXTURE_2D);return id;
}
bool Renderer::init(FileLoader loader){
    GLuint a=compileStage(GL_VERTEX_SHADER,vs),b=compileStage(GL_FRAGMENT_SHADER,fs);
    if(!a||!b)return false;
    shader=glCreateProgram();glAttachShader(shader,a);glAttachShader(shader,b);
    glLinkProgram(shader);glDeleteShader(a);glDeleteShader(b);
    GLint ok;glGetProgramiv(shader,GL_LINK_STATUS,&ok);
    if(!ok){
        char log[2048]{};glGetProgramInfoLog(shader,sizeof(log),nullptr,log);
        VT_LOG("Shader link error: %s",log);return false;
    }
    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader,"letters"),0);
    glUniform1i(glGetUniformLocation(shader,"materials"),1);
    glUniform1i(glGetUniformLocation(shader,"shadows"),2);
    locEye=glGetUniformLocation(shader,"eye");locRight=glGetUniformLocation(shader,"rightAxis");
    locUp=glGetUniformLocation(shader,"upAxis");locBack=glGetUniformLocation(shader,"backAxis");
    locFrustum=glGetUniformLocation(shader,"frustum");locOutput=glGetUniformLocation(shader,"linearOutput");
    auto mask=loader("letters.bytes"),tile=loader("materials.bytes");
    if(mask.size()!=1536*1024 || tile.size()!=512*512*4){
        VT_LOG("Render resources missing");return false;
    }
    letters=texture(1536,1024,mask.data(),true); materials=texture(512,512,tile.data(),false);
    glGenTextures(1,&shadow);glBindTexture(GL_TEXTURE_2D,shadow);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    return true;
}
void Buffer::upload(const Batch& b,bool dynamic){
    count=int(b.i.size());if(!count)return;
    if(!vao){
        glGenVertexArrays(1,&vao);glBindVertexArray(vao);
        glGenBuffers(1,&vbo);glGenBuffers(1,&ibo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
        for(int i=0;i<4;i++)glEnableVertexAttribArray(i);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,n));
        glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Vertex),(void*)offsetof(Vertex,color));
        glVertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,u));
    }else{
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    }
    glBufferData(GL_ARRAY_BUFFER,b.v.size()*sizeof(Vertex),b.v.data(),dynamic?GL_STREAM_DRAW:GL_STATIC_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,b.i.size()*4,b.i.data(),dynamic?GL_STREAM_DRAW:GL_STATIC_DRAW);
    glBindVertexArray(0);
}
void Buffer::draw()const{
    if(!count)return;
    glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);
}
void Buffer::release(){
    glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ibo);glDeleteVertexArrays(1,&vao);
    *this={};
}
void Renderer::upload(const Yard& yard,int gen,const Batch& dynamic,const Batch& trans,const Batch& overlay){
    if(revision!=gen){
        revision=gen;scene.upload(yard.fixed,false);
        // R16F is guaranteed on OpenGL ES 3.0. Depth quantization remains below one cm.
        std::vector<float> depth(yard.shadow.texels.size());
        for(size_t i=0;i<depth.size();i++)depth[i]=yard.shadow.texels[i]*(1.f/65536);
        glBindTexture(GL_TEXTURE_2D,shadow);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R16F,shadowSize,shadowSize,0,GL_RED,GL_FLOAT,depth.data());
    }
    objects.upload(dynamic,true);glass.upload(trans,true);ui.upload(overlay,true);
}
void Renderer::render(Pose eye,Fov f,int w,int h,bool srgbFramebuffer){
    glViewport(0,0,w,h);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LEQUAL);glDisable(GL_BLEND);
#if !defined(__ANDROID__) && !defined(VISOTKI_GLES)
    if(srgbFramebuffer)glEnable(GL_FRAMEBUFFER_SRGB);else glDisable(GL_FRAMEBUFFER_SRGB);
#endif
    glClearColor(.40f,.69f,.93f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(shader);
    glUniform3f(locEye,eye.p.x,eye.p.y,eye.p.z);glUniform3f(locRight,eye.r.x,eye.r.y,eye.r.z);
    glUniform3f(locUp,eye.u.x,eye.u.y,eye.u.z);glUniform3f(locBack,eye.b.x,eye.b.y,eye.b.z);
    glUniform4f(locFrustum,f.left,f.right,f.down,f.up);glUniform1i(locOutput,srgbFramebuffer?1:0);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,letters);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,materials);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,shadow);
    scene.draw();objects.draw();
    glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glass.draw();glDisable(GL_DEPTH_TEST);ui.draw();glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);glBindVertexArray(0);glActiveTexture(GL_TEXTURE0);
}
void Renderer::release(){
    scene.release();objects.release();glass.release();ui.release();
    GLuint tex[]={letters,materials,shadow};glDeleteTextures(3,tex);glDeleteProgram(shader);
    *this={};
}
}
