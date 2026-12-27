#pragma once
#include "core/training.hpp"
#include <stdexcept>
#include <functional>
#include <iostream>

namespace height::test {
// Drive the same public input packets as the players. No writes to the session or scoring state.
struct Driver {
    Game g;
    Input in{};
    const bool vr;
    const Session& s;
    int frames=0;
    float step=1.f/72;
    std::function<void(const std::string&,Game&)> onMark;
    std::function<void(Game&)> onFrame;
    explicit Driver(bool headset=false):vr(headset),s(g.s){
        if(vr){
            in.vr=1;in.head=at({0,1.65f,0});
            in.hand[0].buttons=in.hand[1].buttons=Tracked;
            rest(0);rest(1);
            g.input=in;g.lobby();
        }
    }
    void require(bool test,const std::string& reason)const{
        if(test)return;
        auto& a=s.hands[0];auto& b=s.hands[1];
        std::string info=fmt("%s %s  t %.2f  phase %d  pos [%.3f %.3f %.3f]  grip %d/%d  focus %d/%d  bar %d/%d  score %d",
            vr?"XR":"PC",Game::title(s.course),s.elapsed,int(s.phase),s.feet.x,s.feet.y,s.feet.z,
            a.held,b.held,a.focus,b.focus,a.bar,b.bar,s.book.total());
        throw std::runtime_error(reason+"\n"+info+"\n"+g.hint().text+"   "+(s.tipTime>0?s.tip:"")+"   "+s.reason);
    }
    void mark(const std::string& note){
        if(onMark)onMark(note,g);
    }
    void tick(int n=1){
        for(int i=0;i<n;i++){
            g.update(in,step);
            frames++;
            in.lookX=in.lookY=0;
            if(onFrame)onFrame(g);
        }
    }
    void rest(int h){
        if(!vr)return;
        in.hand[h].grip=in.hand[h].pointer=at({h?.328f:-.328f,1.24f,-.243f});
    }
    void key(Key k){in.keys|=k;tick();in.keys&=~k;tick();}
    void press(int h,Button b=Grip){in.hand[h].buttons|=b;tick();}
    void release(int h,Button b=Grip){in.hand[h].buttons&=~b;tick();}
    void click(int h,Button b=Grip){press(h,b);release(h,b);}
    void start(Course c){
        if(s.phase!=Lobby)key(KMenu);
        if(!vr){
            in.cursorX=330.f/800;in.cursorY=(-236+int(c)*99.f)/800;
            click(1);
        }else{
            Pose& r=in.hand[1].pointer;
            V world=g.board.pt({330*.00225f,(236-int(c)*99.f)*.00225f,0});
            r=aim(r.p,s.origin.local(world)-r.p);
            click(1,Trigger);
            rest(1);tick();
        }
        require(s.phase==Live&&s.course==c,"menu selection");
        mark("start");
    }
    void walk(V target){
        for(int i=0;i<1200;i++){
            require(s.phase==Live&&(s.route==Floor||s.route==Deck),"cannot walk");
            V d=(target-s.feet).xz();
            if(d.len()<.023f)break;
            float amount=std::min(1.f,d.len()/(step*(vr?1.46f:2.43f)));
            V walk=s.body.invRot(d.unit()*amount);
            in.walkX=walk.x;in.walkY=-walk.z;
            V was=s.feet;
            tick();
            require(flatDist(was,s.feet)>.0001f,fmt("blocked path to [%.2f %.2f]",target.x,target.z));
            if(s.phase==Review)break;
        }
        in.walkX=in.walkY=0;tick();
        require(s.phase==Review||flatDist(target,s.feet)<.03f,"walk target");
    }
    void look(V target){
        V d=(target-s.head.p).unit();
        if(vr)in.head=aim(in.head.p,s.origin.invRot(d));
        else{
            in.lookX=s.yaw-atan2f(-d.x,-d.z);
            in.lookY=s.pitch-asinf(clamp(d.y,-1.f,1.f));
        }
        tick();
    }
    void reach(V pt,int h=1,Pose orientation={}){
        if(vr){
            Pose& p=in.hand[h].grip;
            p={s.origin.local(pt),s.origin.invRot(orientation.r),s.origin.invRot(orientation.u),s.origin.invRot(orientation.b)};
            in.hand[h].pointer=p;
            tick();
        }else look(pt);
    }
    V center(int id)const{
        auto* z=g.zone(id);
        require(z!=nullptr,fmt("missing zone %d",id));
        return mix(z->a,z->b,.5f);
    }
    void aimFor(int id,V pt,int h=1){
        reach(pt,h);
        require(s.hands[h].focus==id,fmt("target %d [%.2f %.2f %.2f], got %d",id,pt.x,pt.y,pt.z,s.hands[h].focus));
    }
    void aimFor(int id,int h=1){aimFor(id,center(id),h);}
    void grab(int id,int h=1){
        aimFor(id,h);
        press(h);
        if(!vr)release(h);
        require(s.hands[h].held==id,fmt("grab %d",id));
    }
    void put(int target,V pt,int h=1){
        int id=s.hands[h].held;
        aimFor(target,pt,h);
        if(vr)release(h);else click(h);
        require(s.hands[h].held==None&&g.prop(id).fixedAt==target,fmt("drop %d to %d",id,target));
        rest(h);tick();
    }
    void put(int target,int h=1){put(target,center(target),h);}
    void stow(int h=1){
        int id=s.hands[h].held;
        require(id!=None,"empty hand");
        if(vr){
            int slot=id==Mitts?TargetMitts:(id==Helmet||id==MaskItem)?TargetHead:TargetBelt;
            put(slot,h);
        }else key(KBelt);
        require(!s.hands[h].held,"stow item "+std::to_string(id));
        require(g.latched(id)||g.prop(id).belt(),"wear or belt "+std::to_string(id));
    }
    void select(int id,int h=1){
        require(g.onPerson(id),fmt("not on belt %d",id));
        if(vr){
            aimFor(id,h);press(h);
            if((!s.hands[h].held&&!s.hands[h].pulling)||id==Lifeline)release(h);
        }else{
            if(g.hint().item!=id||s.selectTime>0){
                for(int i=0;i<ItemCount;i++){
                    key(KInventory);
                    if(s.selection==id)break;
                }
                require(s.selection==id,fmt("inventory selection %d",id));
            }
            key(KContext);
        }
        require(s.hands[h].held==id||id==Lifeline||id==Pouch||s.hands[h].pulling,fmt("select %d",id));
    }
    void equip(Course c,bool invalid=false){
        start(c);
        auto p=Game::station(c);
        auto atTable=[&](int id){
            walk(p+V{g.prop(id).home.p.x-p.x,0,.62f});
            if(vr)look(g.prop(id).home.p);
        };
        if(invalid){
            atTable(BadBody);grab(BadBody);
            if(vr){aimFor(TargetBelt);release(1);}else key(KBelt);
            require(!g.latched(BadBody)&&!s.book.errors.empty(),"bad harness");
        }
        for(int id:{Body,Helmet,Mitts}){
            atTable(id);grab(id);stow();
        }
        if(c==Access){
            for(int id:{Safety,Jumar,DownGear}){atTable(id);grab(id);stow();}
        }else{
            int id=c==Ladder?ILine:YLine;
            atTable(id);grab(id);stow();
            if(c==Tower){atTable(Wrap);grab(Wrap);stow();}
        }
        require(g.equipped(),"PPE not equipped");
        mark("ppe");
    }
    void success(){
        require(s.phase==Review&&s.success,"no successful review");
        require(s.book.total()==100,fmt("score %d",s.book.total()));
        require(g.best[s.course]==100&&g.reportId>=1&&g.latestReport.find("100;100")!=std::string::npos,"incomplete report");
        std::cout<<(vr?"XR":"PC")<<"  "<<Game::title(s.course)<<"  100/100   "<<clockText(s.elapsed)<<"\n";
        mark("review");
    }
    void rescue(){
        start(Rescue);
        walk({.10f,top,-1.25f});
        grab(Device);
        walk({.08f,top,-.142f});
        put(TargetAnchor);
        mark("winch");
        grab(RescueEnd);put(TargetVictim);
        require(s.ropeReady,"rescue line");
        aimFor(Crank);press(1);
        if(vr)press(1,Trigger);
        tick(108);
        if(vr)release(1,Trigger);
        release(1);
        require(s.raisedOnce&&s.raised>.13f,"wheel");
        aimFor(OldClip);click(1);
        require(s.oldOff,"old clip");
        walk({.12f,top,-1.21f});grab(RadioItem);click(1,Trigger);
        require(s.called&&s.book.total()==45,"radio");
        put(TargetStore);
        walk({.08f,top,-.142f});
        aimFor(BrakeItem);press(1);
        if(vr)press(1,Trigger);
        tick(192);mark("lower");tick(252);
        success();
    }
    void fire(){
        start(Fire);
        walk({.11f,top,-2.16f});grab(MaskItem);stow();
        walk({.10f,top,-1.21f});grab(Device);stow();
        walk({.10f,top,-.143f});
        select(RescueEnd);put(TargetAnchor);
        require(s.ropeReady,"fire system");
        if(vr){grab(LeftHook);stow();}
        else{key(KLeft);stow(0);}
        require(!g.latched(LeftHook),"release rail");
        if(vr){select(BrakeItem);press(1,Trigger);}
        else{
            // The context key also operates the brake in the chest slot.
            key(KContext);
        }
        require(s.startedDown,"pull brake");
        tick(159);mark("evacuate");tick(300);
        success();
    }
    void pull(int target,V point,float delta,int hand=1,bool keep=false){
        aimFor(target,point,hand);
        press(hand);
        require(s.hands[hand].climbing,"rung could not be gripped");
        lift(delta,hand);
        if(!keep)release(hand);
    }
    void lift(float delta,int hand=1){
        float initial=s.feet.y;
        require(s.hands[hand].climbing,"missing grip");
        for(int i=0;i<600;i++){
            float rest=delta+initial-s.feet.y;
            if(fabsf(rest)<.001f||s.route!=LadderRoute||s.phase!=Live)break;
            if(vr)in.hand[hand].grip.p.y-=clamp(rest,-.020f,.020f);
            else in.walkY=clamp(rest/(step*1.31f),-1.f,1.f);
            float old=s.feet.y;tick();
            require(s.phase!=Live||fabsf(s.feet.y-old)>.00001f,fmt("climbing stalled with %.3f left",rest));
        }
        in.walkY=0;
        require(s.phase!=Live||fabsf(s.feet.y-delta-initial)<.09f,"did not reach rung");
    }
    void scaffold(bool fail=false,bool wrong=false,bool unclipped=false){
        equip(Climb,fail);
        walk({2.6f,0,3.54f});walk({2.6f,0,1.56f});
        walk({.06f,0,1.56f});walk(climbBase);
        if(!unclipped){
            grab(Lifeline);stow();
            require(g.covered(),"traveller");
        }
        mark("traveller");
        if(fail){
            pull(TargetRung+5,{.14f,1.50f,.12f},.6f);
            pull(TargetRung+7,{-.14f,2.1f,.12f},.6f,0,true);
            if(unclipped){
                tick(380);
                require(s.phase==Live&&s.feedback==-15&&s.safetyLoss==15,"delayed penalty");
            }else select(Lifeline);
            release(0);tick(65);
            require(s.phase==Falling,"fall state");
            mark("fall");
            tick(385);
            require(!s.success&&s.phase==Review&&s.book.total()==70,"expected failed review with 70/100");
            require(s.book.rows[1].points==45&&g.latestReport.find("-15")!=std::string::npos,"safety penalty");
            mark("failed");std::cout<<(vr?"XR":"PC")<<"  Срыв  70/100, штраф -15\n";return;
        }
        for(int i=0;i<12;i++){
            int h=i%2;
            float y=s.feet.y+1.5f;
            if(y>7.20f)pull(TargetRail+5+h,{h?.39f:-.39f,y,.12f},.6f,h);
            else pull(TargetRung+5+i*2,{h?.22f:-.22f,y,.12f},.6f,h);
            if(i==6)mark("high");
            if(wrong&&i==9){
                if(vr)grab(LeftHook,0);else key(KLeft);
                put(TargetRung+24,{.25f,top,.12f},0);
                require(s.safetyLoss==10&&s.feedback==-10&&s.book.total()==25,"wrong attachment penalty");
                mark("penalty");
                if(vr)grab(LeftHook,0);else key(KLeft);
                stow(0);
            }
        }
        require(s.route==Deck&&s.atWork,"enter deck");
        if(vr)grab(LeftHook,0);else key(KLeft);
        put(TargetRail,{.68f,top+1.11f,-.235f},0);
        require(g.latched(LeftHook),"deck safety");
        select(Lifeline);
        require(!g.latched(Lifeline)&&g.covered(),"change over to rail");
        walk({0,top,-3.39f});
        if(vr){in.head.p.y=1.03f;tick();}
        grab(Machine);stow();
        if(vr){in.head.p.y=1.65f;tick();}
        mark("drill");
        walk({0,top,-.181f});
        grab(Lifeline);stow();
        if(vr)grab(LeftHook,0);else key(KLeft);
        stow(0);
        require(!g.latched(LeftHook)&&g.latched(Lifeline),"change over to traveller");
        for(int i=0;i<12;i++){
            int h=i%2;
            float y=s.feet.y+.9f;
            if(y>7.21f)pull(TargetRail+5+h,{h?.39f:-.39f,y,.12f},-.6f,h);
            else pull(TargetRung+3+(12-i)*2,{h?.22f:-.22f,y,.12f},-.6f,h);
        }
        if(!wrong)success();
        else{
            require(s.phase==Review&&s.success&&s.book.total()==90,"wrong point result");
            require(g.latestReport.find("-10")!=std::string::npos,"missing penalty in report");
            std::cout<<(vr?"XR":"PC")<<"  Неверная точка  90/100, штраф -10\n";
        }
    }
    void ladder(){
        equip(Ladder);
        auto p=Game::station(Ladder);
        walk(p+Z*.66f);
        walk({13,0,-20.5f});
        walk({16.77f,0,-20.5f});
        walk({16.77f,0,-22.67f});
        grab(GoodLadder);walk({13,0,-22.26f});
        put(TargetStand,{13,1.22f,-22.82f});
        walk({13.49f,0,-22.96f});
        aimFor(Switch);click(1);
        require(s.switched,"switch");
        walk(Game::base(Ladder));
        mark("ladder");
        for(int i=0;i<4;i++){
            int h=i%2,id=TargetRung+5+i*2;
            pull(id,center(id)+X*(h?.182f:-.182f),.60f,h,i==3);
        }
        require(s.atWork,"top of ladder");
        if(vr)grab(LeftHook,0);else key(KLeft);
        put(TargetAnchor,0);
        require(g.covered(),"ladder tied in");
        release(1);grab(Machine);
        V drillPos=vr?drillMark+V{0,-.079f,.297f}:drillMark;
        aimFor(TargetDrill,drillPos);
        press(1,Trigger);tick(90);mark("boring");tick(82);release(1,Trigger);
        require(s.drilled,"drill action");
        stow();
        int id=TargetRung+11;
        aimFor(id,center(id)+X*.19f);
        press(1);
        require(s.hands[1].climbing,"prepare for ladder descent");
        if(vr)grab(LeftHook,0);else key(KLeft);
        stow(0);
        lift(-.6f);release(1);
        for(int i=1;i<4;i++){
            int h=(i+1)%2;id=TargetRung+11-i*2;
            pull(id,center(id)+X*(h?.17f:-.17f),-.60f,h);
        }
        require(s.route==Floor&&s.phase==Live,"ladder descent");
        aimFor(GoodLadder,center(GoodLadder));
        grab(GoodLadder);
        walk({16.78f,0,-22.50f});
        put(TargetRack,{16.79f,1.25f,-23.13f});
        walk({16.78f,0,-20.1f});
        walk({13.37f,0,-20.1f});
        walk({13.37f,0,-19.12f});
        select(Machine);
        put(TargetStore);
        if(s.phase==Live){walk({13,0,-19.15f});walk({13,0,-17.4f});if(s.phase==Live)walk(s.spawn);}
        success();
    }
    void ropeAccess(){
        equip(Access);
        walk(Game::station(Access)+Z*.64f);
        walk(Game::base(Access));
        select(Safety);
        put(TargetBackup,ropeTopB.withY(1.38f));
        require(g.latched(Safety),"backup at rope");
        select(Jumar);
        put(TargetAscend,ropeTopA.withY(1.18f));
        require(g.latched(Jumar)&&s.route==Line,"jumar at rope");
        for(int i=0;i<20&&!s.atWork;i++){
            if(s.safetyY-s.feet.y<1.10f){
                aimFor(Safety);
                press(1);
                if(vr)reach(ropeTopB.withY(s.feet.y+1.79f));
                tick(58);release(1);
                require(s.safetyY>s.feet.y+1.52f,"backup advance");
            }
            aimFor(Jumar);press(1);
            if(vr)reach(ropeTopA.withY(s.feet.y+1.77f));
            tick(36);release(1);
            require(s.stroke>.2f,"advance ascender");
            if(i==5)mark("jumar");
            if(vr){aimFor(Loop);press(1);}
            else in.walkY=1;
            tick(53);in.walkY=0;
            if(vr)release(1);
        }
        require(s.atWork,"ascent completed");
        grab(Machine);stow();
        select(DownGear);
        put(TargetAscend,ropeTopA.withY(s.feet.y+1.05f));
        grab(Jumar);stow();
        require(g.latched(DownGear)&&!g.latched(Jumar),"transfer to descender");
        aimFor(DownGear);
        press(1);
        if(vr)press(1,Trigger);
        tick(180);mark("rappel");tick(240);
        release(1);if(vr)release(1,Trigger);
        require(s.phase==Live&&s.route==Floor&&s.book.total()==70,"unlink after landing");
        aimFor(Safety);click(1);
        aimFor(DownGear);click(1);
        require(!g.latched(Safety)&&!g.latched(DownGear),"release both rope links");
        walk(Game::station(Access)+Z*.69f);
        if(s.phase==Live)walk(s.spawn);
        success();
    }
    void tower(){
        equip(Tower);
        walk(Game::station(Tower)+Z*.64f);
        walk(Game::base(Tower));
        auto hook=[&](int side,bool latch,float above){
            int id=side?RightHook:LeftHook;
            if(vr)grab(id,side);
            else key(side?KRight:KLeft);
            if(latch){
                V point=mast+V{side?.64f:-.64f,s.feet.y+above,.02f};
                put(TargetRail+side,point,side);
                require(g.latched(id)&&g.covered(),"covered on mast");
            }else stow(side);
        };
        auto rung=[&](int number,float dy,int hand){
            int id=TargetRung+number;
            auto* z=g.zone(id);
            require(z!=nullptr,"missing mast segment");
            V pt=mix(z->a,z->b,hand?.634f:.366f);
            pull(id,pt,dy,hand);
        };
        hook(0,true,1.53f);
        int attached=0;
        for(int i=0;i<12;i++){
            int h=i%2;
            if(i){
                hook(h,true,1.53f);
                hook(attached,false,0);
                attached=h;
            }
            rung(2+i,i==11?.52f:.58f,1-h);
            if(i==6)mark("tower");
        }
        require(s.atWork,"top of mast");
        select(Wrap);
        int other=1-attached;
        put(TargetRail+other,mast+V{other?.64f:-.64f,s.feet.y+1.53f,.02f});
        require(g.latched(Wrap),"positioning lanyard");
        if(vr)select(Pouch);else key(KBelt);
        require(s.open,"open pouch");
        select(Nut);put(TargetBolt);
        require(g.latched(Nut),"bolt");
        select(Wrench);
        aimFor(TargetBolt,toolboxSpot-(vr?Y*.096f:V{}));
        press(1,Trigger);tick(61);mark("wrench");tick(59);release(1,Trigger);
        require(s.fixed,"tighten bolt");stow();
        if(vr)select(Pouch);else key(KBelt);
        grab(Wrap);stow();
        require(!g.latched(Wrap),"release positioning lanyard");
        for(int i=0;i<12;i++){
            int h=1-attached;
            hook(h,true,.909f);
            hook(attached,false,0);attached=h;
            rung(14-i,i==11?-.52f:-.58f,1-h);
        }
        success();
    }
}; 
}
