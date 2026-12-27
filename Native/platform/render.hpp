#pragma once
#include "../core/scene.hpp"
#ifdef __ANDROID__
#include <GLES3/gl3.h>
#include <android/log.h>
#define VT_LOG(...) __android_log_print(ANDROID_LOG_INFO,"Visotki",__VA_ARGS__)
#else
#include <epoxy/gl.h>
#define VT_LOG(...) do{std::fprintf(stderr,__VA_ARGS__);std::fputc('\n',stderr);}while(0)
#endif
namespace height {
using DataFile = std::vector<uint8_t>;
using FileLoader = DataFile(*)(const std::string&);
struct Fov {
    // Signed tangents. Can be asymmetric for a headset.
    float left=-1,right=1,down=-.625f,up=.625f;
    static Fov desktop(float aspect){float k=std::max(.685f,.964f/aspect);return {-aspect*k,aspect*k,-k,k};}
};
struct Buffer {
    GLuint vao=0,vbo=0,ibo=0;
    int count=0;
    void upload(const Batch& b,bool dynamic);
    void draw()const;
    void release();
};
struct Renderer {
    GLuint shader=0,letters=0,materials=0,shadow=0;
    Buffer scene,objects,glass,ui;
    int revision=-1;
    GLint locEye,locRight,locUp,locBack,locFrustum,locOutput;
    bool init(FileLoader loader);
    void release();
    void upload(const Yard& yard,int generation,const Batch& dynamic,const Batch& trans,const Batch& overlay);
    void render(Pose eye,Fov fov,int w,int h,bool srgbFramebuffer=false);
};
}
