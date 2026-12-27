// An in-process OpenXR fixture with real OpenGL swapchain images. It is not a loader,
// is never linked into the players and does not connect to a headset or X server.
#include "offscreen.hpp"
#include "platform/xr.hpp"
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <cstring>
#include <map>
#include <set>
#include <deque>
#include <stdexcept>
using namespace height;

namespace fixture {
void expect(bool yes,const char* why){if(!yes)throw std::runtime_error(why);}
template<typename T> T makeId(){
    static uintptr_t next=1;
    return reinterpret_cast<T>(next++);
}
const XrPosef identity{{0,0,0,1},{0,0,0}};
constexpr int width=384,heightPx=368;
struct Space {int hand=-1;bool pointer=false;};
struct Swap {
    GLuint texture=0;
    int state=0;
    uint64_t signature=0;
};
struct ControllerState {
    XrPosef palm=identity,ray=identity;
    bool tracked=true;
    float grab=0,use=0;
    bool pause=false,jump=false,push=false;
    XrVector2f move{};
};
struct Runtime {
    bool stage=true,srgb=true,visible=true;
    XrSession session{};
    std::map<XrSwapchain,Swap> swaps;
    std::map<XrSpace,Space> spaces;
    std::map<XrPath,std::string> paths;
    std::map<XrAction,std::string> actions;
    std::set<std::string> profiles;
    std::deque<XrSessionState> events;
    XrPosef head=identity;
    ControllerState hands[2]{};
    int frame=0,images=0,haptics=0,begun=0;
    XrTime predicted=0;
    int hand(XrPath id){return paths.at(id)=="/user/hand/left"?0:1;}
    ControllerState& device(const XrActionStateGetInfo* i){return hands[hand(i->subactionPath)];}
} f;
XrPosef position(V p){
    XrPosef a=identity;
    a.position={p.x,p.y-(f.stage?0.f:1.65f),p.z};return a;
}
void point(V p,V target,int hand){
    V d=(target-p).unit(),start=-Z;
    V v=cross(start,d);float w=1+dot(start,d);
    float scale=1/std::sqrt(dot(v,v)+w*w);
    auto& ray=f.hands[hand].ray;
    ray=position(p);
    ray.orientation={v.x*scale,v.y*scale,v.z*scale,w*scale};
}
XrResult XRAPI_CALL requirements(XrInstance,XrSystemId,XrGraphicsRequirementsOpenGLKHR* limits){
    limits->minApiVersionSupported=XR_MAKE_VERSION(3,3,0);
    limits->maxApiVersionSupported=XR_MAKE_VERSION(4,6,0);
    return XR_SUCCESS;
}
}
using namespace fixture;
#define RX extern "C" XRAPI_ATTR XrResult XRAPI_CALL
RX xrEnumerateInstanceExtensionProperties(const char*,uint32_t n,uint32_t* count,XrExtensionProperties* list){
    const char* names[]={"XR_KHR_opengl_enable","XR_BD_controller_interaction","XR_META_touch_controller_plus"};
    *count=3;if(n)for(int j=0;j<3;j++)strcpy(list[j].extensionName,names[j]);return XR_SUCCESS;
}
RX xrCreateInstance(const XrInstanceCreateInfo* info,XrInstance* out){
    expect(info->enabledExtensionCount==3,"required extensions not enabled");*out=makeId<XrInstance>();return XR_SUCCESS;
}
RX xrGetInstanceProperties(XrInstance,XrInstanceProperties* p){strcpy(p->runtimeName,"Visotki test fixture");return XR_SUCCESS;}
RX xrGetSystem(XrInstance,const XrSystemGetInfo*,XrSystemId* system){*system=1;return XR_SUCCESS;}
RX xrGetSystemProperties(XrInstance,XrSystemId,XrSystemProperties* p){strcpy(p->systemName,"Synthetic stereo");return XR_SUCCESS;}
RX xrGetInstanceProcAddr(XrInstance,const char* name,PFN_xrVoidFunction* address){
    if(strcmp(name,"xrGetOpenGLGraphicsRequirementsKHR"))return XR_ERROR_FUNCTION_UNSUPPORTED;
    *address=reinterpret_cast<PFN_xrVoidFunction>(requirements);return XR_SUCCESS;
}
RX xrCreateSession(XrInstance,const XrSessionCreateInfo*,XrSession* out){
    *out=f.session=makeId<XrSession>();
    f.events={XR_SESSION_STATE_READY,XR_SESSION_STATE_SYNCHRONIZED,XR_SESSION_STATE_VISIBLE,XR_SESSION_STATE_FOCUSED};
    return XR_SUCCESS;
}
RX xrCreateReferenceSpace(XrSession,const XrReferenceSpaceCreateInfo* i,XrSpace* out){
    if(!f.stage&&i->referenceSpaceType==XR_REFERENCE_SPACE_TYPE_STAGE)return XR_ERROR_REFERENCE_SPACE_UNSUPPORTED;
    *out=makeId<XrSpace>();f.spaces[*out]={};return XR_SUCCESS;
}
RX xrStringToPath(XrInstance,const char* str,XrPath* out){
    for(auto& p:f.paths)if(p.second==str){*out=p.first;return XR_SUCCESS;}
    *out=f.paths.size()+1;f.paths[*out]=str;return XR_SUCCESS;
}
RX xrCreateActionSet(XrInstance,const XrActionSetCreateInfo*,XrActionSet* out){*out=makeId<XrActionSet>();return XR_SUCCESS;}
RX xrCreateAction(XrActionSet,const XrActionCreateInfo* info,XrAction* out){
    expect(info->countSubactionPaths==2,"two subactions required");
    *out=makeId<XrAction>();f.actions[*out]=info->actionName;return XR_SUCCESS;
}
RX xrSuggestInteractionProfileBindings(XrInstance,const XrInteractionProfileSuggestedBinding* b){
    auto profile=f.paths.at(b->interactionProfile);
    f.profiles.insert(profile);
    std::set<std::string> unique;
    for(uint32_t j=0;j<b->countSuggestedBindings;j++){
        const auto& binding=b->suggestedBindings[j];
        const auto& path=f.paths.at(binding.binding);
        const auto& name=f.actions.at(binding.action);
        expect(path.find("/user/hand/")==0,"not a hand path");
        unique.insert(path);
        if(name=="grab")expect(path.find("/input/squeeze/value")!=std::string::npos||profile.find("simple")!=std::string::npos,"bad grip");
    }
    if(profile.find("simple")==std::string::npos)expect(unique.size()==18,"missing controls");
    return XR_SUCCESS;
}
RX xrCreateActionSpace(XrSession,const XrActionSpaceCreateInfo* i,XrSpace* out){
    *out=makeId<XrSpace>();f.spaces[*out]={f.hand(i->subactionPath),f.actions[i->action]=="aim"};return XR_SUCCESS;
}
RX xrAttachSessionActionSets(XrSession,const XrSessionActionSetsAttachInfo* info){expect(info->countActionSets==1,"action set");return XR_SUCCESS;}
RX xrEnumerateViewConfigurationViews(XrInstance,XrSystemId,XrViewConfigurationType,uint32_t n,uint32_t* count,XrViewConfigurationView* cfg){
    *count=2;for(uint32_t i=0;i<n;i++){
        cfg[i].recommendedImageRectWidth=width;cfg[i].recommendedImageRectHeight=heightPx;
    }return XR_SUCCESS;
}
RX xrEnumerateSwapchainFormats(XrSession,uint32_t n,uint32_t* count,int64_t* formats){
    *count=1;if(n)formats[0]=f.srgb?GL_SRGB8_ALPHA8:GL_RGBA8;return XR_SUCCESS;
}
RX xrCreateSwapchain(XrSession,const XrSwapchainCreateInfo* info,XrSwapchain* out){
    expect(info->width==width&&info->height==heightPx&&info->sampleCount==1,"wrong swap extent");
    *out=makeId<XrSwapchain>();GLuint& tex=f.swaps[*out].texture;
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,int(info->format),width,heightPx,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    return XR_SUCCESS;
}
RX xrEnumerateSwapchainImages(XrSwapchain chain,uint32_t n,uint32_t* count,XrSwapchainImageBaseHeader* images){
    *count=1;if(n)reinterpret_cast<XrSwapchainImageOpenGLKHR*>(images)->image=f.swaps.at(chain).texture;return XR_SUCCESS;
}
RX xrAcquireSwapchainImage(XrSwapchain chain,const XrSwapchainImageAcquireInfo*,uint32_t* index){
    auto& s=f.swaps.at(chain);expect(s.state==0,"double acquire");s.state=1;*index=0;return XR_SUCCESS;
}
RX xrWaitSwapchainImage(XrSwapchain chain,const XrSwapchainImageWaitInfo*){
    auto& s=f.swaps.at(chain);expect(s.state==1,"missing acquire");s.state=2;return XR_SUCCESS;
}
RX xrReleaseSwapchainImage(XrSwapchain chain,const XrSwapchainImageReleaseInfo*){
    auto& s=f.swaps.at(chain);expect(s.state==2,"missing wait");s.state=0;
    std::vector<uint32_t> pixels(width*heightPx);
    glBindTexture(GL_TEXTURE_2D,s.texture);glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    expect(glGetError()==GL_NO_ERROR,"swapchain render error");
    int varied=0;s.signature=0;
    for(auto pixel:pixels){s.signature=s.signature*31+pixel;if(pixel!=pixels.front())++varied;}
    expect(varied>width*heightPx/8,"blank eye texture");f.images++;
    return XR_SUCCESS;
}
RX xrPollEvent(XrInstance,XrEventDataBuffer* buffer){
    if(f.events.empty())return XR_EVENT_UNAVAILABLE;
    auto& e=*reinterpret_cast<XrEventDataSessionStateChanged*>(buffer);
    e.type=XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED;e.session=f.session;e.state=f.events.front();f.events.pop_front();
    return XR_SUCCESS;
}
RX xrBeginSession(XrSession,const XrSessionBeginInfo*){expect(!f.begun,"session already started");f.begun=1;return XR_SUCCESS;}
RX xrEndSession(XrSession){f.begun=0;return XR_SUCCESS;}
RX xrWaitFrame(XrSession,const XrFrameWaitInfo*,XrFrameState* state){
    expect(f.begun==1,"wait order");
    f.begun=2;f.predicted+=13888889;
    state->predictedDisplayTime=f.predicted;state->shouldRender=f.visible;return XR_SUCCESS;
}
RX xrBeginFrame(XrSession,const XrFrameBeginInfo*){expect(f.begun==2,"begin order");f.begun=3;return XR_SUCCESS;}
RX xrLocateViews(XrSession,const XrViewLocateInfo* loc,XrViewState* state,uint32_t,uint32_t* count,XrView* views){
    expect(f.begun==3&&loc->displayTime==f.predicted,"view timing");
    *count=2;state->viewStateFlags=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
    for(int j:{0,1}){
        views[j].pose=f.head;views[j].pose.position.x+=(j?.032f:-.032f);
        views[j].fov={j?-.74f:-.82f,j?.82f:.74f,.79f,-.79f};
    }
    return XR_SUCCESS;
}
RX xrLocateSpace(XrSpace space,XrSpace,XrTime time,XrSpaceLocation* loc){
    expect(time==f.predicted,"locate timing");
    auto& s=f.spaces.at(space);
    loc->locationFlags=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
    loc->pose=s.hand<0?f.head:(s.pointer?f.hands[s.hand].ray:f.hands[s.hand].palm);
    return XR_SUCCESS;
}
RX xrSyncActions(XrSession,const XrActionsSyncInfo*){return XR_SUCCESS;}
RX xrGetActionStatePose(XrSession,const XrActionStateGetInfo* i,XrActionStatePose* state){
    state->isActive=f.device(i).tracked;return XR_SUCCESS;
}
RX xrGetActionStateBoolean(XrSession,const XrActionStateGetInfo* i,XrActionStateBoolean* state){
    auto& c=f.device(i);auto name=f.actions.at(i->action);
    state->isActive=true;state->currentState=name=="pause"?c.pause:name=="teleport"?c.jump:c.push;return XR_SUCCESS;
}
RX xrGetActionStateFloat(XrSession,const XrActionStateGetInfo* i,XrActionStateFloat* state){
    auto& c=f.device(i);auto name=f.actions.at(i->action);
    state->isActive=true;state->currentState=name=="grab"?c.grab:c.use;return XR_SUCCESS;
}
RX xrGetActionStateVector2f(XrSession,const XrActionStateGetInfo* i,XrActionStateVector2f* state){
    state->isActive=true;state->currentState=f.device(i).move;return XR_SUCCESS;
}
RX xrApplyHapticFeedback(XrSession,const XrHapticActionInfo*,const XrHapticBaseHeader* data){
    const auto& v=*reinterpret_cast<const XrHapticVibration*>(data);
    expect(v.amplitude>0&&v.amplitude<=1&&v.duration>0,"haptic parameters");f.haptics++;return XR_SUCCESS;
}
RX xrEndFrame(XrSession,const XrFrameEndInfo* end){
    expect(f.begun==3&&end->displayTime==f.predicted,"end order");
    expect(end->layerCount==(f.visible?1u:0u),"layer count");
    if(f.visible){
        const auto* layer=reinterpret_cast<const XrCompositionLayerProjection*>(end->layers[0]);
        expect(layer->viewCount==2,"two eyes");
        auto a=layer->views[0],b=layer->views[1];
        expect(std::abs(b.pose.position.x-a.pose.position.x-.064f)<.00001f,"eye separation");
        auto& left=f.swaps.at(a.subImage.swapchain);auto& right=f.swaps.at(b.subImage.swapchain);
        expect(left.signature!=right.signature,"identical eyes");
    }
    ++f.frame;f.begun=1;return XR_SUCCESS;
}
RX xrDestroySwapchain(XrSwapchain chain){
    glDeleteTextures(1,&f.swaps.at(chain).texture);f.swaps.erase(chain);return XR_SUCCESS;
}
RX xrDestroySpace(XrSpace space){f.spaces.erase(space);return XR_SUCCESS;}
RX xrDestroyActionSet(XrActionSet){return XR_SUCCESS;}
RX xrDestroySession(XrSession){return XR_SUCCESS;}
RX xrDestroyInstance(XrInstance){return XR_SUCCESS;}
int main(){
    try{
        Offscreen screen(384,368);
        Services services;
        for(bool stage:{true,false}){
            f={};f.stage=stage;f.srgb=stage;
            f.head=position({.034f,1.65f,.11f});
            f.hands[0].palm=position({-.22f,1.3f,-.21f});
            f.hands[1].palm=position({.26f,1.33f,-.24f});
            screen.renderer.revision=-1;
            {
                XRHost xr;Game g;
                expect(xr.init(),"init");
                expect(f.profiles.count("/interaction_profiles/oculus/touch_controller")&&
                    f.profiles.count("/interaction_profiles/meta/touch_controller_plus")&&
                    f.profiles.count("/interaction_profiles/bytedance/pico_neo3_controller"),"missing profile");
                auto frame=[&](){
                    expect(xr.poll(g)&&xr.running(),"running");
                    expect(xr.frame(g,screen.renderer,services),"frame");
                };
                frame();
                expect(g.s.phase==Lobby&&fabsf(g.s.head.p.y-g.s.feet.y-1.65f)<.001f,"floor calibration");
                V target=g.s.origin.local(g.board.pt({330*.00225f,(236-5*99)*.00225f,0}));
                point({.26f,1.33f,-.24f},target,1);
                f.hands[1].use=1;frame();
                expect(g.s.course==Climb&&g.s.phase==Live,"VR menu click");
                f.hands[1].use=0;f.hands[0].move={.4f,.7f};
                V old=g.s.feet;frame();
                expect(g.s.feet.x>old.x&&g.s.feet.z<old.z,"stick movement");
                f.hands[0].move={};f.hands[1].move={1,0};frame();
                float yaw=g.s.yaw;frame();
                expect(std::abs(yaw+pi/6)<1e-4f&&yaw==g.s.yaw,"snap turn edge");
                f.hands[1].move={};
                f.hands[1].palm=position(g.s.origin.local(g.prop(Helmet).base.p));f.hands[1].grab=1;
                frame();
                expect(g.s.hands[1].held==Helmet&&f.haptics>0,"grip and pulse");
                f.hands[1].palm=position(g.s.origin.local(g.zone(TargetHead)->a));f.hands[1].grab=0;
                frame();
                expect(g.latched(Helmet),"equip");
                f.hands[0].pause=true;frame();expect(g.s.phase==Paused,"pause");
                f.hands[0].pause=false;frame();
                f.hands[0].pause=true;frame();expect(g.s.phase==Live,"resume");
                f.hands[0].pause=false;f.visible=false;
                f.events.push_back(XR_SESSION_STATE_VISIBLE);frame();
                expect(g.s.phase==Paused&&f.images==2*(f.frame-1),"hidden session must pause");
                f.events.push_back(XR_SESSION_STATE_STOPPING);
                expect(xr.poll(g)&&!xr.running()&&!f.begun,"session stop");
            }
            expect(f.spaces.empty()&&f.swaps.empty(),"leaked XR resources");
            std::cout<<"XR fixture "<<(stage?"STAGE sRGB":"LOCAL RGBA")<<": "<<f.images<<" eye images, "<<f.haptics<<" haptics, OK\n";
        }
    }catch(std::exception& e){std::cerr<<"XR check failed: "<<e.what()<<"\n";return 1;}
}
