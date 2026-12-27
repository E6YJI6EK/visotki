#pragma once
#include "../platform/render.hpp"
#include <epoxy/egl.h>
#include <png.h>
#include <stdexcept>
#include <fstream>
#include <iterator>
#include <filesystem>
namespace height {
inline DataFile file(const std::string& n){
    std::ifstream in("Visotki/Assets/Visotki/Resources/Height/"+n,std::ios::binary);
    return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
}
struct Offscreen {
    EGLDisplay display;
    EGLSurface surface;
    EGLContext context;
    Renderer renderer;
    int width,height;
    Offscreen(int w=1280,int h=800):width(w),height(h){
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
        EGLint major,minor;
        if(!eglInitialize(display,&major,&minor))throw std::runtime_error("Run with EGL_PLATFORM=surfaceless");
        const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,
#if defined(VISOTKI_GLES)
            EGL_OPENGL_ES3_BIT,
#else
            EGL_OPENGL_BIT,
#endif
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_DEPTH_SIZE,24,
            EGL_SAMPLE_BUFFERS,1,EGL_SAMPLES,4,EGL_NONE};
        EGLConfig config;EGLint count;
        eglChooseConfig(display,attr,&config,1,&count);
        if(!count)throw std::runtime_error("Need a 4 sample offscreen config");
        const EGLint size[]={EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
        surface=eglCreatePbufferSurface(display,config,size);
#if defined(VISOTKI_GLES)
        eglBindAPI(EGL_OPENGL_ES_API);
        EGLint ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
#else
        eglBindAPI(EGL_OPENGL_API);
        EGLint ctx[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
#endif
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,ctx);
        if(!eglMakeCurrent(display,surface,surface,context))throw std::runtime_error("EGL context");
        VT_LOG("Offscreen: %s, %s",glGetString(GL_RENDERER),glGetString(GL_VERSION));
        if(!renderer.init(file))throw std::runtime_error("Shader init");
    }
    void capture(const std::string& name){
        std::vector<uint8_t> rgb(width*height*4);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,rgb.data());
        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL error");
        png_image p{};p.version=PNG_IMAGE_VERSION;p.format=PNG_FORMAT_RGBA;p.width=width;p.height=height;
        if(!png_image_write_to_file(&p,name.c_str(),false,rgb.data(),-width*4,nullptr))throw std::runtime_error(p.message);
        png_image_free(&p);
    }
    ~Offscreen(){
        renderer.release();eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
        eglDestroySurface(display,surface);eglDestroyContext(display,context);eglTerminate(display);
    }
};
}
