#include "training.hpp"
#include <numeric>
namespace height {
const char* Game::title(Course c){
    static const char* names[]={
        "Спасение пострадавшего","Эвакуация при пожаре","Ремонт антенны",
        "Канатный доступ","Приставная лестница","Подъём и спуск"};
    return names[c];
}
const char* Game::task(Course c){
    static const char* desc[]={
        "Соберите систему эвакуации, свяжитесь с напарником и спустите пострадавшего.",
        "Наденьте маску и эвакуируйтесь с лесов с помощью спускового устройства.",
        "Поднимитесь к антенне, установите болт и затяните крепление ключом.",
        "Поднимитесь по канатам к кондиционеру, заберите дрель и спуститесь с ней.",
        "Выберите и установите лестницу. Просверлите отверстие и верните инструмент.",
        "Поднимитесь на третий ярус лесов, закрепите дрель на поясе и спуститесь."};
    return desc[c];
}
int Game::limit(Course c){
    static constexpr int limits[]={240,120,480,360,420,180};return limits[c];
}
V Game::station(Course c){
    return c==Tower?V{12,0,-3.35f}:c==Climb?V{2.6f,0,2.92f}:c==Ladder?V{13,0,-18.54f}:V{5,0,-20.56f};
}
V Game::base(Course c){
    if(c==Tower)return mast+Z*.50f;
    if(c==Ladder)return ladderBase+Z*.46f;
    if(c==Access)return ropeSite+Z*.51f;
    return climbBase;
}
int Book::total()const{
    int score=0;for(auto& x:rows)score+=x.points;
    return score;
}
void Book::reset(Course c){
    *this={};
    const char* ppe="Взяты все необходимые СИЗ";
    const char* safe="СИЗ постоянно используются в опасной зоне";
    switch(c){
    case Rescue:rows={{"Система эвакуации готова",25},{"Получено подтверждение по рации",20},
        {"Пострадавший спущен",35},{safe,20}};break;
    case Fire:rows={{"Маска надета",10},{"Система эвакуации готова",20},
            {"Использована система аварийного спуска",30},{"Эвакуация завершена",40}};break;
    case Tower:rows={{ppe,30},{"Страховочная система готова",20},{"Рабочая позиция закреплена",10},
            {"Крепление антенны восстановлено",20},{safe,20}};break;
    case Access:rows={{ppe,30},{"Страховочная система готова",10},{"Канатная система готова",10},
            {"Закреплено на поясе · Дрель",10},{"Система спуска готова",10},{safe,30}};break;
    case Ladder:rows={{ppe,5},{"Использована исправная подходящая лестница",17},
            {"Лестница установлена правильно",18},{"Дрель закреплена на поясе",6},
            {"Отверстие просверлено по метке",24},{"Инструмент и лестница возвращены",10},{safe,20}};break;
    case Climb:rows={{ppe,25},{safe,60},{"Закреплено на поясе · Дрель",15}};break;
    default:break;
    }
}
std::string Book::report(Course c,bool success,float elapsed,const std::string& reason)const{
    std::string r=fmt("Упражнение;%s\nРезультат;%s\nВремя;%s\nБаллы;%d;100\nПричина;%s\n\nВремя;Критерий;Баллы;Максимум\n",
        Game::title(c),success?"Выполнено":"Не выполнено",clockText(elapsed).c_str(),total(),reason.c_str());
    for(const auto& v:rows)r+=fmt("%s;%s;%d;%d\n",v.at<0?"—":clockText(v.at).c_str(),v.label.c_str(),v.points,v.max);
    r+="\nВремя;Замечания;Штраф учтён в критерии\n";
    for(const auto& e:errors)r+=fmt("%s;%s;%d\n",clockText(e.time).c_str(),e.note.c_str(),e.delta);
    return r;
}
void Game::play(Sound id,float gain){if(sound)cues.push_back({id,gain});}
void Game::award(int index,const std::string& custom){
    Criterion& v=s.book.rows.at(index);
    if(v.at>=0)return;
    const bool protection=(s.course==Climb&&index==1)||
        (s.course!=Climb && index+1==int(s.book.rows.size()) && s.course!=Fire);
    v.at=s.elapsed;v.points=std::max(0,v.max-(protection?s.safetyLoss:0));
    announce(v.points,custom.empty()?v.label:custom);
    pulse(s.lastHand,.52f);
}
void Game::announce(int delta,const std::string& message){
    if(delta>=0&&s.feedbackTime>0){
        s.notices.push_back({delta,message});return;
    }
    s.feedback=delta;s.banner=message;s.feedbackTime=delta<0?2.85f:2.35f;
}
void Game::advise(const std::string& note,float time){s.tip=note;s.tipTime=time;}
void Game::problem(const std::string& message,int penalty){
    if(s.book.errors.empty()||message!=s.book.errors.back().note||s.elapsed-s.book.errors.back().time>2){
        s.book.errors.push_back({s.elapsed,message,-penalty});
        s.safetyLoss+=penalty;
        if(penalty)announce(-penalty,message);
    }
    if(!penalty)advise(message,2.35f);
}
void Game::finish(bool passed,const std::string& why){
    if(s.finished)return;
    s.success=passed;s.reason=why;s.finished=true;
    if(s.course==Climb&&s.book.rows[0].at>=0&&(s.airborne||s.atWork||passed))award(1);
    else if(passed && s.course!=Climb)award(int(s.book.rows.size())-1);
    if(passed)best[s.course]=std::max(best[s.course],s.book.total());
    latestReport=s.book.report(s.course,passed,s.elapsed,why);reportId++;
    s.phase=Review;s.feedbackTime=s.tipTime=0;
    for(Hand& h:s.hands)h={};
    if(passed)play(s.course==Fire?snd_escaped:snd_done);
    positionBoard();
}
void Game::fall(const std::string& why){
    if(s.phase!=Live)return;
    s.phase=Falling;s.reason=why;s.fallBase=s.feet;s.fallTime=0;s.airborne=true;
    s.tipTime=s.feedbackTime=0;s.parabolic=false;
    for(Hand& h:s.hands)h={};
    play(snd_fall,.52f);
    pulse(0,.8f);pulse(1,.8f);
}
void Game::pause(){
    if(s.phase==Live){s.phase=Paused;positionBoard();s.parabolic=false;}
    else if(s.phase==Paused){s.phase=Live;s.freeTime=0;}
    else if(s.phase==Manual){s.phase=s.prevPhase;positionBoard();}
    else if(s.phase==Review)lobby();
}
Game::Game(){
    actors.v.reserve(80000);actors.i.reserve(220000);hud.v.reserve(5000);
    transparent.v.reserve(4600);zones.reserve(140);
    lobby();
}
void Game::lobby(){
    s={};s.phase=Lobby;s.course=Climb;s.feet={.02f,top,-9.6f};s.yaw=-.85f;
    s.pitch=-.10f;s.spawn=s.feet;s.stageCenter=input.head;
    if(input.vr)s.yaw+=atan2f(input.head.forward().x,-input.head.forward().z);
    // The menu looks across the same yard, without modifying an attempt.
    yard.build(Climb);revision++;
    updatePoses();positionBoard();zones.clear();
}
void Game::start(Course c){
    s={};s.phase=Live;s.course=c;s.book.reset(c);s.limit=float(limit(c));
    s.route=c==Fire||c==Rescue?Deck:Floor;
    s.feet=s.route==Deck?platformStart:station(c)+V{-.78f,0,1.14f};
    s.spawn=s.feet;s.yaw=s.route==Deck?pi:0;s.pitch=s.route==Deck?-.26f:-.39f;
    yard.build(c);revision++;
    s.stageCenter=input.head;
    if(input.vr)s.yaw+=atan2f(input.head.forward().x,-input.head.forward().z);
    updatePoses();loadProps();rebuildZones();
    static const int voice[]={snd_rescue,snd_fire,snd_tower,-1,snd_ladder,snd_scaffold};
    if(voice[c]>=0)play(Sound(voice[c]));
    started=true;
}
void Game::loadProps(){
    auto init=[&](int id,Tool tool,Location place,V pos,const char* label,float radius,int variant=0,Pose orientation={}){
        Prop& v=prop(id);v.tool=tool;v.place=place;v.home=v.base=orientation.moved(pos);
        v.radius=radius;v.name=label;v.version=variant;
    };
    const auto world=Location::World,beltLoc=Location::Belt,worn=Location::Worn,attached=Location::Attached;
    bool deck=s.route==Deck;
    V p=station(s.course)+Y*.90f;
    init(Body,Tool::Harness,deck?worn:world,p+V{-.97f,.17f,.11f},"Страховочная привязь",.24f,0,rx(-pi/2));
    init(Helmet,Tool::Lid,deck?worn:world,p+V{-.50f,.144f,.02f},"Каска",.158f,0,ry(pi));
    init(Mitts,Tool::Gloves,deck?worn:world,p+V{-1.43f,.035f,.09f},"Перчатки",.145f);
    if(!deck){
        init(SpareHelmet,Tool::Lid,world,p+V{-1.84f,.144f,.03f},"Каска · трещина",.158f,1);
        init(BadBody,Tool::Harness,world,p+V{-2.34f,.17f,.11f},"Привязь · повреждение",.231f,1,rx(-pi/2));
    }
    if(deck||s.course==Climb||s.course==Tower||s.course==Ladder){
        init(YLine,Tool::Double,deck?worn:world,p+V{.61f,.06f,.096f},"Двухплечевой строп",.181f);
        init(ILine,Tool::Single,deck?Location::Hidden:world,p+V{1.22f,.06f,.096f},"Одинарный строп",.164f);
        init(BlockLine,Tool::Reel,deck?Location::Hidden:world,p+V{1.79f,.06f,.096f},"Блокирующее устройство",.165f);
        init(LeftHook,Tool::SteelHook,deck?attached:Location::Hidden,{.67f,top+1.10f,-1.92f},"Левый карабин",.109f,0,ry(pi/2));
        init(RightHook,Tool::SteelHook,deck?beltLoc:Location::Hidden,{},"Правый карабин",.109f);
        if(deck)prop(LeftHook).fixedAt=TargetRail;
    }
    if(deck){
        init(Device,Tool::Winch,world,{-.389f,top+.931f,-.89f},"Устройство эвакуации",.197f,1,rx(-pi/2));
        init(MaskItem,Tool::Mask,world,{-.398f,top+.958f,-1.902f},"Защитная маска",.154f,0,ry(-1.1f));
        init(RescueEnd,Tool::RescueClip,Location::Hidden,{},"Свободный конец каната",.091f);
        init(Crank,Tool::Wheel,Location::Hidden,{},"Штурвал",.14f);
        init(BrakeItem,Tool::Brake,Location::Hidden,{},"Рычаг спуска",.087f);
        if(s.course==Rescue){
            init(RadioItem,Tool::Talkie,world,{-.374f,top+.87f,-1.51f},"Рация",.105f,0,rx(-pi/2));
            init(OldClip,Tool::Connector,attached,casualty,"Исходный карабин",.085f);
        }
    }
    if(s.course==Tower){
        init(Wrap,Tool::Positioner,world,p+V{2.31f,.033f,.06f},"Строп позиционирования",.156f,0,rx(-pi/2));
        init(Pouch,Tool::Box,beltLoc,{},"Ящик с инструментами",.125f);
        init(Nut,Tool::Bolt,Location::Hidden,{},"Болт",.052f);
        init(Wrench,Tool::Spanner,Location::Hidden,{},"Гаечный ключ",.064f);
    }
    if(s.course==Access){
        init(Safety,Tool::Arrest,world,p+V{.61f,.063f,0},"Страховочный зажим",.115f,0,rx(-pi/2));
        init(Jumar,Tool::Ascender,world,p+V{1.12f,.064f,0},"Жумар с педалью",.129f,0,rx(-pi/2));
        init(DownGear,Tool::Descender,world,p+V{1.61f,.066f,0},"Спусковое устройство",.123f,0,rx(-pi/2));
        init(Machine,Tool::Drill,world,{5.03f,7.408f,-23.14f},"Аккумуляторная дрель",.135f,0,ry(1.46f));
        init(Loop,Tool::Rope,Location::Hidden,{},"Педаль жумара",.103f);
    }
    if(s.course==Climb){
        init(Lifeline,Tool::Connector,world,{0,1.23f,.25f},"Карабин вертикальной линии",.118f);
        init(Machine,Tool::Drill,world,{.14f,top+.123f,-3.75f},"Аккумуляторная дрель",.14f,0,ry(1.52f));
    }
    if(s.course==Ladder){
        init(Machine,Tool::Drill,world,{12.40f,3.514f,-23.34f},"Дрель-перфоратор",.15f,0,ry(1.55f));
        for(int i=0;i<3;i++){
            int id=ShortLadder+i;
            const char* name[]={"Лестница 2,7 м","Лестница 4,2 м","Лестница 4,2 м · повреждение"};
            init(id,Tool::Ladder,world,{15.76f+1.03f*i,0,-23.13f},name[i],.22f,i,rx(-.089f));
        }
        init(Switch,Tool::Button,world,{13.49f,1.152f,-23.527f},"Кнопка проверки",.092f);
    }
}
bool Game::latched(int item)const{return prop(item).attached()||prop(item).place==Location::Worn;}
bool Game::onPerson(int id)const{
    if(id<=None||id>=ItemCount)return false;
    if(id==Lifeline&&latched(id))return true;
    return prop(id).belt()&&id!=Device;
}
bool Game::equipped()const{
    if(!latched(Body)||!latched(Helmet)||!latched(Mitts))return false;
    auto ready=[&](int id){return prop(id).belt()||prop(id).attached()||
        (prop(id).place==Location::Held&&prop(id).previous==Location::Belt);};
    if(s.course==Access)return ready(Safety)&&ready(Jumar)&&ready(DownGear);
    if(s.course==Tower)return latched(YLine)&&ready(Wrap);
    if(s.course==Ladder)return latched(YLine)||latched(ILine);
    return latched(YLine)||latched(BlockLine);
}
bool Game::covered()const{
    if(!latched(Body))return false;
    if(s.course==Access)return latched(Safety)&&(latched(Jumar)||latched(DownGear));
    if(s.course==Fire&&s.ropeReady)return true;
    if(latched(Lifeline)&&s.course==Climb)return true;
    for(int id:{LeftHook,RightHook}){
        if(!latched(id))continue;
        V a=prop(id).base.p;
        if(s.course==Ladder||s.course==Tower){
            if(a.y+.67f<s.feet.y || fabsf(a.y-s.feet.y)>3.22f)continue;
        }
        return true;
    }
    return false;
}
bool Game::inDanger()const{
    if(s.route==Deck&&s.course!=Climb)return s.feet.z>-.72f;
    if(s.course==Ladder){
        if(s.feet.y<ladderH-.33f)return false;
        if((s.hands[0].climbing||s.hands[1].climbing)&&s.drilled)return false;
    }
    return s.feet.y>.56f;
}
float Game::height()const{
    switch(s.course){
        case Tower:return mastH;
        case Ladder:return ladderH;
        case Access:return ropeH;
        default:return top;
    }
}
int Game::heldBy(int item)const{
    for(int h=0;h<2;h++)if(s.hands[h].held==item)return h;
    return -1;
}
const Zone* Game::zone(int id)const{
    for(auto& q:zones)if(q.id==id)return &q;
    return nullptr;
}
}
