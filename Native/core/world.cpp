#include "training.hpp"

namespace height {
namespace {
void outline(Batch& b,unsigned firstV,unsigned firstI,float size,Color color){
    const unsigned lastV=unsigned(b.v.size()),lastI=unsigned(b.i.size());
    b.v.reserve(lastV+(lastV-firstV));
    for(unsigned n=firstV;n<lastV;++n){
        Vertex v=b.v[n];v.kind=13;v.p+=v.n*size;v.color=rgba(color);
        b.v.push_back(v);
    }
    for(unsigned n=firstI;n<lastI;n++)b.i.push_back(b.i[n]+lastV-firstV);
}
void webbing(Draw d,V a,V b,float w,bool striped){
    float len=dist(a,b);if(len<.002f)return;
    d.beam(a,b,w,.006f,striped?white:0x1e2025,Fiber);
    if(striped){
        for(float t=0;t<len;t+=.237f)
            d.beam(mix(a,b,t/len),mix(a,b,std::min(1.f,(t+.117f)/len)),w+.001f,.007f,0xda3646,Fiber);
    }
}
void positioner(Draw d){
    for(int i=0;i<3;i++)d.hoop({0.f,0.f,.011f*i},.08f,.116f,.0062f,scarlet,Fiber);
    Gear::hook(d.child(at({.018f,.14f,0})*rz(.47f)),0.f,false);
    d.box({0,-.076f,0},{.072f,.051f,.042f},gunmetal,Metal);
}
void rungHighlight(Draw g,const Zone& z){
    g.rod(z.a,z.b,.028f,focus,Luminous,10,false);
    for(V p:{z.a,z.b})g.rod(p,mix(p,(z.a+z.b)*.5f,.04f),.044f,focus,Luminous,9);
}
}
void Game::drawWorld(){
    Draw g{actors},t{transparent};
    if(s.phase==Lobby||(s.phase==Manual&&s.prevPhase==Lobby))return;
    if(s.phase==Falling){
        if(!input.vr&&s.fallTime>.54f){
            float f=ease((s.fallTime-.54f)/.8f);
            V p=mix(s.fallBase+Y*1.23f,base(s.course)+V{.17f,.25f,.31f},f);
            Gear::worker(g.child(at(p)*ry(.74f)*rx(1.48f*f)),.62f*f,true);
            shadowSpot(t,base(s.course)+V{0,.023f,.36f},1.66f,1.42f,.77f*f);
        }
        return;
    }
    bool live=s.phase==Live;
    auto focusOf=[&](int id){return live&&(s.hands[0].focus==id||s.hands[1].focus==id);};
    auto barHeld=[&](int id){return (s.hands[0].bar==id||s.hands[1].bar==id);};
    // All tethers are attached to the same points used by the interaction solver.
    if(latched(Body)){
        Gear::harness(g.child(s.body*ry(pi)),true);
        g.child(s.body).ell({0,-.35f,.012f},{.176f,.156f,.149f},0x222d3f,Rubber,14,9);
        auto b=g.child(s.body);
        for(float side:{-1.f,1.f}){
            b.beam({side*.143f,-.21f,-.023f},{side*.167f,-.80f,-.014f},.116f,.146f,0x293853,Rubber);
            b.ell({side*.162f,-.847f,-.062f},{.08f,.088f,.148f},0x172636,Rubber,11,6);
        }
        if(latched(ILine)||latched(YLine)||latched(BlockLine)){
            V root=belt(None);
            Gear::hook(g.child(s.body.moved(root)*rz(.37f)),0,false);
            b.box({0,.077f,-.264f},{.075f,.096f,.066f},0x202830,Rubber);
            b.box({0,.121f,-.257f},{.059f,.009f,.038f},white);
            for(int id:{LeftHook,RightHook}){
                const auto& p=prop(id);if(p.place==Location::Hidden)continue;
                V end=poseOf(id).pt({0,-.092f,0});
                V a=root+Y*.078f;
                g.cable(a,end,p.attached()?.10f:.221f,.0072f,scarlet);
            }
        }
        if(s.course==Tower&&prop(Wrap).place!=Location::World){
            V end=poseOf(Wrap).p;
            g.cable(belt(Wrap),end,.12f,.006f,0xe54432);
            if(latched(Wrap))g.cable(end,belt(RightHook),.22f,.007f,white);
        }
    }
    for(int id=1;id<ItemCount;id++){
        const auto& p=prop(id);
        if(p.place==Location::Hidden||p.place==Location::Worn||id==Loop||id==Crank)continue;
        if(!live&&p.place==Location::Held)continue;
        Pose loc=poseOf(id);
        bool held=heldBy(id)>=0;
        bool active=focusOf(id)||barHeld(id);
        if(id==Machine&&held&&s.hands[heldBy(id)].focus==TargetDrill&&!input.vr)
            loc=at(drillMark+V{0,-.079f,.298f});
        if(id==Wrench&&held&&s.hands[heldBy(id)].focus==TargetBolt&&!input.vr)
            loc=(at(toolboxSpot+Z*.047f)*rz(-.78f*sinf(s.repair*4))).at({0,-.10f,0});
        if(id==Wrench&&held&&input.vr&&s.repair>0)loc=loc*rz(-.27f*sinf(s.repair*5));
        if(id==Device&&s.course==Fire&&p.belt())loc=loc*ry(pi)*rx(-.71f);
        Draw o=g.child(loc);
        unsigned pv=unsigned(actors.v.size()),pii=unsigned(actors.i.size());
        switch(p.tool){
        case Tool::Ladder:
            if(flatDist(loc.p,s.head.p)<23.f)Gear::ladder(o,p.version,id==ShortLadder?2.7f:4.2f,true);
            break;
        case Tool::Button:
            o.rod({},{0,0,.045f},.082f,charcoal);
            o.rod({0,0,.035f},{0,0,s.switched?.05f:.078f},.066f,s.switched?green:orange);
            if(!s.switched)o.text("Нажмите",{0,-.175f,.093f},.074f,white);
            break;
        case Tool::Positioner:
            if(p.place==Location::World)positioner(o);
            else Gear::hook(o,.84f*held,false);
            break;
        case Tool::Harness:
            Gear::harness(o);
            if(id==BadBody){
                o.box({.039f,.279f,.039f},{.061f,.037f,.022f},0x372e29);
                o.path({{.013f,.27f,.048f},{.031f,.284f,.057f},{.046f,.262f,.059f},{.061f,.281f,.054f}},.003f,0xf6b883);
            }
            break;
        default:{
            float state=0;
            if(held&&(p.tool==Tool::SteelHook||p.tool==Tool::Connector||p.tool==Tool::RescueClip))state=.87f;
            if(id==Device)state=s.crank;
            if(id==Pouch)state=s.open?1.f:0.f;
            if(id==Machine)state=s.spin;
            if(id==DownGear)state=barHeld(id)?.8f:0;
            Gear::draw(o,p.tool,state,p.version);
            break;
        }}
        if((active||(id==Device&&focusOf(Crank)))&&actors.v.size()>pv)
            outline(actors,pv,pii,p.tool==Tool::Ladder?.0095f:.0038f,focus);
        if(p.place==Location::World&&id!=Machine&&id!=Lifeline&&id!=RescueEnd&&id!=Switch&&id<ShortLadder){
            float y=s.course==Rescue||s.course==Fire?top+.847f:.904f;
            shadowSpot(t,loc.p.withY(y),p.radius*3.1f,p.radius*2.7f,.60f);
        }
    }
    if(s.course==Rescue){
        V victim=casualty+V{.02f,s.raised-s.lowered,.01f};
        if(s.lowered>0)victim.z+=.21f*sat(s.lowered*2);
        Gear::worker(g.child(at(victim)*ry(pi+.11f)),.26f+.08f*sinf(s.elapsed*1.43f));
        if(!s.oldOff)g.cable(hookPoint+X*.079f,poseOf(OldClip).p,.14f*s.raised,.009f,0xc62035);
        if(latched(Device)){
            V center=poseOf(Device).p;
            V end=poseOf(RescueEnd).p;
            g.cable(center+V{-.082f,0,0},end,s.ropeReady?.012f:.066f,.007f,signal);
            g.rod(center+X*.036f,(center+X*.036f).withY(.08f),.006f,scarlet,Fiber);
            if(s.ropeReady)g.rod(center+X*.10f,poseOf(BrakeItem).p,.007f,signal,Fiber);
        }
    }else if(s.course==Fire){
        if(prop(Device).belt()){
            V p=poseOf(Device).p;
            g.cable(p,poseOf(RescueEnd).p,.04f,.008f,scarlet);
            g.cable(p,p.withY(.02f)+Z*.37f,.12f,.007f,signal);
        }
        // Distant smoke at the far end of the scaffold.
        for(int i=0;i<13;i++){
            float y=fmodf(s.elapsed*.46f+i*.54f,5.6f);
            V p{.20f+.39f*sinf(i*2.1f),top+y,-10.65f+.62f*cosf(i)+.33f*y};
            t.faded(.52f*sat(1.f-y/6)).child(aim(p,s.head.p-p)).rect({},2.8f+y*.29f,2.52f+y*.38f,0x33302b,Halo);
        }
    }else if(s.course==Access){
        V a=belt(None);
        for(int id:{Jumar,DownGear,Safety}){
            if(!latched(id)&&prop(id).place!=Location::Held)continue;
            V end=poseOf(id).pt({0,-.1f,0});
            if(id==Jumar){
                webbing(g,end,poseOf(Loop).p,.023f,false);
                g.hoop(poseOf(Loop).p,.063f,.075f,.009f,focusOf(Loop)?focus:charcoal,focusOf(Loop)?Luminous:Rubber);
            }
            g.cable(a,end,.07f,.007f,id==Jumar?0x303238:scarlet);
            Gear::hook(g.child(at(end)*rz(.71f)),0,false);
        }
        if(latched(Jumar)&&!s.atWork&&!latched(DownGear)){
            V p=ropeTopA.withY(s.feet.y+1.754f);
            t.faded(.28f).box(p,{.268f,.27f,.26f},green,Flat);
        }
    }else if(s.course==Climb){
        V p=poseOf(Lifeline).p;
        webbing(g,{0,7.58f,.21f},p,.029f,true);
    }else if(s.course==Ladder){
        if(s.drilled||s.drillTime>0)g.rod(drillMark,drillMark+Z*.012f,clamp(s.drillTime*.007f,.004f,.017f),charcoal);
        if(s.spinTime>0&&s.drillTime>0&&!s.drilled){
            for(int k=0;k<12;k++){
                float r=fmodf(s.elapsed*4.f+k*.14f,1.f);
                g.ball(drillMark+V{r*.09f*cosf(k*2.f),-r*r*.27f,r*.116f},.003f,0xd1cdc0,Paint,6);
            }
        }
        if(!s.ladderId&&!s.drilled){
            for(float q:{-.31f,.31f})t.faded(.26f).beam(ladderBase+q*X,ladderBase+V{q,4.11f,-.772f},.045f,.055f,green,Flat);
        }
    }
    if(!live)return;
    for(int h:{0,1}){
        if(!tracked(h))continue;
        Hand& hand=s.hands[h];int id=hand.held;
        const Zone* z=zone(hand.focus);
        if(z){
            if(z->id>=TargetRung&&z->id<TargetAnchor)rungHighlight(t.faded(.5f),*z);
            if(id&&z->id>=TargetBelt&&z->id<TargetRung){
                V p=z->nearest(hand.palm.p);
                if(z->id==TargetHead)p=s.head.pt({0,-.09f,-.22f});
                auto mark=t.child(aim(p,s.head.p-p));
                mark.faded(.25f).rect({},.26f,.26f,green,Halo);
                mark.hoop({},.084f,.084f,.0038f,green,Luminous,24);
            }
        }
        if(id&&(accepts(id,TargetBelt)||accepts(id,TargetStow))){
            V q=belt(None);
            t.faded(.35f).child(s.body.moved(q)).box({},{.168f,.12f,.137f},green,Flat);
        }
        Pose handPose=hand.palm;
        if(input.vr){
            handPose=handPose*rx(-.25f)*rz(h==0?-.92f:.92f);
        }else if(hand.climbing){
            handPose=s.body.moved(hand.pivot+V{0,.02f,.051f})*rx(.1f);
        }else {
            handPose=handPose*ry(h==0?-.36f:.36f)*rz(h==0?-.88f:.88f);
        }
        Gear::glove(g.child(handPose),h,hand.curl,down(h,Trigger)?1:hand.curl,latched(Mitts),hand.climbing||hand.pulling);
    }
    if(s.parabolic){
        V pts[32];
        Color c=s.validTeleport?aqua:scarlet;
        for(int i=0;i<32;++i){
            float x=i*s.teleTime/31;pts[i]=s.teleStart+s.teleVelocity*x-Y*(4.905f*x*x);
        }
        t.tube(pts,32,.005f,c,Luminous,6);
        t.child(at(s.landing+Y*.026f)*rx(-pi/2)).hoop({},.23f,.23f,.009f,c,Luminous);
    }
}
void Game::paint(){
    actors.clear();transparent.clear();hud.clear();
    drawWorld();drawHUD();
}
}
