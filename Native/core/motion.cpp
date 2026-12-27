#include "training.hpp"

namespace height {
namespace {
bool hanging(int id){return id==Jumar||id==Safety||id==DownGear||id==Crank||id==BrakeItem||id==Loop;}
}
void Game::updatePoses(){
    Pose facing=ry(s.yaw);
    V yawCenter=input.vr?s.stageCenter.p.xz():V{};
    s.origin=facing.moved(s.feet-facing.rot(yawCenter));
    if(input.vr){
        s.head=s.origin*input.head;
    }else{
        s.head=s.origin.at({0,s.viewHeight,0})*rx(s.pitch);
    }
    V dir=s.head.forward().xz().unit();
    if(dir.len2()<.5f)dir=facing.forward();
    // Keep hip slots still while looking down to reach a carabiner.
    Pose torso=input.vr&&s.head.forward().y<-.63f&&s.body.p.y>s.feet.y?
        s.body:aim(s.head.p,dir);
    float hip=s.feet.y+clamp((s.head.p.y-s.feet.y)*.60f,.53f,1.10f);
    s.body=torso.moved(s.head.p.withY(hip));
    for(int h:{0,1}){
        auto& hand=s.hands[h];
        if(input.vr){
            hand.palm=s.origin*input.hand[h].grip;
            hand.ray=s.origin*input.hand[h].pointer;
        }else{
            float k=h?1.f:-1.f;
            bool busy=hand.held!=None;
            V p=s.head.pt({k*(busy?.172f:.264f),busy?-.162f:-.252f,busy?-.493f:-.502f});
            if(!busy)p.y+=.008f*sinf(s.walkCycle+h*pi);
            if(hand.climbing)p=hand.pivot;
            if(hand.pulling)p=poseOf(hand.bar).p;
            if(hand.held==Machine&&hand.focus==TargetDrill){
                p=drillMark+V{.0f,-.079f,.298f};
            }
            if(hand.held==Wrench&&hand.focus==TargetBolt)p=toolboxSpot-Y*.102f+Z*.046f;
            hand.palm=s.head.moved(p);
            hand.ray=s.head;
        }
    }
}
void Game::prepareInput(){
    if(!input.vr){
        s.yaw-=input.lookX;s.pitch=clamp(s.pitch-input.lookY,-1.521f,1.49f);
        s.viewHeight=approach(s.viewHeight,(input.keys&KCrouch)?1.21f:1.65f,3.8f*dt);
    }
    if(fabsf(input.turn)>.71f&&!s.turned){
        s.yaw+=(input.turn>0?-1:1)*pi/6;s.turned=true;s.flash=.111f;
    }
    if(fabsf(input.turn)<.32f)s.turned=false;
    if(key(KRecenter)||pressed(0,ClickStick)){
        s.stageCenter=input.head;s.pitch=0;
        s.yaw=(s.course==Rescue||s.course==Fire?pi:0.f)+atan2f(input.head.forward().x,-input.head.forward().z);
        s.flash=.14f;
    }
    updatePoses();
}
void Game::beginBar(int h,const Zone& z){
    if(s.route==Line||s.route==Lowering)return;
    if(s.course==Rescue||s.course==Fire)return;
    if(s.course==Ladder&&(!s.ladderId||!s.switched)){advise("Нажмите кнопку справа от лестницы");return;}
    if(!equipped()){advise("Проверьте СИЗ перед подъёмом");return;}
    if(s.route==Floor||s.route==Deck){
        if(flatDist(s.feet,base(s.course))>1.24f){advise("Подойдите ближе к перекладинам");return;}
        if(s.course==Climb&&s.route==Deck&&!latched(Lifeline)){
            advise("Вернитесь к вертикальной линии у края настила");return;
        }
        s.leavingDeck=s.route==Deck;
        s.route=LadderRoute;
        altitude(s.feet.y);
        if(s.leavingDeck){
            s.flash=.17f;
            if(!input.vr){s.yaw=0;s.pitch=-.70f;}
        }
    }
    auto& hand=s.hands[h];
    hand.climbing=true;hand.bar=z.id;
    hand.start=hand.palm.p;
    hand.pivot=z.nearest(input.vr?hand.palm.p:s.head.p+V{h?.167f:-.167f,0,0}+s.head.forward()*.53f);
    hand.heldTime=0;
    s.freeTime=0;
    play(snd_rung,.42f);pulse(h,.46f);
}
void Game::releaseBar(int h){
    auto& hand=s.hands[h];
    bool pulling=hand.pulling;
    if(pulling&&hand.bar==Jumar&&!latched(DownGear)){
        if(s.jumarY>s.feet.y+1.49f)s.stroke=std::max(s.stroke,s.jumarY-s.feet.y-1.11f);
    }
    if(pulling&&hand.bar==Loop&&s.stroke<=.01f)s.jumarY=s.feet.y+1.09f;
    if(hand.climbing)s.freeTime=0;
    hand.bar=None;hand.climbing=hand.pulling=hand.assisted=false;
}
void Game::altitude(float y){
    s.feet=base(s.course).withY(clamp(y,0.f,height()));
    if(s.course==Ladder)s.feet.z-=s.feet.y*.188f;
    if(s.feet.y>.7f)s.airborne=true;
    if(s.feet.y>=height()-.014f){
        s.feet.y=height();
        s.atWork=true;
    }
}
void Game::walk(V delta){
    if(!delta.len2())return;
    if(s.route==Deck){
        V p=yard.move(s.feet,delta);
        p.x=clamp(p.x,-.457f,.457f);p.z=clamp(p.z,-14.0f,-.071f);
        if(latched(Lifeline)&&p.z<-.65f){p.z=-.65f;advise("Перестегнитесь на горизонтальную линию",.38f);}
        for(int id:{LeftHook,RightHook}){
            auto& o=prop(id);
            if(!o.attached())continue;
            if(o.fixedAt>=TargetRail&&o.fixedAt<TargetRail+4){
                o.base.p.z=clamp(p.z,-13.95f,-.042f);
            }else if(flatDist(o.base.p,p)>1.21f&&flatDist(o.base.p,p)>flatDist(o.base.p,s.feet)){
                advise("Строп натянут. Перенесите карабин",.5f);return;
            }
        }
        s.feet=p;
    }else if(s.route==Floor){
        V next=yard.move(s.feet,delta);
        if(s.course==Climb&&latched(Lifeline)&&flatDist(next,climbBase)>1.41f)return;
        if(s.course==Access&&(latched(Safety)||latched(DownGear))&&flatDist(next,base(Access))>1.3f)return;
        if(s.course==Tower&&(latched(LeftHook)||latched(RightHook))&&flatDist(next,base(Tower))>1.45f)return;
        if(s.course==Climb&&fabsf(next.x)<.64f&&next.z<.4f&&next.z>-.2f)next.z=.4f;
        s.feet=next;
    }
    s.walkCycle+=delta.len()*3.8f;
}
void Game::updateTeleport(){
    s.parabolic=false;
    if(s.route!=Floor&&s.route!=Deck){s.teleportHeld=false;return;}
    int h=down(0,Teleport)?0:1;
    if(down(h,Teleport)&&tracked(h)){
        s.teleportHeld=true;s.parabolic=true;
        const auto& ray=s.hands[h].ray;
        s.teleStart=ray.p;
        s.teleVelocity=ray.forward()*4.25f+Y*.64f;
        float startHeight=std::max(0.f,s.teleStart.y-s.feet.y);
        float v=s.teleVelocity.y;
        s.teleTime=(v+sqrtf(v*v+2*9.81f*startHeight))/9.81f;
        s.landing=(s.teleStart+s.teleVelocity*s.teleTime).withY(s.feet.y);
        s.validTeleport=flatDist(s.landing,s.feet)<5.4f&&yard.clear(s.feet,s.landing);
        if(s.route==Deck)s.validTeleport&=fabsf(s.landing.x)<.46f&&s.landing.z> -13.94f&&s.landing.z<-.10f;
        if(s.course==Climb&&s.route==Floor&&fabsf(s.landing.x)<.68f&&s.landing.z<.42f)s.validTeleport=false;
        if(latched(Lifeline)||latched(Safety)||latched(DownGear)||s.route==Lowering)s.validTeleport=false;
        if(s.course==Tower&&(latched(LeftHook)||latched(RightHook)))s.validTeleport=false;
    }else if(s.teleportHeld){
        if(s.validTeleport&&(!input.vr||tracked(0)||tracked(1))){walk(s.landing-s.feet);s.flash=.16f;}
        s.teleportHeld=false;
    }
}
void Game::trackLine(){
    if(s.course!=Access||s.route!=Line)return;
    float y=s.feet.y;
    if(s.stroke>.01f&&!latched(DownGear)){
        bool pedal=false;
        for(int h:{0,1})if(s.hands[h].pulling&&s.hands[h].bar==Loop)pedal=true;
        if(pedal||(!input.vr&&input.walkY>.1f)||down(0,Trigger)||down(1,Trigger)){
            if(s.safetyY<y+.44f){
                advise("Передвиньте страховочный зажим вверх",.4f);
                return;
            }
            float d=std::min(s.stroke,dt*1.05f);
            altitude(y+d);s.stroke-=d;
            if(s.stroke<=.01f){s.stroke=0;s.jumarY=s.feet.y+1.09f;pulse(s.lastHand);}
        }
    }
}
void Game::updateMotion(){
    updateTeleport();
    V move={input.walkX,0,-input.walkY};
    if(move.len2()>1)move=move.unit();
    if(s.route==Floor||s.route==Deck){
        if(!s.parabolic)walk(s.body.rot(move)*(dt*((input.keys&KSlow)?.65f:input.vr?1.46f:2.43f)));
    }else if(s.route==LadderRoute){
        int count=0;float pull=0;
        for(int h:{0,1}){
            Hand& hand=s.hands[h];if(!hand.climbing)continue;
            count++;
            if(input.vr)pull+=clamp(hand.start.y-hand.palm.p.y,-dt*2.35f,dt*2.35f);
        }
        if(!input.vr&&count){
            pull=input.walkY*dt*1.31f;

        }else if(count)pull/=count;
        if(latched(Wrap)&&fabsf(pull)>.0001f){pull=0;advise("Снимите строп позиционирования",.4f);}
        if(s.course==Tower&&pull!=0){
            for(int id:{LeftHook,RightHook}){
                if(!latched(id))continue;
                const auto& a=prop(id).base.p;
                float d=s.feet.y+1.f-a.y;
                if((d+pull>1.54f&&pull>0)||(d+pull<-1.62f&&pull<0)){
                    advise("Строп натянут. Переставьте нижний карабин",.52f);pull=0;break;
                }
            }
        }
        if(s.course==Ladder&&(latched(LeftHook)||latched(RightHook))&&s.feet.y<2.1f&&pull<0){advise("Верните карабин на пояс для спуска",.48f);pull=0;}
        if(s.course==Climb&&pull<0&&s.atWork&&(latched(LeftHook)||latched(RightHook))){
            for(int id:{LeftHook,RightHook})if(prop(id).attached()&&prop(id).fixedAt>=TargetRail&&s.feet.y<top-.34f){
                advise("Верните карабин с поручня на пояс",.6f);pull=0;
            }
        }
        if(count>0){
            float old=s.feet.y;
            altitude(old+pull);
            if(int(old/.30f)!=int(s.feet.y/.30f)){
                play(snd_rung,.34f);s.walkCycle+=pi;
                for(int h:{0,1})if(s.hands[h].climbing){
                    pulse(h,.20f);
                    if(!input.vr)s.hands[h].pivot=base(s.course)+V{h?.148f:-.148f,s.feet.y+1.23f,-.39f};
                }
            }
            if(s.feet.y<top-.19f)s.leavingDeck=false;
            if(s.course==Climb&&s.feet.y>=top-.08f&&pull>0&&!s.leavingDeck){
                s.route=Deck;s.feet={0,top,-.238f};s.atWork=true;s.flash=.135f;
                releaseBar(0);releaseBar(1);
            }
            if(s.route==LadderRoute&&s.feet.y<=.01f&&pull<0){
                s.route=Floor;s.feet=base(s.course);releaseBar(0);releaseBar(1);
            }
        }
    }else if(s.route==Line)trackLine();
    if(s.course==Fire&&s.startedDown){
        s.route=Lowering;
        s.feet.y=std::max(0.f,s.feet.y-dt*1.32f);
        if(s.feet.y<=.01f)finish(true,"Эвакуация завершена");
    }
}
void Game::processHands(){
    s.selectTime-=dt;
    if(!input.vr&&key(KInventory)){
        s.selectTime=0;
        for(int j=1;j<=ItemCount;j++){
            int id=(s.selection+j)%ItemCount;
            if(onPerson(id)){s.selection=id;s.selectTime=4;break;}
        }
        if(s.selectTime<=0)advise("На поясе нет свободных предметов");
    }
    const int contextHand=(s.hands[1].climbing||s.hands[1].pulling)?0:1;
    for(int h:{0,1}){
        Hand& hand=s.hands[h];
        if(!tracked(h)){
            // Keep a grip through a short tracking interruption, never create a new attachment.
            hand.focus=None;continue;
        }
        hand.focus=nearest(h);
        hand.heldTime+=dt;
        bool active=hand.held||hand.pulling||hand.climbing;
        bool grab=pressed(h,Grip),trig=pressed(h,Trigger);
        if(!input.vr&&h==contextHand&&key(KContext)){
            if(hand.held){
                if(hand.focus==TargetBolt||hand.focus==TargetDrill)use(h,dt);
                else if(hand.focus)letGo(h);
            }else{
                int wanted=s.selectTime>0?s.selection:hint().item;
                if(onPerson(wanted)){take(h,wanted);s.selectTime=0;}
                else if(hand.focus)take(h,hand.focus);
            }
        }
        if(!input.vr&&(h==0?key(KLeft):key(KRight))&&!hand.climbing&&!hand.pulling){
            if(!hand.held)take(h,h==0?LeftHook:RightHook);
            else if(hand.held==(h==0?LeftHook:RightHook))deposit(h,hand.focus?hand.focus:TargetBelt);
        }
        if(grab&&!active){
            if(hand.focus)take(h,hand.focus);
            else if(!input.vr&&s.route==LadderRoute){
                int near=s.course==Tower?int((s.feet.y+1.12f)/1.16f+.5f)*2:int((s.feet.y+1.12f)/.30f+.5f);
                const auto* z=zone(TargetRung+clamp(near,1,s.course==Climb?24:13));
                if(z)beginBar(h,*z);
            }
        }else if(!input.vr&&grab&&hand.held){
            if(hand.held==Machine&&hand.focus==TargetDrill)hand.assisted=true;
            else if(hand.held==Wrench&&hand.focus==TargetBolt)hand.assisted=true;
            else if(hand.held==RadioItem&&!s.called)use(h,dt);
            else letGo(h);
        }else if(trig&&!active&&hand.focus){
            if(hand.focus==Pouch||hand.focus==Switch||hand.focus==OldClip||
               (hanging(hand.focus)&&prop(hand.focus).attached())||
               hand.focus==Crank||hand.focus==BrakeItem||(hand.focus==Lifeline&&latched(Lifeline)))
                take(h,hand.focus);
        }
        if(hand.held&&(down(h,Trigger)||(!input.vr&&hand.assisted&&down(h,Grip))))use(h,dt);
        if(hand.pulling){
            auto& p=s.hands[h];
            int id=hand.bar;
            auto soundTick=[&](){
                if(s.ratchetNoise<=0){play(snd_slide,.51f);s.ratchetNoise=.74f;pulse(h,.25f);}
            };
            bool motor=down(h,Trigger)||!input.vr;
            if(id==Safety&&s.route==Line){
                float want=input.vr?p.palm.p.y:s.feet.y+(s.startedDown?.66f:1.76f);
                s.safetyY=approach(s.safetyY,clamp(want,s.feet.y+.46f,s.feet.y+1.98f),dt*2.02f);
                if(fabsf(want-s.safetyY)>.04f)soundTick();
            }else if(id==Jumar&&s.route==Line&&!s.atWork&&!latched(DownGear)){
                float want=input.vr?p.palm.p.y:s.feet.y+1.79f;
                s.jumarY=approach(s.jumarY,clamp(want,s.feet.y+.95f,s.feet.y+1.88f),dt*1.87f);
                if(s.jumarY>=s.feet.y+1.63f&&s.stroke<=.01f){
                    s.stroke=s.jumarY-s.feet.y-1.09f;
                    soundTick();releaseBar(h);
                }
            }else if(id==DownGear&&s.route==Line&&motor){
                s.startedDown=true;soundTick();
                altitude(s.feet.y-dt*1.13f);
                s.safetyY=std::min(s.safetyY,s.feet.y+1.63f);
                if(s.feet.y<.01f){
                    releaseBar(h);s.route=Floor;s.feet=base(Access);
                    advise("Вы на земле. Отсоедините оба карабина");return;
                }
            }else if(id==Crank&&s.course==Rescue){
                V c=poseOf(Crank).p;
                V a=hand.previous-c,b=hand.palm.p-c;
                float turn=fabsf(atan2f(a.x*b.y-a.y*b.x,a.x*b.x+a.y*b.y));
                turn=std::min(turn,dt*8.f);
                if(motor)turn=std::max(turn,dt*3.1f);
                if(turn>.001f){
                    s.crank+=turn;
                    if(!s.oldOff){
                        s.raised=std::min(.15f,s.crank*.035f);
                        if(s.raised>.13f&&!s.raisedOnce){s.raisedOnce=true;pulse(h);advise("Исходный карабин разгружен");}
                    }else if(s.called)s.lowered+=turn*.32f;
                    soundTick();
                }
            }else if(id==BrakeItem){
                bool pulled=motor||p.start.y-p.palm.p.y>.045f;
                if(pulled&&s.course==Fire&&!s.startedDown){
                    if(s.feet.z<-.84f){advise("Подойдите к краю настила",.6f);}
                    else{
                        s.startedDown=true;s.feet.z=.69f;s.feet.x=.16f;s.flash=.16f;award(2);
                        play(snd_reel);releaseBar(h);
                    }
                }else if(pulled&&s.course==Rescue&&s.called&&s.oldOff){
                    s.lowered+=dt*1.23f;s.crank+=dt*3.22f;soundTick();
                }
            }
            hand.previous=hand.palm.p;
        }
        if(released(h,Grip))hand.assisted=false;
        if((hand.climbing||hand.pulling)&&!down(h,Grip)&&!down(h,Trigger)&&!(input.keys&KContext))releaseBar(h);
        else if(input.vr&&!down(h,Grip)&&hand.held)letGo(h);
        float goal=hand.climbing||hand.pulling?.89f:hand.held?.72f:down(h,Grip)?.86f:.075f;
        hand.curl=approach(hand.curl,goal,dt*7.4f);
    }
    if(!input.vr&&key(KBelt)){
        int h=s.hands[1].held?1:0;int id=s.hands[h].held;
        if(id!=None){
            int target=(id==Helmet||id==SpareHelmet||id==MaskItem)?TargetHead:id==Mitts?TargetMitts:TargetBelt;
            if(!deposit(h,target)&&s.tipTime<=0)advise("Предмет нельзя закрепить здесь");
        }else if(s.course==Tower&&s.atWork)take(1,Pouch);
        else advise("Сначала возьмите предмет");
    }
}

void Game::updateSafety(){
    if(s.phase!=Live||s.route==Lowering)return;
    const bool ladder=s.route==LadderRoute;
    bool gripping=s.hands[0].climbing||s.hands[1].climbing;
    bool exposed=inDanger()&&!covered();
    bool uncoveredLadder=s.course==Ladder&&s.route==LadderRoute&&!latched(LeftHook)&&!latched(RightHook);
    if(exposed&&!uncoveredLadder){
        s.missingTime+=dt;
        if(!s.wasUnsafe&&s.missingTime>5.f){
            s.wasUnsafe=true;
            problem("Карабин долго не пристёгнут",15);
            pulse(0,.68f);pulse(1,.68f);
        }
    }else {s.wasUnsafe=false;s.missingTime=0;}
    if(ladder&&!covered()&&!gripping&&s.feet.y>.33f){
        s.freeTime+=dt;
        if(s.freeTime>.48f){
            if(!s.wasUnsafe)problem("Карабин не используется",15);
            fall("Падение без использования страховки");
        }
    }else s.freeTime=0;
    if(s.phase!=Live)return;
    // On a ladder we can still hold on after losing protection. A fall starts on release.
    if((s.route==Deck||s.route==Line)&&s.missingTime>1.05f){
        if(!s.wasUnsafe)problem("Карабин не используется",15);
        fall("Падение без использования страховки");
    }
    if(ladder&&s.feet.y<=.33f&&!gripping&&!covered()){
        s.route=Floor;s.feet=base(s.course);
    }
}
void Game::updateCourse(){
    if(s.phase!=Live)return;
    if(s.elapsed>=s.limit){s.limitReached=true;finish(false,"Время вышло");return;}
    if(s.course==Rescue&&s.lowered>=top-.17f){
        s.lowered=top-.17f;award(2);finish(true,"Пострадавший передан напарнику");
    }
    if(s.course==Ladder&&s.switched&&(latched(LeftHook)||latched(RightHook))&&s.atWork){
        award(1);award(2);
    }
    if(s.course==Ladder&&s.route==Floor&&s.drilled&&prop(Machine).place==Location::Returned&&
        prop(GoodLadder).place==Location::Returned&&flatDist(s.feet,s.spawn)<.81f){
        award(5);finish(true,"Инструменты возвращены");
    }
    if(s.route==Floor&&s.airborne&&s.atWork&&s.feet.y<.01f){
        if(s.course==Access&&s.startedDown&&!latched(DownGear)&&!latched(Safety)
            &&prop(Machine).belt()&&flatDist(s.feet,s.spawn)<.81f){
            finish(true,"Пройдено успешно");
        }
        if(s.course==Tower&&s.fixed){
            if(s.hands[0].held==Wrench||s.hands[1].held==Wrench)advise("Уберите ключ в ящик");
            else finish(true,"Антенна закреплена. Спуск завершён");
        }
        if(s.course==Climb&&prop(Machine).belt())finish(true,"Дрель доставлена на землю");
    }
}
void Game::update(const Input& frame,float seconds){
    input=frame;dt=clamp(seconds,.0001f,.067f);
    cues.clear();
    for(Hand& h:s.hands)h.haptic=0;
    s.flash=std::max(0.f,s.flash-dt);
    if(key(KMute))sound=!sound;
    if(key(KGuide)||pressed(0,Help)||pressed(1,Help))guide=!guide;
    if(key(KMenu)){lobby();last=input;return;}
    if(key(KReset)&&s.phase!=Lobby){start(s.course);last=input;return;}
    if(key(KPause)||pressed(0,Pause)||pressed(1,Pause)){pause();last=input;return;}
    if(s.phase==Lobby||s.phase==Review||s.phase==Paused||s.phase==Manual){
        updatePoses();updateMenu();last=input;return;
    }
    if(s.phase==Falling){
        s.fallTime+=dt;
        if(s.fallTime>1.14f&&s.fallTime<=1.14f+dt)play(snd_impact,.68f);
        if(s.fallTime>2.42f&&s.fallTime<=2.42f+dt)play(snd_lost);
        // Keep the viewer stationary in VR. Only the external model moves.
        if(!input.vr&&s.fallTime>.54f){
            V focusPoint=base(s.course);
            s.head=aim(focusPoint+V{2.83f,1.53f,2.77f},{-2.83f,-1.03f,-2.77f});
        }else if(input.vr)updatePoses();
        if(s.fallTime>5.28f)finish(false,s.reason);
        last=input;return;
    }
    if(input.vr&&(!tracked(0)&&!tracked(1))){
        s.nearTime+=dt;
        if(s.nearTime>.52f)pause();
        last=input;return;
    }
    s.nearTime=0;
    s.elapsed+=dt;s.feedbackTime-=dt;s.tipTime-=dt;
    if(s.feedbackTime<=0&&!s.notices.empty()){
        auto msg=s.notices.front();s.notices.erase(s.notices.begin());announce(msg.points,msg.text);
    }
    s.drillNoise-=dt;s.ratchetNoise-=dt;s.spinTime-=dt;
    prepareInput();rebuildZones();processHands();
    if(s.phase==Live){
        updateMotion();updatePoses();
        updateSafety();updateCourse();
    }
    if(s.phase==Live){
        rebuildZones();
        for(int h:{0,1})s.hands[h].focus=nearest(h);
    }
    last=input;
}
}
