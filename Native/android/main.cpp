#include "platform/xr.hpp"
#include <android/asset_manager.h>
#include <android_native_app_glue.h>
#include <android/window.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <aaudio/AAudio.h>

namespace {
using namespace height;
AAssetManager* assets=nullptr;
DataFile load(const std::string& path){
    AAsset* a=AAssetManager_open(assets,path.c_str(),AASSET_MODE_STREAMING);
    if(!a)return {};
    DataFile data(size_t(AAsset_getLength(a)));
    size_t read=0;
    while(read<data.size()){
        int n=AAsset_read(a,data.data()+read,data.size()-read);
        if(n<=0)break;
        read+=size_t(n);
    }
    AAsset_close(a);data.resize(read);return data;
}
struct Display {
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLConfig cfg=nullptr;
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface surface=EGL_NO_SURFACE;
    bool open(){
        display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if(display==EGL_NO_DISPLAY||!eglInitialize(display,nullptr,nullptr)||!eglBindAPI(EGL_OPENGL_ES_API))return false;
        const EGLint attr[]={
            EGL_SURFACE_TYPE,EGL_PBUFFER_BIT|EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,
            EGL_DEPTH_SIZE,0,EGL_STENCIL_SIZE,0,EGL_SAMPLES,0,EGL_NONE};
        EGLint count=0;
        if(!eglChooseConfig(display,attr,&cfg,1,&count)||count<1)return false;
        const EGLint format[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
        context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,format);
        const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};
        surface=eglCreatePbufferSurface(display,cfg,size);
        return context!=EGL_NO_CONTEXT&&surface!=EGL_NO_SURFACE&&eglMakeCurrent(display,surface,surface,context);
    }
    ~Display(){
        if(display==EGL_NO_DISPLAY)return;
        eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
        if(surface!=EGL_NO_SURFACE)eglDestroySurface(display,surface);
        if(context!=EGL_NO_CONTEXT)eglDestroyContext(display,context);
        eglTerminate(display);
    }
};
struct Speakers {
    AAudioStream* stream=nullptr;
    std::atomic<bool> restart{false};
    Audio* audio=nullptr;
    void open(Audio* mixer){
        audio=mixer;
        AAudioStreamBuilder* builder=nullptr;
        if(AAudio_createStreamBuilder(&builder)!=AAUDIO_OK)return;
        AAudioStreamBuilder_setDirection(builder,AAUDIO_DIRECTION_OUTPUT);
        AAudioStreamBuilder_setFormat(builder,AAUDIO_FORMAT_PCM_I16);
        AAudioStreamBuilder_setUsage(builder,AAUDIO_USAGE_GAME);
        AAudioStreamBuilder_setSampleRate(builder,48000);
        AAudioStreamBuilder_setChannelCount(builder,1);
        AAudioStreamBuilder_setPerformanceMode(builder,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
        AAudioStreamBuilder_setDataCallback(builder,[](AAudioStream*,void* user,void* out,int32_t frames) -> aaudio_data_callback_result_t {
            static_cast<Audio*>(user)->mix(static_cast<int16_t*>(out),frames);
            return AAUDIO_CALLBACK_RESULT_CONTINUE;
        },mixer);
        AAudioStreamBuilder_setErrorCallback(builder,[](AAudioStream*,void* user,aaudio_result_t){
            static_cast<Speakers*>(user)->restart.store(true);
        },this);
        auto result=AAudioStreamBuilder_openStream(builder,&stream);
        AAudioStreamBuilder_delete(builder);
        if(result==AAUDIO_OK)result=AAudioStream_requestStart(stream);
        if(result!=AAUDIO_OK)VT_LOG("Audio unavailable: %s",AAudio_convertResultToText(result));
    }
    void close(){
        if(stream){AAudioStream_requestStop(stream);AAudioStream_close(stream);stream=nullptr;}
    }
    void refresh(){if(restart.exchange(false)){close();open(audio);}}
    ~Speakers(){close();}
};
struct App {
    Game game;
    Services services;
    bool resumed=false;
    static void event(android_app* app,int32_t cmd){
        auto& self=*static_cast<App*>(app->userData);
        if(cmd==APP_CMD_RESUME)self.resumed=true;
        if(cmd==APP_CMD_PAUSE||cmd==APP_CMD_STOP||cmd==APP_CMD_TERM_WINDOW){
            self.resumed=false;
            if(self.game.s.phase==Live)self.game.pause();
        }
        self.services.audio.silence(!self.resumed);
    }
    static int32_t key(android_app* app,AInputEvent* e){
        if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_KEY&&AKeyEvent_getKeyCode(e)==AKEYCODE_BACK){
            auto& self=*static_cast<App*>(app->userData);
            if(AKeyEvent_getAction(e)==AKEY_EVENT_ACTION_UP)self.game.pause();
            return 1;
        }
        return 0;
    }
    bool pump(android_app* app,int timeout){
        int events=0;
        android_poll_source* source=nullptr;
        while(ALooper_pollOnce(timeout,nullptr,&events,reinterpret_cast<void**>(&source))>=0){
            if(source)source->process(app,source);
            if(app->destroyRequested)return false;
            timeout=0;
        }
        return !app->destroyRequested;
    }
    bool run(android_app* app){
        app->userData=this;app->onAppCmd=event;app->onInputEvent=key;
        auto& activity=*app->activity;assets=activity.assetManager;
        services.init(game,activity.externalDataPath?activity.externalDataPath:activity.internalDataPath);
        ANativeActivity_setWindowFlags(&activity,AWINDOW_FLAG_KEEP_SCREEN_ON,0);
        while(!resumed||!app->window)if(!pump(app,-1))return true;
        Display display;
        if(!display.open()){VT_LOG("EGL error 0x%x",eglGetError());return false;}
        VT_LOG("Renderer: %s",glGetString(GL_RENDERER));
        Renderer render;
        if(!render.init(load))return false;
        XRHost xr;
        if(!xr.init(activity.vm,activity.clazz,display.cfg))return false;
        Speakers speakers;
        if(services.audio.load(load))speakers.open(&services.audio);
        while(!game.exit&&pump(app,xr.running()?0:15)){
            if(!xr.poll(game))break;
            speakers.refresh();
            if(xr.running()&&!xr.frame(game,render,services))break;
        }
        render.release();
        return true;
    }
};
}
void android_main(android_app* app){
    JNIEnv* env=nullptr;
    JavaVM* vm=app->activity->vm;
    bool attached=vm->AttachCurrentThread(&env,nullptr)==JNI_OK;
    App self;
    if(!attached||!self.run(app))VT_LOG("Не удалось запустить OpenXR. Проверьте прошивку и доступ к VR.");
    if(!app->destroyRequested){
        ANativeActivity_finish(app->activity);
        while(self.pump(app,-1)){}
    }
    if(attached)vm->DetachCurrentThread();
}
