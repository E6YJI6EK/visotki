#include "xr.hpp"
#include <SDL2/SDL.h>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <map>
#include <memory>

namespace {
using namespace height;
namespace fs=std::filesystem;
fs::path resourceRoot;
DataFile load(const std::string& path){
    std::ifstream f(resourceRoot/path,std::ios::binary|std::ios::ate);
    if(!f)return {};
    auto n=f.tellg();if(n<=0)return {};
    DataFile v(static_cast<size_t>(n));f.seekg(0);
    if(!f.read(reinterpret_cast<char*>(v.data()),n))return {};
    return v;
}
std::string dataHome(){
    if(auto dir=std::getenv("XDG_DATA_HOME"))if(*dir)return std::string(dir)+"/Visotki";
    if(auto home=std::getenv("HOME"))return std::string(home)+"/.local/share/Visotki";
    return {};
}
struct Window {
    SDL_Window* window=nullptr;
    SDL_GLContext context=nullptr;
    SDL_AudioDeviceID sound=0;
    bool relative=false;
    bool open(bool vr,bool test){
        if(test){
            SDL_setenv("SDL_VIDEODRIVER","offscreen",1);SDL_setenv("SDL_AUDIODRIVER","dummy",1);
        }else if(vr){
            SDL_setenv("SDL_VIDEODRIVER","x11",1);SDL_setenv("SDL_VIDEO_X11_FORCE_EGL","0",1);
        }
        if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)!=0)return false;
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,vr?4:3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,vr?5:3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
        int w=test?640:vr?1024:1440,h=test?400:vr?640:900;
        SDL_Rect area{};
        if(!test&&SDL_GetDisplayUsableBounds(0,&area)==0&&area.w>0&&area.h>0){
            float k=std::min({(area.w-36)/float(w),(area.h-84)/float(h),1.f});
            w=int(w*k);h=int(h*k);
        }
        uint32_t flags=SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI;
        if(test)flags|=SDL_WINDOW_HIDDEN;
        for(int samples:{4,0}){
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS,samples!=0);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES,samples);
            window=SDL_CreateWindow(vr?"Высота  /  OpenXR":"Высота  /  Работы на высоте",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,w,h,flags);
            if(window){
                context=SDL_GL_CreateContext(window);
                if(context)break;
                SDL_DestroyWindow(window);window=nullptr;
            }
        }
        if(!context)return false;
        SDL_GL_SetSwapInterval(vr||test?0:1);
        auto pixels=load("icon.rgba");
        if(pixels.size()==128*128*4){
            SDL_Surface* icon=SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(),128,128,32,512,SDL_PIXELFORMAT_RGBA32);
            if(icon){SDL_SetWindowIcon(window,icon);SDL_FreeSurface(icon);}
        }
        if(!test)SDL_SetWindowMinimumSize(window,800,540);
        VT_LOG("SDL %s, OpenGL %s, %s",SDL_GetCurrentVideoDriver(),glGetString(GL_VERSION),glGetString(GL_RENDERER));
        return true;
    }
    void capture(bool on){
        if(on!=relative){SDL_SetRelativeMouseMode(on?SDL_TRUE:SDL_FALSE);relative=on;}
    }
    void speakers(Audio& mixer){
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0)return;
        SDL_AudioSpec format{};
        format.freq=48000;format.format=AUDIO_S16SYS;format.channels=1;format.samples=512;format.userdata=&mixer;
        format.callback=[](void* data,Uint8* stream,int size){
            static_cast<Audio*>(data)->mix(reinterpret_cast<int16_t*>(stream),size/2);
        };
        sound=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
        if(sound)SDL_PauseAudioDevice(sound,0);
        else VT_LOG("Audio: %s",SDL_GetError());
    }
    ~Window(){
        if(sound)SDL_CloseAudioDevice(sound);
        capture(false);
        if(context)SDL_GL_DeleteContext(context);
        if(window)SDL_DestroyWindow(window);
        SDL_Quit();
    }
};
uint32_t keyFlag(SDL_Scancode code){
    switch(code){
    case SDL_SCANCODE_ESCAPE:return KPause;
    case SDL_SCANCODE_H:return KGuide;
    case SDL_SCANCODE_B:return KBelt;
    case SDL_SCANCODE_Q:return KLeft;
    case SDL_SCANCODE_R:return KRight;
    case SDL_SCANCODE_F5:return KReset;
    case SDL_SCANCODE_M:return KMenu;
    case SDL_SCANCODE_LSHIFT:case SDL_SCANCODE_RSHIFT:return KSlow;
    case SDL_SCANCODE_LCTRL:case SDL_SCANCODE_RCTRL:return KCrouch;
    case SDL_SCANCODE_E:return KContext;
    case SDL_SCANCODE_F8:return KMute;
    case SDL_SCANCODE_C:return KRecenter;
    case SDL_SCANCODE_TAB:return KInventory;
    default:return 0;
    }
}
int run(bool vr,bool test,int course){
    Game game;Services services;Window app;Renderer render;
    if(!app.open(vr,test)){VT_LOG("Не удалось открыть окно: %s",SDL_GetError());return 2;}
    if(!render.init(load))return 3;
    if(!test)services.init(game,dataHome());
    if(services.audio.load(load))app.speakers(services.audio);
    else if(test)return 4;
    std::unique_ptr<XRHost> xr;
    if(vr){
        xr=std::make_unique<XRHost>();
        if(!xr->init()){
            const char* text="Не удалось открыть шлем. Запустите совместимую среду OpenXR, подключите шлем и повторите запуск. Для экрана запустите start.sh.";
            VT_LOG("%s",text);SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Высота  /  OpenXR",text,app.window);
            return 5;
        }
    }
    bool full=false;
    uint64_t previous=SDL_GetPerformanceCounter();
    uint32_t index=0;
    while(!game.exit){
        auto now=SDL_GetPerformanceCounter();float dt=float(now-previous)/float(SDL_GetPerformanceFrequency());previous=now;
        Input in{};
        SDL_Event event{};
        while(SDL_PollEvent(&event)){
            switch(event.type){
            case SDL_QUIT:return 0;
            case SDL_WINDOWEVENT:
                if(!vr&&event.window.event==SDL_WINDOWEVENT_FOCUS_LOST&&game.s.phase==Live)game.pause();
                break;
            case SDL_KEYDOWN:{
                if(event.key.repeat)break;
                auto sc=event.key.keysym.scancode;
                if(sc>=SDL_SCANCODE_1&&sc<=SDL_SCANCODE_6)in.choice=sc-SDL_SCANCODE_1+1;
                if(sc==SDL_SCANCODE_F11){full=!full;SDL_SetWindowFullscreen(app.window,full?SDL_WINDOW_FULLSCREEN_DESKTOP:0);}
                if(sc==SDL_SCANCODE_ESCAPE&&vr&&game.s.phase==Live)game.pause();
                in.keys|=keyFlag(sc);
                if(sc==SDL_SCANCODE_F)in.hand[1].buttons|=Trigger;
                if(sc==SDL_SCANCODE_SPACE)in.hand[1].buttons|=Teleport;
                break;}
            case SDL_MOUSEMOTION:
                if(app.relative){in.lookX+=event.motion.xrel*.00234f;in.lookY+=event.motion.yrel*.00234f;}
                break;
            case SDL_MOUSEBUTTONDOWN:
                if(event.button.button==SDL_BUTTON_LEFT)in.hand[1].buttons|=Grip;
                if(event.button.button==SDL_BUTTON_RIGHT)in.hand[0].buttons|=Grip;
                if(event.button.button==SDL_BUTTON_MIDDLE)in.hand[0].buttons|=Trigger;
                break;
            default:break;
            }
        }
        int w=0,h=0;SDL_GL_GetDrawableSize(app.window,&w,&h);
        Fov fov=Fov::desktop(float(std::max(w,1))/std::max(h,1));
        if(vr){
            if(!xr->poll(game))break;
            if(!xr->running()){SDL_Delay(8);continue;}
            if(!xr->frame(game,render,services))return 6;
        }else{
            int x=0,y=0,ww=0,wh=0;
            SDL_GetWindowSize(app.window,&ww,&wh);
            uint32_t mouse=SDL_GetMouseState(&x,&y);
            in.cursorX=(2.f*x/std::max(ww,1)-1)*fov.right;
            in.cursorY=(2.f*y/std::max(wh,1)-1)*fov.up;
            if(mouse&SDL_BUTTON_LMASK)in.hand[1].buttons|=Grip;
            if(mouse&SDL_BUTTON_RMASK)in.hand[0].buttons|=Grip;
            if(mouse&SDL_BUTTON_MMASK)in.hand[0].buttons|=Trigger;
            auto keys=SDL_GetKeyboardState(nullptr);
            in.walkX=keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A];
            in.walkY=keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S];
            for(int sc=0;sc<SDL_NUM_SCANCODES;sc++)if(keys[sc])in.keys|=keyFlag(SDL_Scancode(sc));
            if(keys[SDL_SCANCODE_F])in.hand[1].buttons|=Trigger;
            if(keys[SDL_SCANCODE_G])in.hand[0].buttons|=Trigger;
            if(keys[SDL_SCANCODE_SPACE])in.hand[1].buttons|=Teleport;
            if(course&&index==0)in.choice=course;
            if(test){in={};if(index>=1&&index<=Courses)game.start(Course(index-1));}
            game.update(in,dt);game.paint();services.process(game);
            app.capture(!test&&game.s.phase==Live);
            render.upload(game.yard,game.revision,game.actors,game.transparent,game.hud);
        }
        if(w>0&&h>0&&render.revision==game.revision){
            render.render(game.s.head,fov,w,h);
            if(test){
                std::vector<uint32_t> pixels(size_t(w*h));
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
                uint32_t hash=2166136261U;int changes=0;
                for(uint32_t c:pixels){hash=(hash^c)*16777619;changes+=(c!=pixels.front());}
                if(glGetError()!=GL_NO_ERROR||changes<w*h/8)return 7;
                VT_LOG("Frame %u: %08x, triangles: %d",index,hash,(render.scene.count+render.objects.count+render.ui.count+render.glass.count)/3);
            }
            SDL_GL_SwapWindow(app.window);
        }
        if(!vr&&!test&&dt<.003f)SDL_Delay(2);
        if(test&&index==Courses)break;
        index++;
    }
    render.release();
    if(test)VT_LOG("Visotki desktop self-test passed");
    return 0;
}
}
int main(int argc,char** argv){
    resourceRoot=fs::canonical("/proc/self/exe").parent_path()/"data";
    bool test=false,vr=false;int course=0;
    for(int j=1;j<argc;j++){
        std::string arg=argv[j];
        if(arg=="--vr")vr=true;
        else if(arg=="--self-test")test=true;
        else if(arg=="--course"&&j+1<argc)course=std::atoi(argv[++j]);
        else if(arg=="--help"||arg=="-h"){
            std::puts("Visotki [--vr | --course 1..6 | --self-test]");return 0;
        }else {std::fprintf(stderr,"Неизвестный параметр: %s\n",arg.c_str());return 1;}
    }
    if(course<0||course>6||(vr&&(course||test)))return 1;
    return run(vr,test,course);
}
