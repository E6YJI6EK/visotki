// C ABI shared by the Unity Linux editor, standalone player and Android IL2CPP.
// The frame is borrowed until the next call that mutates this Game.
#include "core/training.hpp"
#include <type_traits>
using namespace height;
namespace {
constexpr int api=3;
struct Geometry {
    const Vertex* vertices;
    const uint32_t* indices;
    int32_t vertexCount,indexCount;
    static Geometry from(const Batch& b){
        return {b.v.data(),b.i.data(),int32_t(b.v.size()),int32_t(b.i.size())};
    }
};
struct Frame {
    Geometry background,actors,transparent,hud;
    const uint16_t* shadow;
    const Cue* sounds;
    Pose head,origin;
    float leftHaptic,rightHaptic;
    int32_t count,revision,phase,report,quit,guide,sound,course;
};
static_assert(sizeof(Vertex)==40&&sizeof(Pose)==48&&sizeof(Cue)==8);
static_assert(std::is_standard_layout_v<Input>&&std::is_standard_layout_v<Frame>);
}
#define API extern "C" __attribute__((visibility("default")))
API int vt_check(int version,int inBytes,int outBytes){
    return version==api&&sizeof(Input)==size_t(inBytes)&&sizeof(Frame)==size_t(outBytes);
}
API Game* vt_create(){return new Game;}
API void vt_destroy(Game* g){delete g;}
API void vt_profile(Game* g,const int* scores,int guide,int sound){
    if(!g)return;
    for(int i=0;i<Courses;i++)g->best[i]=clamp(scores[i],0,100);
    g->guide=guide!=0;g->sound=sound!=0;
}
API int vt_best(Game* g,int course){return g&&course>=0&&course<Courses?g->best[course]:0;}
API const char* vt_audio(int index){return index>=0&&index<SoundCount?audioFile(Sound(index)):nullptr;}
API const char* vt_report(Game* g,int* bytes){
    if(!g)return nullptr;
    *bytes=int(g->latestReport.size());
    return g->latestReport.c_str();
}
API void vt_suspend(Game* g){if(g&&g->s.phase==Live)g->pause();}
API void vt_step(Game* game,const Input* input,float dt,Frame* output){
    if(!game||!input||!output)return;
    Game& g=*game;
    if(g.input.vr!=input->vr){
        g.input=*input;
        if(g.s.phase==Lobby)g.lobby();else{g.s.stageCenter=input->head;g.updatePoses();g.positionBoard();}
    }
    g.update(*input,dt);g.paint();
    *output={Geometry::from(g.yard.fixed),Geometry::from(g.actors),Geometry::from(g.transparent),Geometry::from(g.hud),
        g.yard.shadow.texels.data(),g.cues.data(),g.s.head,g.s.origin,g.s.hands[0].haptic,g.s.hands[1].haptic,
        int(g.cues.size()),g.revision,g.s.phase,g.reportId,int(g.exit),int(g.guide),int(g.sound),int(g.s.course)};
}

