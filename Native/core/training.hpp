#pragma once
#include "scene.hpp"
#include <utility>
namespace height {

enum Sound {
#define SOUND(name) snd_##name,
#include "sounds.inc"
#undef SOUND
    SoundCount
};
inline const char* audioFile(Sound s){
    static const char* files[]={
#define SOUND(name) "Audio/" #name ".wav",
#include "sounds.inc"
#undef SOUND
    };
    return files[s];
}
struct Cue { Sound id;float gain; };
enum Button : uint32_t {
    Grip=1,Trigger=2,Teleport=4,Pause=8,Help=16,ClickStick=32,Tracked=64
};
enum Key : uint32_t {
    KPause=1,KGuide=2,KBelt=4,KLeft=8,KRight=16,KReset=32,KMenu=64,
    KSlow=128,KCrouch=256,KContext=512,KMute=1024,KRecenter=2048,KInventory=4096
};
// Both the Unity player and the native hosts submit poses in a right-handed local tracking space.
// Distances are metres, forward is -Z. Positive walkY means forward.
struct Controller {
    Pose grip{},pointer{};
    uint32_t buttons=0;
};
struct Input {
    Pose head{};
    Controller hand[2]{};
    float walkX=0,walkY=0,turn=0,lookX=0,lookY=0;
    float cursorX=0,cursorY=0;
    uint32_t keys=0;
    int32_t choice=0,vr=0;
};
enum Phase { Lobby, Live, Paused, Falling, Review, Manual };
enum Route { Floor, LadderRoute, Deck, Line, Lowering };
enum Item : int {
    None, Body, Helmet, Mitts, SpareHelmet, BadBody, YLine, ILine, BlockLine,
    LeftHook, RightHook, Lifeline, Wrap, MaskItem, Device, RescueEnd, OldClip, RadioItem,
    Crank, BrakeItem, Safety, Jumar, DownGear, Pouch, Nut, Wrench, Machine, ShortLadder,
    GoodLadder, DamagedLadder, Switch, Loop, ClipSlide, ItemCount,
    TargetBelt=100,TargetHead,TargetMitts,TargetLine,TargetVictim,TargetBackup,TargetAscend,
    TargetStand,TargetTie,TargetBolt,TargetDrill,TargetStow,TargetStore,TargetRack,
    TargetRung=200,TargetRail=300,TargetAnchor=400
};
enum class Location { Hidden, World, Belt, Worn, Attached, Held, Returned };
struct Prop {
    Tool tool=Tool::Empty;
    Location place=Location::Hidden,previous=Location::Hidden;
    Pose base{},home{},before{};
    float radius=.10f;
    std::string name;
    int version=0;
    int fixedAt=None;
    bool attached()const{return place==Location::Attached;}
    bool belt()const{return place==Location::Belt;}
    bool available()const{return place!=Location::Hidden&&place!=Location::Held&&place!=Location::Worn;}
};
struct Hand {
    int held=None,focus=None,bar=None;
    V pivot{},start{},previous{},surface{};
    Pose palm{},ray{};
    float curl=0,haptic=0,heldTime=0;
    bool climbing=false,pulling=false,assisted=false;
};
struct Criterion {
    std::string label; int max=0,points=0;float at=-1;
};
struct Event { float time;std::string note;int delta; };
struct Notice { int points; std::string text; };
struct Book {
    std::vector<Criterion> rows;
    std::vector<Event> errors;
    int total()const;
    void reset(Course course);
    std::string report(Course course,bool success,float elapsed,const std::string& reason)const;
};
struct Session {
    Phase phase=Lobby,prevPhase=Lobby;
    Course course=Rescue;
    Route route=Floor;
    Book book;
    std::array<Prop,ItemCount> props{};
    Hand hands[2]{};
    V feet{},spawn{};
    float yaw=0,pitch=0,viewHeight=1.65f;
    Pose origin{},head{},body{},stageCenter{};
    float elapsed=0,limit=240,missingTime=0,freeTime=0;
    float feedbackTime=0,tipTime=0,fallTime=0,walkCycle=0,crank=0,raised=0,lowered=0;
    float jumarY=1.06f,safetyY=1.20f,stroke=0,repair=0,drillTime=0,spin=0,spinTime=0;
    float drillNoise=0,ratchetNoise=0,rungNoise=0,hoverTime=0,nearTime=0,flash=0;
    float selectTime=0;
    int selection=None;
    int feedback=0,hover=-1,activeHand=1,lastHand=1,safetyLoss=0,ladderId=None;
    bool overview=false,wasUnsafe=false,switched=false,airborne=false,recall=false,raisedOnce=false;
    bool called=false,oldOff=false,ropeReady=false,loaded=false,open=false,fixed=false,drilled=false;
    bool success=false,limitReached=false,turned=false,atWork=false,startedDown=false,finished=false;
    bool parabolic=false,validTeleport=false,teleportHeld=false,lostOnce=false;
    bool leavingDeck=false;
    V landing{},teleStart{},teleVelocity{},fallBase{};
    float teleTime=0;
    std::string banner,tip,reason;
    std::vector<Notice> notices;
    bool climbing()const{return route==LadderRoute||route==Line;}
};
struct Guide {
    std::string text;
    int item;
};
class Game {
public:
    Session s;
    Yard yard;
    Batch actors,transparent,hud;
    Input input{},last{};
    int revision=0,reportId=0;
    bool guide=true,sound=true,exit=false,started=false;
    bool comfortable=true;
    std::array<int,Courses> best{};
    std::vector<Cue> cues;
    float dt=.011f;
    std::vector<Zone> zones;
    Pose board{};
    V boardCursor{};
    std::string latestReport;

    Game();
    void lobby();
    void start(Course c);
    void update(const Input& frame,float seconds);
    void paint();
    void rebuildZones();
    void play(Sound id,float gain=.86f);
    bool equipped()const;
    bool covered()const;
    bool latched(int item)const;
    bool inDanger()const;
    float height()const;
    int heldBy(int item)const;
    Prop& prop(int id){return s.props.at(id);}
    const Prop& prop(int id)const{return s.props.at(id);}
    V belt(int id)const;
    Pose poseOf(int id)const;
    const Zone* zone(int id)const;
    int nearest(int hand)const;
    bool accepts(int held,int target)const;
    bool take(int hand,int id);
    bool deposit(int hand,int target);
    void use(int hand,float dt);
    void letGo(int hand,bool cancel=false);
    void award(int index,const std::string& custom="");
    void announce(int delta,const std::string& message);
    void problem(const std::string& message,int penalty=0);
    void advise(const std::string& note,float time=2);
    void finish(bool passed,const std::string& why);
    void fall(const std::string& reason);
    void pause();
    Guide hint()const;
    bool onPerson(int id)const;
    std::string context(int hand)const;
    static const char* title(Course c);
    static const char* task(Course c);
    static int limit(Course c);
    static V station(Course c);
    static V base(Course c);
    void updatePoses();
    void updateMotion();
    void processHands();
    void updateSafety();
    void updateMenu();
    void positionBoard();
    void drawWorld();
    void drawHUD();
    bool pressed(int h,Button b)const{return (input.hand[h].buttons & b)&&!(last.hand[h].buttons & b);}
    bool released(int h,Button b)const{return !(input.hand[h].buttons & b)&&(last.hand[h].buttons & b);}
    bool down(int h,Button b)const{return (input.hand[h].buttons & b)!=0;}
    bool key(Key k)const{return (input.keys&k)&&!(last.keys&k);}
    bool tracked(int h)const{return !input.vr||down(h,Tracked);}
    void pulse(int h,float intensity=.38f){s.hands[h].haptic=std::max(s.hands[h].haptic,intensity);}
private:
    void loadProps();
    void updateCourse();
    void releaseBar(int h);
    void beginBar(int h,const Zone& z);
    void walk(V delta);
    void updateTeleport();
    void trackLine();
    void altitude(float y);
    void prepareInput();
};
}
