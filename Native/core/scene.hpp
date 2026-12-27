#pragma once
#include "draw.hpp"
namespace height {
enum Course { Rescue, Fire, Tower, Access, Ladder, Climb, Courses };
constexpr float top=7.20f, mastH=6.90f, ropeH=6.1f, ladderH=2.40f;
constexpr V mast{12,0,-6}, ropeSite{5,0,-23.28f}, ladderSite{13,0,-23.18f};
constexpr V platformStart{0,top,-2.62f}, hookPoint{0,top+2.13f,.24f};
constexpr V casualty{0,top+1.00f,.52f};
constexpr V ropeTopA{4.76f,8.35f,-23.28f}, ropeTopB{5.24f,8.35f,-23.28f};
constexpr V toolboxSpot{11.69f,mastH+1.44f,-5.78f};
constexpr V anchorBolt{13,4.52f,-23.52f}, drillMark{13,3.98f,-23.63f};
constexpr V ladderBase{13,0,-22.82f}, climbBase{0,0,.52f};
constexpr int shadowSize=2048;
struct Shadow {
    std::vector<uint16_t> texels;
    void bake(const Batch&);
};
enum class Tool : int {
    Empty, Harness, Lid, Gloves, Single, Double, Reel, SteelHook, Connector, AnchorSling,
    Mask, Winch, RescueClip, Talkie, Drill, Ascender, Arrest, Descender, Spanner, Bolt, Box,
    Ladder, Latch, Wheel, Brake, Rope, Rung, Button, Slider, Positioner, Panel
};
struct Zone {
    // All coordinates are in the yard. Zones may be point or segment targets.
    V a,b;
    float radius;
    int id;
    Tool tool;
    std::string label;
    V nearest(V p)const{return closest(p,a,b);}
};
struct Block {V p,s;};
struct Yard {
    Batch fixed;
    Shadow shadow;
    std::vector<Block> walls;
    void build(Course stage);
    V move(V feet,V step,float radius=.18f)const;
    bool clear(V a,V b)const;
};
struct Gear {
    static void draw(Draw g,Tool item,float state=0,int variant=0);
    static void hook(Draw g,float open=0,bool big=true);
    static void helmet(Draw g,int variant);
    static void harness(Draw g,bool body=false);
    static void glove(Draw g,int hand,float grip,float trigger,bool worn,bool near);
    static void worker(Draw g,float tilt=0,bool prone=false);
    static void ladder(Draw g,int type,float length,bool marks);
    static void dish(Draw g);
    static void drill(Draw g,float spin);
    static void winch(Draw g,float turn,bool loose);
};
void makeScaffold(Draw g);
void makeMast(Draw g);
void makeBench(Draw g);
void makeAC(Draw g);
void shadowSpot(Draw g,V p,float w,float h,float alpha=.36f);
}
