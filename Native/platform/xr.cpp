#include "xr.hpp"
#include <cstring>
#ifdef __ANDROID__
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <jni.h>
#include <EGL/egl.h>
#else
#define XR_USE_PLATFORM_XLIB
#define XR_USE_GRAPHICS_API_OPENGL
#include <epoxy/glx.h>
#undef None
#endif
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

namespace height {
namespace {
#ifdef __ANDROID__
using SwapImage=XrSwapchainImageOpenGLESKHR;
constexpr auto imageType=XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR;
constexpr auto gfxExtension=XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME;
#else
using SwapImage=XrSwapchainImageOpenGLKHR;
constexpr auto imageType=XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR;
constexpr auto gfxExtension=XR_KHR_OPENGL_ENABLE_EXTENSION_NAME;
#endif
constexpr auto stereo=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
constexpr XrPosef identity{{0,0,0,1},{0,0,0}};
constexpr XrSpaceLocationFlags poseValid=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
bool good(XrResult r,const char* operation){
    if(XR_SUCCEEDED(r))return true;
    VT_LOG("OpenXR %s: %d",operation,int(r));return false;
}
#define XR_TRY(call) do{if(!good(call,#call))return false;}while(0)
Pose pose(const XrPosef& raw,float floorBias=0){
    const auto& q=raw.orientation;const auto& p=raw.position;
    return quaternion({p.x,p.y+floorBias,p.z},q.x,q.y,q.z,q.w);
}
struct EyeTarget {
    XrSwapchain chain=XR_NULL_HANDLE;
    int width=0,height=0;
    GLuint fbo=0,depth=0;
    bool srgb=false;
    std::vector<SwapImage> images;
    bool create(XrSession session,XrViewConfigurationView cfg,int64_t format){
        srgb=format==GL_SRGB8_ALPHA8;
        // Cap fragment cost on mobile. Preserve the headset's aspect and exact FOV.
#ifdef __ANDROID__
        float scale=std::min(.90f,1584.f/float(cfg.recommendedImageRectHeight));
#else
        float scale=1;
#endif
        width=int(cfg.recommendedImageRectWidth*scale)&~1;
        height=int(cfg.recommendedImageRectHeight*scale)&~1;
        XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        ci.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
        ci.format=format;ci.sampleCount=1;ci.arraySize=ci.mipCount=ci.faceCount=1;
        ci.width=width;ci.height=height;
        XR_TRY(xrCreateSwapchain(session,&ci,&chain));
        uint32_t count=0;
        XR_TRY(xrEnumerateSwapchainImages(chain,0,&count,nullptr));
        if(!count)return false;
        images.resize(count,{imageType});
        XR_TRY(xrEnumerateSwapchainImages(chain,count,&count,reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data())));
        glGenFramebuffers(1,&fbo);
        glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
        glBindRenderbuffer(GL_RENDERBUFFER,0);
        VT_LOG("OpenXR %dx%d, %u swap images, sRGB=%d",width,height,count,int(srgb));
        return true;
    }
    bool render(Renderer& r,Pose world,const XrView& view,XrCompositionLayerProjectionView& layer){
        XrSwapchainImageAcquireInfo acq{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        uint32_t image=0;
        XR_TRY(xrAcquireSwapchainImage(chain,&acq,&image));
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wait.timeout=XR_INFINITE_DURATION;
        XR_TRY(xrWaitSwapchainImage(chain,&wait));
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[image].image,0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
        bool complete=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        if(complete){
            auto& f=view.fov;
            r.render(world,{tanf(f.angleLeft),tanf(f.angleRight),tanf(f.angleDown),tanf(f.angleUp)},width,height,srgb);
#ifdef __ANDROID__
            const GLenum discard[]={GL_DEPTH_ATTACHMENT};
            glInvalidateFramebuffer(GL_FRAMEBUFFER,1,discard);
#endif
        }else VT_LOG("Incomplete XR framebuffer");
        glBindFramebuffer(GL_FRAMEBUFFER,0);glFlush();
        XrSwapchainImageReleaseInfo rel{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        XR_TRY(xrReleaseSwapchainImage(chain,&rel));
        layer={XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW};
        layer.pose=view.pose;layer.fov=view.fov;layer.subImage.swapchain=chain;
        layer.subImage.imageRect.extent={width,height};
        return complete;
    }
    void release(){
        if(fbo)glDeleteFramebuffers(1,&fbo);
        if(depth)glDeleteRenderbuffers(1,&depth);
        if(chain)xrDestroySwapchain(chain);
    }
};
}
struct XRState {
    XrInstance instance=XR_NULL_HANDLE;
    XrSystemId system=XR_NULL_SYSTEM_ID;
    XrSession session=XR_NULL_HANDLE;
    XrSpace play=XR_NULL_HANDLE,view=XR_NULL_HANDLE;
    XrSpace palms[2]{},rays[2]{};
    XrPath hands[2]{};
    XrActionSet actions=XR_NULL_HANDLE;
    XrAction palm{},aim{},grip{},trigger{},stick{},jump{},menu{},push{},haptic{};
    XrSessionState status=XR_SESSION_STATE_UNKNOWN;
    XrTime lastTime=0;
    bool active=false,local=false,calibrate=true,first=true,recenter=false;
    bool hasPico=false,hasPlus=false;
    float bias=0;
    std::array<EyeTarget,2> targets{};
    bool create(void* vm,void* activity,void* config);
    bool setupInput();
    XrPath path(const std::string& p);
    bool bindings(const char* controller,bool simple=false,bool index=false);
    bool readInput(Input& in,XrTime time);
    bool position(XrSpace space,Pose& out,XrTime t)const;
    bool events(Game& g);
    bool submit(Game& game,Renderer& renderer,Services& services);
    ~XRState(){
        for(auto& eye:targets)eye.release();
        for(auto space:{play,view,palms[0],palms[1],rays[0],rays[1]})if(space)xrDestroySpace(space);
        if(session)xrDestroySession(session);
        if(actions)xrDestroyActionSet(actions);
        if(instance)xrDestroyInstance(instance);
    }
};
bool XRState::create(void* vm,void* activity,void* config){
#ifdef __ANDROID__
    PFN_xrInitializeLoaderKHR init=nullptr;
    XR_TRY(xrGetInstanceProcAddr(XR_NULL_HANDLE,"xrInitializeLoaderKHR",reinterpret_cast<PFN_xrVoidFunction*>(&init)));
    XrLoaderInitInfoAndroidKHR loader{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
    loader.applicationVM=vm;loader.applicationContext=activity;
    XR_TRY(init(reinterpret_cast<const XrLoaderInitInfoBaseHeaderKHR*>(&loader)));
#else
    (void)vm;(void)activity;(void)config;
#endif
    uint32_t n=0;
    XR_TRY(xrEnumerateInstanceExtensionProperties(nullptr,0,&n,nullptr));
    std::vector<XrExtensionProperties> extensions(n,{XR_TYPE_EXTENSION_PROPERTIES});
    XR_TRY(xrEnumerateInstanceExtensionProperties(nullptr,n,&n,extensions.data()));
    std::vector<const char*> names;
    auto enable=[&](const char* name){
        for(auto& e:extensions)if(!strcmp(name,e.extensionName)){names.push_back(name);return true;}
        return false;
    };
    if(!enable(gfxExtension)){VT_LOG("Missing OpenXR graphics extension: %s",gfxExtension);return false;}
    hasPico=enable("XR_BD_controller_interaction");
    enable("XR_PICO_controller_interaction");
    hasPlus=enable("XR_META_touch_controller_plus");
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
#ifdef __ANDROID__
    if(!enable(XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME))return false;
    XrInstanceCreateInfoAndroidKHR platform{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};
    platform.applicationVM=vm;platform.applicationActivity=activity;
    ci.next=&platform;
#endif
    strcpy(ci.applicationInfo.applicationName,"Visotki");
    strcpy(ci.applicationInfo.engineName,"Visotki");
    ci.applicationInfo.applicationVersion=1;ci.applicationInfo.engineVersion=1;
    ci.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);
    ci.enabledExtensionCount=uint32_t(names.size());ci.enabledExtensionNames=names.data();
    XR_TRY(xrCreateInstance(&ci,&instance));
    XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};
    XR_TRY(xrGetInstanceProperties(instance,&ip));
    VT_LOG("Runtime: %s",ip.runtimeName);
    XrSystemGetInfo info{XR_TYPE_SYSTEM_GET_INFO};
    info.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XR_TRY(xrGetSystem(instance,&info,&system));
    XrSystemProperties props{XR_TYPE_SYSTEM_PROPERTIES};
    XR_TRY(xrGetSystemProperties(instance,system,&props));
    VT_LOG("HMD: %s",props.systemName);
#ifdef __ANDROID__
    PFN_xrGetOpenGLESGraphicsRequirementsKHR getReq=nullptr;
    XR_TRY(xrGetInstanceProcAddr(instance,"xrGetOpenGLESGraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&getReq)));
    XrGraphicsRequirementsOpenGLESKHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
    XR_TRY(getReq(instance,system,&req));
    XrGraphicsBindingOpenGLESAndroidKHR bind{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};
    bind.display=eglGetCurrentDisplay();bind.context=eglGetCurrentContext();bind.config=config;
#else
    PFN_xrGetOpenGLGraphicsRequirementsKHR getReq=nullptr;
    XR_TRY(xrGetInstanceProcAddr(instance,"xrGetOpenGLGraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&getReq)));
    XrGraphicsRequirementsOpenGLKHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR};
    XR_TRY(getReq(instance,system,&req));
    XrGraphicsBindingOpenGLXlibKHR bind{XR_TYPE_GRAPHICS_BINDING_OPENGL_XLIB_KHR};
#if !defined(VISOTKI_XR_FIXTURE)
    bind.xDisplay=glXGetCurrentDisplay();bind.glxDrawable=glXGetCurrentDrawable();bind.glxContext=glXGetCurrentContext();
    if(!bind.xDisplay||!bind.glxContext){VT_LOG("No GLX context. Launch via X11 or XWayland.");return false;}
    int id=0,screen=0;
    if(glXQueryContext(bind.xDisplay,bind.glxContext,GLX_FBCONFIG_ID,&id)!=0||
       glXQueryContext(bind.xDisplay,bind.glxContext,GLX_SCREEN,&screen)!=0)return false;
    const int attr[]={GLX_FBCONFIG_ID,id,0};
    int count=0;
    GLXFBConfig* chosen=glXChooseFBConfig(bind.xDisplay,screen,attr,&count);
    if(!chosen||!count)return false;
    bind.glxFBConfig=chosen[0];XFree(chosen);
    int visual=0;
    if(glXGetFBConfigAttrib(bind.xDisplay,bind.glxFBConfig,GLX_VISUAL_ID,&visual)!=0)return false;
    bind.visualid=uint32_t(visual);
#endif
#endif
    GLint major=0,minor=0;
    glGetIntegerv(GL_MAJOR_VERSION,&major);glGetIntegerv(GL_MINOR_VERSION,&minor);
    if(XR_MAKE_VERSION(major,minor,0)<req.minApiVersionSupported){VT_LOG("OpenGL version %d.%d is too old for this runtime",major,minor);return false;}
    XrSessionCreateInfo sessionInfo{XR_TYPE_SESSION_CREATE_INFO};
    sessionInfo.systemId=system;sessionInfo.next=&bind;
    XR_TRY(xrCreateSession(instance,&sessionInfo,&session));
    XrReferenceSpaceCreateInfo space{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    space.poseInReferenceSpace=identity;
    space.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_STAGE;
    if(XR_FAILED(xrCreateReferenceSpace(session,&space,&play))){
        local=true;space.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;
        XR_TRY(xrCreateReferenceSpace(session,&space,&play));
    }
    space.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW;
    XR_TRY(xrCreateReferenceSpace(session,&space,&view));
    if(!setupInput())return false;
    XrViewConfigurationView cfg[2]={{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};
    XR_TRY(xrEnumerateViewConfigurationViews(instance,system,stereo,2,&n,cfg));
    if(n!=2)return false;
    XR_TRY(xrEnumerateSwapchainFormats(session,0,&n,nullptr));
    std::vector<int64_t> formats(n);
    XR_TRY(xrEnumerateSwapchainFormats(session,n,&n,formats.data()));
    int64_t format=0;
    for(int64_t f:{GL_SRGB8_ALPHA8,GL_RGBA8}){
        if(std::find(formats.begin(),formats.end(),f)!=formats.end()){format=f;break;}
    }
    if(!format){VT_LOG("No compatible OpenXR swapchain format");return false;}
    for(int j:{0,1})if(!targets[j].create(session,cfg[j],format))return false;
    return true;
}
XrPath XRState::path(const std::string& p){
    XrPath id=XR_NULL_PATH;
    good(xrStringToPath(instance,p.c_str(),&id),p.c_str());
    return id;
}
bool XRState::bindings(const char* controller,bool simple,bool index){
    std::vector<XrActionSuggestedBinding> suggested;
    for(int h:{0,1}){
        std::string side=h?"/user/hand/right":"/user/hand/left";
        auto add=[&](XrAction action,const char* component){
            suggested.push_back({action,path(side+component)});
        };
        add(palm,"/input/grip/pose");add(aim,"/input/aim/pose");add(haptic,"/output/haptic");
        if(simple){add(grip,"/input/select/click");add(menu,"/input/menu/click");}
        else {
            add(grip,"/input/squeeze/value");add(trigger,"/input/trigger/value");
            add(stick,"/input/thumbstick");add(push,"/input/thumbstick/click");
            add(jump,h||index?"/input/a/click":"/input/x/click");
            add(menu,h||index?"/input/b/click":"/input/y/click");
        }
    }
    XrInteractionProfileSuggestedBinding bindings{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    bindings.interactionProfile=path(controller);
    bindings.countSuggestedBindings=uint32_t(suggested.size());bindings.suggestedBindings=suggested.data();
    return good(xrSuggestInteractionProfileBindings(instance,&bindings),controller);
}
bool XRState::setupInput(){
    XrActionSetCreateInfo set{XR_TYPE_ACTION_SET_CREATE_INFO};
    strcpy(set.actionSetName,"practice");strcpy(set.localizedActionSetName,"Practice");
    XR_TRY(xrCreateActionSet(instance,&set,&actions));
    hands[0]=path("/user/hand/left");hands[1]=path("/user/hand/right");
    auto make=[&](XrAction& a,XrActionType type,const char* name){
        XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
        info.actionType=type;info.countSubactionPaths=2;info.subactionPaths=hands;
        strcpy(info.actionName,name);strcpy(info.localizedActionName,name);
        return good(xrCreateAction(actions,&info,&a),name);
    };
    if(!make(palm,XR_ACTION_TYPE_POSE_INPUT,"palm")||!make(aim,XR_ACTION_TYPE_POSE_INPUT,"aim")||
       !make(grip,XR_ACTION_TYPE_FLOAT_INPUT,"grab")||!make(trigger,XR_ACTION_TYPE_FLOAT_INPUT,"use")||
       !make(stick,XR_ACTION_TYPE_VECTOR2F_INPUT,"move")||!make(jump,XR_ACTION_TYPE_BOOLEAN_INPUT,"teleport")||
       !make(push,XR_ACTION_TYPE_BOOLEAN_INPUT,"center")||!make(menu,XR_ACTION_TYPE_BOOLEAN_INPUT,"pause")||
       !make(haptic,XR_ACTION_TYPE_VIBRATION_OUTPUT,"feedback"))return false;
    bool ok=bindings("/interaction_profiles/oculus/touch_controller");
    if(hasPlus)ok|=bindings("/interaction_profiles/meta/touch_controller_plus");
    if(hasPico){
        ok|=bindings("/interaction_profiles/bytedance/pico_neo3_controller");
        ok|=bindings("/interaction_profiles/bytedance/pico4_controller");
    }else{
        // Older Neo3 runtimes may advertise their pre-extension path.
        ok|=bindings("/interaction_profiles/pico/neo3_controller");
    }
#ifndef __ANDROID__
    ok|=bindings("/interaction_profiles/valve/index_controller",false,true);
#endif
    ok|=bindings("/interaction_profiles/khr/simple_controller",true);
    if(!ok)return false;
    for(int j:{0,1}){
        XrActionSpaceCreateInfo space{XR_TYPE_ACTION_SPACE_CREATE_INFO};
        space.poseInActionSpace=identity;space.subactionPath=hands[j];
        space.action=palm;XR_TRY(xrCreateActionSpace(session,&space,&palms[j]));
        space.action=aim;XR_TRY(xrCreateActionSpace(session,&space,&rays[j]));
    }
    XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    attach.countActionSets=1;attach.actionSets=&actions;
    XR_TRY(xrAttachSessionActionSets(session,&attach));
    return true;
}
bool XRState::position(XrSpace space,Pose& out,XrTime time)const{
    XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
    if(XR_FAILED(xrLocateSpace(space,play,time,&loc))||(loc.locationFlags&poseValid)!=poseValid)return false;
    out=pose(loc.pose,bias);
    return true;
}
bool XRState::readInput(Input& in,XrTime time){
    in.vr=1;
    if(!position(view,in.head,time))return false;
    if(calibrate){
        if(local||in.head.p.y<.3f){bias+=1.65f-in.head.p.y;in.head.p.y=1.65f;}
        calibrate=false;
    }
    if(recenter){in.keys|=KRecenter;recenter=false;}
    if(status!=XR_SESSION_STATE_FOCUSED)return true;
    XrActiveActionSet enabled{actions,XR_NULL_PATH};
    XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};sync.countActiveActionSets=1;sync.activeActionSets=&enabled;
    XR_TRY(xrSyncActions(session,&sync));
    for(int j:{0,1}){
        auto& ctrl=in.hand[j];
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};get.subactionPath=hands[j];
        auto digital=[&](XrAction a){
            XrActionStateBoolean b{XR_TYPE_ACTION_STATE_BOOLEAN};get.action=a;
            return XR_SUCCEEDED(xrGetActionStateBoolean(session,&get,&b))&&b.isActive&&b.currentState;
        };
        auto analog=[&](XrAction a){
            XrActionStateFloat f{XR_TYPE_ACTION_STATE_FLOAT};get.action=a;
            return XR_SUCCEEDED(xrGetActionStateFloat(session,&get,&f))&&f.isActive&&f.currentState>.51f;
        };
        XrActionStatePose state{XR_TYPE_ACTION_STATE_POSE};get.action=palm;
        if(XR_FAILED(xrGetActionStatePose(session,&get,&state))||!state.isActive||!position(palms[j],ctrl.grip,time))continue;
        if(!position(rays[j],ctrl.pointer,time))ctrl.pointer=ctrl.grip;
        ctrl.buttons=Tracked;
        if(analog(grip))ctrl.buttons|=Grip;
        if(analog(trigger))ctrl.buttons|=Trigger;
        if(digital(jump))ctrl.buttons|=Teleport;
        if(digital(menu))ctrl.buttons|=Pause;
        if(digital(push))ctrl.buttons|=j?Help:ClickStick;
        XrActionStateVector2f v{XR_TYPE_ACTION_STATE_VECTOR2F};get.action=stick;
        if(XR_SUCCEEDED(xrGetActionStateVector2f(session,&get,&v))&&v.isActive){
            auto axis=[](float x){return copysignf(sat((fabsf(x)-.17f)/.83f),x);};
            if(j==0){in.walkX=axis(v.currentState.x);in.walkY=axis(v.currentState.y);}
            else in.turn=axis(v.currentState.x);
        }
    }
    return true;
}
bool XRState::events(Game& game){
    for(;;){
        XrEventDataBuffer buffer{XR_TYPE_EVENT_DATA_BUFFER};
        XrResult result=xrPollEvent(instance,&buffer);
        if(result==XR_EVENT_UNAVAILABLE)break;
        if(XR_FAILED(result)||buffer.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)return false;
        if(buffer.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING){
            if(game.s.phase==Live)game.pause();
            calibrate=recenter=true;
        }
        if(buffer.type!=XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)continue;
        auto& e=reinterpret_cast<XrEventDataSessionStateChanged&>(buffer);
        if(e.session!=session)continue;
        status=e.state;
        VT_LOG("OpenXR session state %d",int(status));
        if(status!=XR_SESSION_STATE_FOCUSED&&game.s.phase==Live)game.pause();
        if(status==XR_SESSION_STATE_READY&&!active){
            XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};begin.primaryViewConfigurationType=stereo;
            XR_TRY(xrBeginSession(session,&begin));active=true;lastTime=0;
        }else if(status==XR_SESSION_STATE_STOPPING&&active){
            XR_TRY(xrEndSession(session));active=false;
        }else if(status==XR_SESSION_STATE_LOSS_PENDING||status==XR_SESSION_STATE_EXITING)return false;
    }
    return true;
}
bool XRState::submit(Game& game,Renderer& renderer,Services& services){
    XrFrameState state{XR_TYPE_FRAME_STATE};XrFrameWaitInfo wait{XR_TYPE_FRAME_WAIT_INFO};
    XR_TRY(xrWaitFrame(session,&wait,&state));
    XrFrameBeginInfo begin{XR_TYPE_FRAME_BEGIN_INFO};
    XR_TRY(xrBeginFrame(session,&begin));
    const XrTime now=state.predictedDisplayTime;
    float dt=lastTime?float(now-lastTime)*1e-9f:1.f/72;lastTime=now;
    XrViewLocateInfo loc{XR_TYPE_VIEW_LOCATE_INFO};
    loc.viewConfigurationType=stereo;loc.displayTime=now;loc.space=play;
    XrView views[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
    uint32_t count=0;XrViewState flags{XR_TYPE_VIEW_STATE};
    Input in{};
    constexpr XrViewStateFlags need=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
    bool draw=state.shouldRender&&XR_SUCCEEDED(xrLocateViews(session,&loc,&flags,2,&count,views))&&
         count==2&&(flags.viewStateFlags&need)==need&&readInput(in,now);
    bool ok=true;
    XrCompositionLayerProjectionView proj[2]{};
    if(draw){
        if(first){game.input=in;game.lobby();first=false;}
        game.update(in,dt);game.paint();services.process(game);
        if(status==XR_SESSION_STATE_FOCUSED)for(int j:{0,1}){
            float force=game.s.hands[j].haptic;
            if(force<=0)continue;
            XrHapticActionInfo hand{XR_TYPE_HAPTIC_ACTION_INFO};hand.action=haptic;hand.subactionPath=hands[j];
            XrHapticVibration vibe{XR_TYPE_HAPTIC_VIBRATION};vibe.duration=30000000;vibe.amplitude=sat(force);
            vibe.frequency=XR_FREQUENCY_UNSPECIFIED;
            xrApplyHapticFeedback(session,&hand,reinterpret_cast<XrHapticBaseHeader*>(&vibe));
        }
        renderer.upload(game.yard,game.revision,game.actors,game.transparent,game.hud);
        for(int j:{0,1}){
            Pose eye=game.s.origin*pose(views[j].pose,bias);
            if(!targets[j].render(renderer,eye,views[j],proj[j])){ok=draw=false;break;}
        }
    }else if(game.s.phase==Live)game.pause();
    XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    layer.space=play;layer.viewCount=2;layer.views=proj;
    const auto* base=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
    XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
    end.displayTime=now;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    end.layerCount=draw?1:0;end.layers=draw?&base:nullptr;
    XR_TRY(xrEndFrame(session,&end));
    return ok;
}
XRHost::XRHost():state(new XRState){}
XRHost::~XRHost()=default;
bool XRHost::init(void* vm,void* activity,void* config){return state->create(vm,activity,config);}
bool XRHost::poll(Game& g){return state->events(g);}
bool XRHost::running()const{return state->active;}
bool XRHost::frame(Game& g,Renderer& r,Services& s){return state->submit(g,r,s);}
}

