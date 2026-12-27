#include "training.hpp"

namespace height {
namespace {
bool ppe(int id){return id==Body||id==BadBody||id==Helmet||id==SpareHelmet||id==Mitts;}
bool lineItem(int id){return id==YLine||id==ILine||id==BlockLine;}
bool ladderItem(int id){return id>=ShortLadder&&id<=DamagedLadder;}
bool provision(int id){return id==Wrap||id==Safety||id==Jumar||id==DownGear;}
bool carabiner(int id){return id==LeftHook||id==RightHook;}
bool continuous(int id){return id==Crank||id==BrakeItem||id==Loop;}
}
V Game::belt(int id)const{
    V q={0,-.013f,-.255f};
    switch(id){
    case LeftHook:q={-.214f,-.056f,-.172f};break;
    case RightHook:q={.217f,-.056f,-.173f};break;
    case Lifeline:q={-.048f,.098f,-.293f};break;
    case Wrap:q={-.253f,.045f,-.067f};break;
    case Device:q={0,.154f,-.359f};break;
    case Machine:q={.266f,-.068f,-.09f};break;
    case Safety:q={.156f,.029f,-.209f};break;
    case Jumar:q={-.156f,.023f,-.213f};break;
    case DownGear:q={-.256f,.018f,-.079f};break;
    case Pouch:q={.24f,.027f,-.205f};break;
    case Nut:q={.176f,.105f,-.222f};break;
    case Wrench:q={.312f,.121f,-.22f};break;
    case BrakeItem:q={.163f,.13f,-.34f};break;
    case RescueEnd:q={-.13f,.291f,-.312f};break;
    default:break;
    }
    return s.body.pt(q);
}
Pose Game::poseOf(int id)const{
    const Prop& p=prop(id);
    int h=heldBy(id);
    if(h>=0&&!continuous(id)){
        Pose hand=s.hands[h].palm;
        if(!input.vr)hand=s.head.moved(hand.p);
        if(id==Machine) return hand;
        if(ladderItem(id))return s.body.moved(hand.p-Y*1.04f);
        if(id==Body||id==BadBody)return hand.at({0,-.19f,-.10f});
        if(id==MaskItem)return hand*ry(pi);
        if(id==Device)return hand.at({0,-.124f,-.04f});
        if(id==RadioItem)return hand.at({0,.025f,-.019f});
        if(lineItem(id))return hand*rx(.55f);
        return hand;
    }
    if(id==OldClip)return at(casualty+V{.057f,s.raised,.033f})*ry(pi)*rz(-.49f);
    if(id==Crank)return at(hookPoint+V{0,-.165f,-.079f})*ry(pi);
    if(id==BrakeItem&&s.course==Rescue)return at(hookPoint+V{.136f,-.497f,-.036f})*ry(pi);
    if(id==RescueEnd&&p.attached()&&s.course==Rescue)return at(casualty+V{-.052f,s.raised-s.lowered,-.041f+.21f*sat(s.lowered*2)})*ry(pi)*rz(.37f);
    if(id==RescueEnd&&!p.attached()&&s.course==Rescue)return at(hookPoint+V{-.066f,-.75f,-.10f})*ry(pi);
    if(id==Loop)return at({ropeTopA.x-.047f,s.jumarY-.353f,ropeTopA.z+.014f});
    if(id==Jumar&&p.attached())return at({ropeTopA.x-.015f,s.jumarY,ropeTopA.z+.025f});
    if(id==Safety&&p.attached())return at({ropeTopB.x,s.safetyY,ropeTopB.z+.032f});
    if(id==DownGear&&p.attached())return at({ropeTopA.x,s.feet.y+1.092f,ropeTopA.z+.044f});
    if(id==Lifeline&&p.attached())return s.body.moved(belt(id))*rz(.19f);
    if(p.belt()){
        if(id==Machine)return s.body.moved(belt(id))*ry(-.52f)*rx(-.9f);
        if(id==LeftHook||id==RightHook)return s.body.moved(belt(id))*rz(id==LeftHook?-.4f:.4f);
        if(id==Wrench)return s.body.moved(belt(id))*rz(-.54f);
        if(id==Nut)return s.body.moved(belt(id))*rx(-.46f);
        if(id==Wrap)return s.body.moved(belt(id))*rz(-.5f);
        return s.body.moved(belt(id));
    }
    return p.base;
}

void Game::rebuildZones(){
    zones.clear();
    auto segment=[&](int id,Tool tool,V a,V b,float radius,const char* name){
        zones.push_back({a,b,radius,id,tool,name});
    };
    auto point=[&](int id,V p,float r,const char* name){
        segment(id,Tool::Empty,p,p,r,name);
    };
    for(int id=1;id<ItemCount;id++){
        auto& p=prop(id);
        if(!p.available()||p.place==Location::Returned)continue;
        if((id==Nut||id==RescueEnd)&&p.attached())continue;
        if((id==Safety||id==DownGear)&&s.startedDown&&s.route==Floor&&!p.attached())continue;
        if(id==Device&&(p.attached()||p.belt()))continue;
        if(id==LeftHook||id==RightHook)if(p.attached()&&s.route==Lowering)continue;
        auto loc=poseOf(id);
        if(ladderItem(id)){
            if(!p.attached()||s.feet.y<.03f)segment(id,p.tool,loc.pt({0,.46f,0}),loc.pt({0,2.13f,0}),.285f,p.name.c_str());
        }else if(id==Crank){
            point(id,loc.p,.192f,p.name.c_str());
        }else segment(id,p.tool,loc.p,loc.p,p.radius,p.name.c_str());
    }
    point(TargetHead,s.head.pt({0,-.015f,-.155f}),.235f,"Надеть");
    point(TargetMitts,s.body.pt({0,.227f,-.368f}),.25f,"Надеть перчатки");
    point(TargetBelt,belt(None),.245f,"Закрепить на поясе");
    point(TargetStow,s.body.pt({.21f,-.05f,-.17f}),.183f,"На пояс");
    if(s.course==Tower){
        point(TargetBolt,toolboxSpot,.103f,"Крепление антенны");
        for(int i=1;i<=16;i++){
            float y=i*.58f;
            V a=mast+V{-.63f,y,.03f},b=mast+V{.63f,y,.03f};
            if(i%2==1){a.y-=.53f;b.y+=.53f;}
            segment(TargetRung+i,Tool::Rung,a,b,.08f,"Ферма");
            if(i%2==1){std::swap(a.y,b.y);segment(TargetRung+30+i,Tool::Rung,a,b,.078f,"Раскос");}
        }
        for(int j:{0,1})segment(TargetRail+j,Tool::Rung,mast+V{j?.64f:-.64f,.1f,.02f},mast+V{j?.64f:-.64f,9.12f,.02f},.062f,"Стойка мачты");
    }else if(s.course==Rescue||s.course==Fire||s.course==Climb){
        for(int j:{0,1}){
            float x=j?-.68f:.68f;
            segment(TargetRail+j,Tool::Rung,{x,top+1.11f,-13.95f},{x,top+1.11f,0},.081f,"Поручень");
            segment(TargetRail+2+j,Tool::Rung,{x,top+1.32f,-13.95f},{x,top+1.32f,0},.069f,"Горизонтальная линия");
        }
        if(s.course==Climb){
            for(int j=1;j<=24;j++)segment(TargetRung+j,Tool::Rung,{-.375f,j*.30f,.12f},{.375f,j*.30f,.12f},.064f,"Перекладина");
            for(int j:{0,1})segment(TargetRail+5+j,Tool::Rung,{j?.39f:-.39f,7.19f,.12f},{j?.39f:-.39f,8.63f,.12f},.062f,"Стойка");
        }else{
            point(TargetAnchor,hookPoint,.14f,"Верхняя точка");
            if(s.course==Rescue){
                point(TargetVictim,casualty+Y*s.raised-Z*.036f,.152f,"Кольцо пострадавшего");
                point(TargetStore,prop(RadioItem).home.p,.265f,"Положить рацию");
            }
        }
    }else if(s.course==Access){
        segment(TargetBackup,Tool::Rope,ropeTopB.withY(.4f),ropeTopB,.077f,"Страховочный канат");
        segment(TargetAscend,Tool::Rope,ropeTopA.withY(.4f),ropeTopA,.077f,"Рабочий канат");
        if(s.startedDown&&s.route==Floor)point(TargetStore,s.spawn+Y*.88f,.28f,"Место начала работы");
    }else if(s.course==Ladder){
        point(TargetAnchor,anchorBolt,.153f,"Анкерное кольцо");
        point(TargetDrill,drillMark,.14f,"Метка для сверления");
        segment(TargetStand,Tool::Empty,ladderBase,ladderBase+Y*1.78f,.29f,"Установить лестницу");
        point(TargetStore,station(s.course)+V{.39f,.98f,.15f},.33f,"Вернуть инструмент");
        if(s.ladderId){
            Pose loc=prop(s.ladderId).base;
            segment(TargetRack,Tool::Empty,prop(s.ladderId).home.p,prop(s.ladderId).home.p+Y*1.94f,.46f,"Место хранения");
            for(int j=1;j<=13;j++)segment(TargetRung+j,Tool::Rung,loc.pt({-.31f,j*.3f,0}),loc.pt({.31f,j*.3f,0}),.064f,"Ступень");
        }
    }
}
bool Game::accepts(int id,int t)const{
    if(!id)return false;
    bool bar=t>=TargetRung&&t<TargetRail,rail=t>=TargetRail&&t<TargetAnchor;
    if(id==Helmet||id==SpareHelmet||id==MaskItem)return t==TargetHead;
    if(id==Mitts)return t==TargetMitts||t==TargetBelt;
    if(id==Body||id==BadBody||lineItem(id)||id==Lifeline)return t==TargetBelt;
    if(id==Device)return s.course==Rescue?t==TargetAnchor:t==TargetBelt;
    if(id==RescueEnd)return s.course==Rescue?t==TargetVictim:t==TargetAnchor;
    if(id==RadioItem)return t==TargetStore;
    if(id==Machine)return t==TargetStow||t==TargetBelt||(s.course==Ladder&&(t==TargetStore||t==TargetDrill));
    if(id==Wrench||id==Nut)return t==TargetBolt||t==TargetStow||t==TargetBelt;
    if(ladderItem(id))return t==TargetStand||t==TargetRack;
    if(carabiner(id)){
        if(t==TargetBelt||t==TargetStow)return true;
        if(s.course==Ladder)return t==TargetAnchor;
        return rail||(bar&&(s.course==Tower||s.course==Climb));
    }
    if(provision(id)){
        if(t==TargetBelt||t==TargetStow)return true;
        if(id==Safety)return t==TargetBackup;
        if(id==Wrap)return rail||bar;
        return t==TargetAscend;
    }
    return false;
}
int Game::nearest(int h)const{
    if(!tracked(h))return None;
    const auto& hand=s.hands[h];
    int held=hand.held;
    V ray=input.vr?hand.ray.forward():s.head.forward();
    V start=input.vr?hand.palm.p:s.head.p;
    float bestCost=1000;int found=None;
    for(const Zone& z:zones){
        bool bar=z.id>=TargetRung&&z.id<TargetAnchor;
        if(held){
            if(!accepts(held,z.id))continue;
            if(!input.vr&&(z.id==TargetHead||z.id==TargetMitts))continue;
        }else{
            if(z.id>=ItemCount&&!bar)continue;
            if(z.id>=TargetRail && s.course!=Tower&&!(s.course==Climb&&z.id>=TargetRail+5&&z.id<=TargetRail+6))continue;
            if(ladderItem(z.id)&&prop(z.id).attached()&&(!s.drilled||s.route!=Floor))continue;
            if((z.id==Safety||z.id==Jumar)&&prop(z.id).attached()&&heldBy(z.id)>=0)continue;
        }
        V ab=z.b-z.a;
        float range=std::max(.000001f,ab.len2());
        V point;
        float cost;
        if(input.vr){
            V offset=start;
            if(held==Machine&&z.id==TargetDrill)offset=hand.palm.pt({0,.079f,-.297f});
            if(held==Wrench&&z.id==TargetBolt)offset=hand.palm.pt({0,.096f,0});
            point=z.nearest(offset);
            float d=dist(point,offset);
            if(held==Machine&&z.id==TargetDrill)d=dist(point,offset)*1.48f;
            if(d>z.radius+(held?.094f:.064f))continue;
            cost=d/(z.radius+.067f);
            if(held&&(z.id==TargetStow||z.id==TargetBelt))cost+=.43f;
        }else{
            float parallel=dot(ab,ray);
            V q=start-z.a;
            float alongRay=(dot(q,ab)-dot(q,ray)*parallel)/std::max(.000001f,range-parallel*parallel);
            point=z.a+ab*sat(alongRay);
            V diff=point-start;
            float depth=dot(diff,ray);
            float reach=(z.id>=TargetRung||ladderItem(z.id)||z.id==TargetStand||z.id==TargetRack)?1.74f:1.60f;
            if(z.id==TargetStore&&s.course==Ladder)reach=1.92f;
            if(depth<.068f||depth>reach)continue;
            float d=(diff-ray*depth).len();
            float rad=z.radius+.023f*depth;
            if(d>rad)continue;
            cost=d/rad+.14f*depth;
            if(held&&(z.id==TargetBelt||z.id==TargetStow))cost+=.43f;
        }
        // Prefer a small piece of equipment over the rail or case behind it.
        if(z.id<ItemCount&&!ladderItem(z.id))cost-=.27f;
        if(z.id==Nut||z.id==Wrench)cost-=.12f;
        if(z.id==Pouch&&s.open)cost+=.27f;
        if(z.id==Jumar&&latched(DownGear)&&latched(Jumar))cost-=.25f;
        if(z.id==GoodLadder&&prop(GoodLadder).attached()&&s.drilled)cost-=.45f;
        if(!held&&z.id==Lifeline&&latched(Lifeline)&&!input.vr&&s.route==LadderRoute&&s.head.forward().y>-.5f)continue;
        if(cost<bestCost){bestCost=cost;found=z.id;}
    }
    return found;
}

bool Game::take(int h,int id){
    auto& hand=s.hands[h];
    if(s.phase!=Live||id==None||hand.held||hand.climbing||hand.pulling)return false;
    s.lastHand=h;
    if(id>=TargetRung&&id<TargetAnchor){
        const auto* z=zone(id);if(!z)return false;
        beginBar(h,*z);
        return hand.climbing;
    }
    if(id<1||id>=ItemCount||heldBy(id)>=0)return false;
    Prop& p=prop(id);
    if(!p.available())return false;
    auto deny=[&](const char* msg){advise(msg);pulse(h,.18f);return false;};
    if(id==Switch){
        if(!s.ladderId)return deny("Сначала установите лестницу в отмеченную зону");
        s.switched=true;play(snd_grab);pulse(h);advise("Лестница установлена. Проверьте верхнюю точку");return true;
    }
    if(id==Pouch){
        if(!s.atWork)return deny("Ящик понадобится у антенны");
        if(!latched(Wrap))return deny("Закрепите строп позиционирования у антенны");
        s.open=!s.open;play(snd_open);pulse(h);
        for(int tool:{Nut,Wrench}){
            auto& o=prop(tool);
            if(!o.attached()&&o.place!=Location::Held)o.place=s.open?Location::Belt:Location::Hidden;
        }
        if(s.open&&!s.fixed)play(snd_repair);
        return true;
    }
    if(id==Device&&p.attached())return deny("Устройство уже закреплено. Возьмите свободный конец");
    if(id==Device&&p.belt()&&s.course==Fire)return deny("Используйте рычаг на устройстве");
    if(id==RescueEnd&&p.attached())return false;
    if(id==OldClip){
        if(!s.ropeReady||s.raised<.131f)return deny("Сначала разгрузите исходный карабин штурвалом");
        p.place=Location::Hidden;s.oldOff=true;play(snd_gate);pulse(h);
        advise("Исходный карабин снят");return true;
    }
    if(id==Crank&&!s.ropeReady)return deny("Соедините канат с привязью пострадавшего");
    if(id==BrakeItem){
        if(!s.ropeReady)return deny("Закрепите систему эвакуации");
        if(s.course==Rescue){
            if(!s.oldOff)return deny("Освободите пострадавшего от исходного стропа");
            if(!s.called)return deny("Дождитесь подтверждения по рации");
        }else if(latched(LeftHook)||latched(RightHook))return deny("Освободите карабины ограждения");
    }
    if(id==Lifeline&&p.attached()){
        // Detaching the traveller is an actual action, including at a height.
        p.place=Location::World;p.base=at({0,clamp(s.feet.y+1.068f,.8f,7.53f),.243f});
        play(snd_gate);pulse(h);
        if(input.vr&&down(h,Grip)){
            p.previous=Location::Attached;p.place=Location::Held;
            hand.held=id;hand.heldTime=0;hand.start=hand.palm.p;
        }
        return true;
    }
    if((id==Safety||id==DownGear)&&p.attached()&&s.startedDown&&s.route==Floor){
        p.base=poseOf(id);p.place=Location::World;p.fixedAt=None;
        play(snd_gate);pulse(h);
        advise(id==Safety?"Страховочное соединение снято":"Спусковое соединение снято",1.3f);
        return true;
    }
    if(id==Jumar&&p.attached()&&!latched(DownGear)){
        hand.pulling=true;hand.bar=Jumar;hand.start=hand.palm.p;hand.pivot=poseOf(Jumar).p;
        hand.heldTime=0;pulse(h);return true;
    }
    if(id==Safety&&p.attached()){
        hand.pulling=true;hand.bar=Safety;hand.start=hand.palm.p;hand.pivot=poseOf(Safety).p;
        hand.heldTime=0;pulse(h);return true;
    }
    if(id==DownGear&&p.attached()){
        if(latched(Jumar))return deny("Снимите жумар с рабочего каната и верните на пояс");
        hand.pulling=true;hand.bar=DownGear;hand.start=hand.palm.p;hand.heldTime=0;
        pulse(h);return true;
    }
    if(id==Jumar&&p.attached()&&latched(DownGear))prop(Loop).place=Location::Hidden;
    if(continuous(id)){
        hand.pulling=true;hand.bar=id;hand.start=hand.palm.p;hand.previous=hand.palm.p;
        hand.heldTime=0;pulse(h);return true;
    }
    if(id==Machine&&s.course==Ladder&&p.place==Location::World&&!latched(LeftHook)&&!latched(RightHook))
        return deny("Сначала зафиксируйте карабин на анкерном кольце");
    if(ladderItem(id)&&p.attached()&&(!s.drilled||s.route!=Floor))return deny("Сначала завершите работу и спуститесь");
    if(p.place==Location::Returned)return deny("Инструмент возвращён");
    if(lineItem(id)&&(latched(LeftHook)||latched(RightHook)))return deny("Освободите строп перед заменой");
    if(id==Wrap&&p.attached()&&!s.fixed)return deny("Завершите ремонт перед снятием стропа");
    p.previous=p.place;p.before=p.base;p.place=Location::Held;
    hand.held=id;hand.heldTime=0;hand.start=hand.palm.p;
    if(carabiner(id)&&p.previous==Location::Attached){
        play(snd_gate);
    }else play(snd_grab,.57f);
    pulse(h);
    return true;
}
bool Game::deposit(int h,int target){
    Hand& hand=s.hands[h];int id=hand.held;
    if(s.phase!=Live||!id||!accepts(id,target))return false;
    auto& p=prop(id);s.lastHand=h;
    auto deny=[&](const char* text){advise(text);pulse(h,.16f);return false;};
    auto put=[&](Location loc){p.place=loc;hand.held=None;p.fixedAt=target;play(snd_snap,.66f);pulse(h,.45f);};
    auto mount=[&](Pose value){p.base=value;put(Location::Attached);};
    auto snapPoint=[&](){
        const Zone* z=zone(target);if(!z)return s.feet;
        if(input.vr)return z->nearest(hand.palm.p);
        V ab=z->b-z->a;V dir=s.head.forward();
        V q=s.head.p-z->a;
        float t=dot(dir,ab);
        float k=(dot(q,ab)-dot(q,dir)*t)/std::max(.000001f,ab.len2()-t*t);
        return mix(z->a,z->b,sat(k));
    };
    if(id==BadBody||id==SpareHelmet){
        problem(id==BadBody?"Повреждённая привязь. Выберите другую":"На каске трещина. Выберите другую");
        letGo(h,true);return false;
    }
    if(ppe(id)||id==MaskItem){
        put(Location::Worn);
        if(id==MaskItem&&s.course==Fire)award(0);
    }else if(lineItem(id)){
        if(!latched(Body))return deny("Сначала наденьте привязь");
        if((s.course==Tower&&id!=YLine)||(s.course==Ladder&&id==BlockLine)||(s.course==Climb&&id==ILine))
            return deny("Для этого задания выберите другой тип стропа");
        if(heldBy(LeftHook)>=0||heldBy(RightHook)>=0)return deny("Верните карабин на пояс");
        for(int other:{YLine,ILine,BlockLine})if(other!=id&&latched(other))prop(other).place=Location::World;
        put(Location::Worn);
        prop(LeftHook).place=Location::Belt;
        prop(RightHook).place=id==ILine?Location::Hidden:Location::Belt;
    }else if(id==Lifeline){
        if(!equipped())return deny("Проверьте комплект СИЗ");
        if(s.route==Deck&&s.feet.z<-.75f)return deny("Подойдите к вертикальной линии");
        put(Location::Attached);
    }else if(carabiner(id)){
        if(target==TargetBelt||target==TargetStow)put(Location::Belt);
        else {
            V a=snapPoint();
            if(s.course==Tower&&a.y<s.feet.y+.37f)return deny("Выберите точку выше");
            int other=id==LeftHook?RightHook:LeftHook;
            if(latched(other)&&dist(a,prop(other).base.p)<.106f)
                return deny("Вторая точка слишком близко");
            mount(at(a-Y*.045f)*(target>=TargetRail&&target<TargetAnchor?ry(pi*.5f):ry(.25f)));
            if(s.course==Climb&&target>=TargetRung&&target<TargetRail){
                problem("Строп пристёгнут к неверной точке привязи",10);
            }
            if(s.course==Tower&&equipped())award(1);
            if(s.course==Ladder&&target==TargetAnchor){
                if(!s.switched)return true;
                award(1);award(2);
            }
        }
    }else if(provision(id)){
        if(target==TargetStow||target==TargetBelt){
            if(!latched(Body))return deny("Сначала наденьте привязь");
            put(Location::Belt);
        }else{
            if(!latched(Body))return deny("Нужна привязь");
            if(id==Wrap){
                if(!s.atWork||!covered())return deny("Выйдите на уровень крепления со страховкой");
                mount(at(snapPoint()));award(2);play(snd_toolbox);
            }else{
                if(!equipped())return deny("Сначала закрепите все три устройства на привязи");
                if(id==Safety){
                    if(flatDist(base(Access),s.feet)>1.21f)return deny("Подойдите к канатам");
                    s.safetyY=clamp(snapPoint().y,.94f,1.58f);mount(at(snapPoint()));award(1);
                }else if(id==Jumar){
                    if(flatDist(base(Access),s.feet)>1.21f)return deny("Подойдите к канатам");
                    if(!latched(Safety))return deny("Подключите страховочный зажим к правому канату");
                    s.jumarY=clamp(snapPoint().y,1.03f,1.59f);mount(at(snapPoint()));award(2);
                    prop(Loop).place=Location::Attached;
                    s.route=Line;s.feet=base(Access);
                }else{
                    if(!prop(Machine).belt()||!latched(Jumar)||!s.atWork)return deny("Сперва возьмите дрель и закрепите на поясе");
                    mount(at(snapPoint()));award(4);s.stroke=0;
                    s.jumarY=std::max(s.jumarY,s.feet.y+1.47f);
                }
            }
        }
    }else if(id==Device){
        if(s.course==Fire){
            if(!latched(MaskItem))return deny("Наденьте маску");
            put(Location::Belt);prop(RescueEnd).place=Location::Belt;
        }else{
            mount(at(hookPoint+V{0,-.165f,-.062f})*ry(pi));
            prop(RescueEnd).place=Location::World;
            prop(Crank).place=Location::World;
        }
        p.version=0;
    }else if(id==RescueEnd){
        mount(at(s.course==Fire?hookPoint:casualty));
        prop(BrakeItem).place=s.course==Rescue?Location::World:Location::Belt;
        s.ropeReady=true;award(s.course==Fire?1:0);
    }else if(id==RadioItem){
        p.base=p.home;put(Location::World);
    }else if(id==Nut||id==Wrench){
        if(target==TargetBolt){
            if(id==Nut)mount(at(toolboxSpot));
            else return deny("Удерживайте курок у болта, чтобы затянуть его");
        }else put(s.open?Location::Belt:Location::Hidden);
    }else if(id==Machine){
        if(target==TargetDrill)return deny("Удерживайте курок у жёлтого креста");
        if(target==TargetStore){
            if(s.course!=Ladder||!s.drilled||s.route!=Floor)return deny("Завершите сверление и спуститесь");
            p.base=at(station(Ladder)+V{.41f,1.024f,.02f})*ry(1.55f);
            put(Location::Returned);
        }else{
            if(!latched(Body))return deny("Нужна привязь для крепления дрели");
            put(Location::Belt);award(s.course==Climb?2:3,"Дрель закреплена на поясе");
        }
    }else if(ladderItem(id)){
        if(target==TargetRack){
            if(s.ladderId!=id)return false;
            p.base=p.home;put(Location::Returned);s.ladderId=0;
        }else{
            if(id!=GoodLadder){
                problem(id==ShortLadder?"Лестница не достаёт до рабочей зоны":"Повреждённая ступень. Выберите другую лестницу");
                letGo(h,true);return false;
            }
            if(!equipped())return deny("Проверьте снаряжение");
            mount(at(ladderBase)*rx(-.184f));
            s.ladderId=id;advise("Нажмите кнопку справа от лестницы");
        }
    }else return false;
    if(s.course>=Tower&&equipped())award(0);
    return true;
}
void Game::letGo(int h,bool cancel){
    auto& hand=s.hands[h];
    if(hand.climbing||hand.pulling){releaseBar(h);return;}
    int id=hand.held;if(!id)return;
    auto& p=prop(id);
    if(id==Lifeline&&p.previous==Location::Attached){
        p.place=cancel?Location::Attached:Location::World;hand.held=None;hand.focus=None;
        return;
    }
    if(!cancel&&deposit(h,hand.focus))return;
    if(!hand.held)return;
    if(carabiner(id)&&!cancel)p.place=Location::Belt;
    else if(id==Jumar&&p.previous==Location::Attached&&latched(DownGear))p.place=Location::Belt;
    else {p.place=p.previous;p.base=p.before;}
    if(id==Machine&&inDanger()&&p.previous!=Location::Belt&&!cancel)problem("Дрель не закреплена. Заберите её снова");
    if(!cancel&&p.place==Location::World&&!carabiner(id)&&s.tipTime<=0)advise("Предмет возвращён на место",1.3f);
    hand.held=None;hand.focus=None;
}
void Game::use(int h,float delta){
    auto& hand=s.hands[h];
    if(hand.held==RadioItem){
        if(!s.oldOff){advise("Разгрузите и снимите исходный карабин");return;}
        if(!s.called){s.called=true;play(snd_radio);award(1);pulse(h);}
    }else if(hand.held==Machine){
        s.spin+=delta*57;s.spinTime=.14f;
        if(s.drillNoise<=0){play(snd_drill,.58f);s.drillNoise=1.49f;}
        if(s.course!=Ladder||s.drilled)return;
        auto drill=poseOf(Machine);
        bool inPlace=input.vr?dist(drill.pt({0,.079f,-.297f}),drillMark)<.119f&&dot(drill.forward(),-Z)>.67f:hand.focus==TargetDrill;
        if(inPlace&&covered()&&s.route==LadderRoute&&s.feet.y>1.91f){
            s.drillTime+=delta;pulse(h,.13f);
            if(s.drillTime>=2.2f){s.drilled=true;award(4);pulse(h,.75f);}
        }else advise("Наведите сверло на жёлтый крест",.26f);
    }else if(hand.held==Wrench&&!s.fixed){
        if(!latched(Nut)){advise("Сначала вставьте болт");return;}
        if(hand.focus==TargetBolt||(input.vr&&dist(hand.palm.p,toolboxSpot)<.18f)){
            s.repair+=delta*1.6f;
            if(s.ratchetNoise<=0){play(snd_gate,.4f);s.ratchetNoise=.33f;pulse(h,.24f);}
            if(s.repair>=2.4f){s.fixed=true;award(3);pulse(h,.7f);}
        }else advise("Подведите ключ к болту",.33f);
    }
}
}
