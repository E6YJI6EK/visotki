#include "training.hpp"
namespace height {
namespace {
constexpr float plane=1.8f, px=.00225f;
constexpr Color marine=0x071928, navy=0x08233c, edge=0x3376a0, ice=0xb9d8e9, mint=0x64ecc0;
enum Action { Tutorials=10,Instructions,SoundToggle,Back,Retry,Exit,Continue };
struct ButtonRect {int id,x,y,w,h;};
std::vector<ButtonRect> buttons(Phase p){
    std::vector<ButtonRect> b;
    if(p==Lobby){
        for(int i=0;i<6;i++)b.push_back({i,330,-236+i*99,696,88});
        b.push_back({Tutorials,-552,285,284,66});b.push_back({Instructions,-234,285,301,66});
        b.push_back({SoundToggle,-506,387,220,53});b.push_back({Exit,598,386,158,56});
    }
    else if(p==Review)return {{Retry,-380,313,310,64},{Back,368,313,334,64}};
    else if(p==Manual)return {{Back,0,329,316,68}};
    else if(p==Paused)return {{Continue,0,-135,525,68},{Retry,0,-48,525,68},{Tutorials,0,39,525,68},
        {Instructions,0,126,525,68},{SoundToggle,0,213,525,68},{Back,0,300,525,68}};
    return b;
}
struct Sheet {
    mutable Draw g;
    V pos(float x,float y)const{return {x*px,-y*px,0};}
    void rect(float x,float y,float w,float h,Color c,float a=1)const{
        g.faded(a).rect(pos(x,y),w*px,h*px,c);
    }
    void round(float x,float y,float w,float h,float r,Color c,float a=1)const{
        float l=x-w*.5f,u=y-h*.5f;
        r=std::min({r,w*.5f,h*.5f});
        Draw d=g.faded(a);
        unsigned center=d.add(pos(x,y),Z,c,0,0,Flat);
        for(int corner=0;corner<4;corner++){
            for(int j=0;j<=5;j++){
                float angle=(corner+j*.2f)*pi*.5f;
                float cx=l+(corner==0||corner==3?w-r:r),cy=u+(corner<=1?h-r:r);
                unsigned v=d.add(pos(cx+cosf(angle)*r,cy+sinf(angle)*r),Z,c,0,0,Flat);
                if(corner||j)d.mesh.tri(center,v-1,v);
            }
        }
        d.mesh.tri(center,unsigned(d.mesh.v.size()-1),center+1);
    }
    void text(std::string_view s,float x,float y,float size,Color c=white,int align=0,float maxW=0)const{
        g.text(s,pos(x,y),size*px,c,align,maxW*px);
    }
    void line(float x,float y,float x2,float y2,float w,Color c,float a=1)const{
        V p=pos(x,y),q=pos(x2,y2),r=cross(q-p,Z).unit()*(px*w*.5f);
        g.faded(a).panel(p-r,p+r,q+r,q-r,c,Flat);
    }
    void frame(float x,float y,float w,float h,bool active=false,float radius=11)const{
        round(x,y,w,h,radius,active?aqua:edge,active?.97f:.90f);
        round(x,y,w-3,h-3,radius-1,active?0x164765:navy,.957f);
        float l=x-w*.5f,r=x+w*.5f,t=y-h*.5f,b=y+h*.5f;
        for(int i:{-1,1}){
            float j=i<0?l:r,k=i<0?t:b;
            line(j,k-i*17,j,k-i*7,3,aqua);line(j-i*7,k,j-i*23,k,3,aqua);
            line(j,k-i*7,j-i*7,k,2.4f,aqua);
        }
    }
    void ring(float x,float y,float r,float w,Color col,int count=20)const{
        for(int i=0;i<count;i++){
            float a=i*tau/count,b=(i+1)*tau/count;
            line(x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r,w,col);
        }
    }
    void check(float x,float y,float k,Color c)const{
        line(x-k*.48f,y,x-k*.12f,y+k*.37f,3.8f,c);line(x-k*.12f,y+k*.37f,x+k*.52f,y-k*.42f,3.8f,c);
    }
    void icon(int i,float x,float y,Color c)const{
        auto l=[&](float a,float b,float d,float e){line(x+a,y+b,x+d,y+e,2.7f,c);};
        switch(i){
        case Rescue:
            ring(x,y,16,2.5f,c);ring(x,y,8,2.5f,c);
            for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})l(5*a,6*b,10*a,12*b);
            break;
        case Fire:
            l(-11,14,10,14);l(10,14,10,-16);l(10,-16,-11,-16);l(-11,-16,-11,-8);l(-11,8,-11,14);
            l(2,0,-19,0);l(-19,0,-13,-6);l(-19,0,-13,6);break;
        case Tower:
            l(0,-6,-10,16);l(0,-6,10,16);l(-6,8,6,8);ring(x,y-8,3,2.4f,c);
            for(int a:{-1,1}){l(7*a,-16,11*a,-8);l(11*a,-8,7*a,-1);l(12*a,-20,17*a,-8);l(17*a,-8,12*a,2);}
            break;
        case Access:
            l(-7,-17,-7,16);l(8,-17,8,16);round(x-7,y-5,10,15,3,c);round(x+8,y+5,10,15,3,c);
            break;
        case Ladder:
            for(float d:{-1.f,1.f})l(d*10+5,-18,d*10-5,18);
            for(int j=-12;j<=12;j+=8)l(-10-j*.27f,j,10-j*.27f,j);
            break;
        case Climb:
            l(-10,14,-10,-15);l(-17,-8,-10,-15);l(-10,-15,-3,-8);
            l(10,-14,10,15);l(17,8,10,15);l(10,15,3,8);break;
        }
    }
    int wrap(const std::string& str,float x,float y,float width,float size,float step,Color c,int align=0)const{
        std::string lineText,word;int n=0;
        for(size_t p=0;p<=str.size();p++){
            if(p==str.size()||str[p]==' '||str[p]=='\n'){
                if(!lineText.empty()&&measure(lineText+" "+word,size)>width){
                    text(lineText,x,y+n*step,size,c,align,width);n++;lineText.clear();
                }
                lineText+=(lineText.empty()?"":" ")+word;word.clear();
                if(p<str.size()&&str[p]=='\n'){text(lineText,x,y+n*step,size,c,align,width);n++;lineText.clear();}
            }else word+=str[p];
        }
        if(!lineText.empty())text(lineText,x,y+n*step,size,c,align,width);
        return n+1;
    }
};
}

void Game::positionBoard(){
    V dir=s.head.forward().xz().unit();
    if(dir.len2()<.5f)dir=s.body.forward();
    float tilt=clamp(s.head.forward().y,-.49f,.23f);
    Pose face=input.vr?aim(s.head.p,dir+Y*(tilt-.067f)):s.head;
    if(face.forward().len2()<.5f)face=ry(s.yaw).moved(s.head.p);
    board=face.at({0,0,-plane});
    s.hover=-1;boardCursor={4000,4000,0};
}
void Game::updateMenu(){
    if(s.phase==Lobby&&input.choice>=1&&input.choice<=6){start(Course(input.choice-1));return;}
    if(key(KRecenter)||pressed(0,ClickStick))positionBoard();
    s.hover=-1;
    if(input.vr){
        if(pressed(0,Trigger)||pressed(0,Grip)||(!tracked(1)&&tracked(0)))s.activeHand=0;
        if(pressed(1,Trigger)||pressed(1,Grip)||(!tracked(0)&&tracked(1)))s.activeHand=1;
        Pose r=s.hands[s.activeHand].ray;
        V a=board.local(r.p),d=board.invRot(r.forward());
        if(d.z<-.018f&&a.z>0&&tracked(s.activeHand)){
            V v=a-d*(a.z/d.z);boardCursor={v.x/px,-v.y/px,0};
        }else boardCursor={4000,4000,0};
    }else{
        board=s.head.at({0,0,-plane});
        boardCursor={input.cursorX*plane/px,input.cursorY*plane/px,0};
    }
    for(auto b:buttons(s.phase)){
        if(fabsf(boardCursor.x-b.x)<=b.w*.5f&&fabsf(boardCursor.y-b.y)<=b.h*.5f)s.hover=b.id;
    }
    if(s.hover<0||(!pressed(0,Trigger)&&!pressed(1,Trigger)&&!pressed(0,Grip)&&!pressed(1,Grip)))return;
    if(s.phase==Lobby&&s.hover<6){start(Course(s.hover));return;}
    play(snd_grab,.38f);pulse(s.activeHand,.29f);
    if(s.hover==Tutorials)guide=!guide;
    else if(s.hover==SoundToggle)sound=!sound;
    else if(s.hover==Instructions){s.prevPhase=s.phase;s.phase=Manual;positionBoard();}
    else if(s.hover==Retry)start(s.course);
    else if(s.hover==Exit)exit=true;
    else if(s.hover==Continue)pause();
    else if(s.hover==Back){if(s.phase==Manual)pause();else lobby();}
}
void Game::drawHUD(){
    Sheet screen{{hud,s.head.at({0,0,-plane})}};
    if(s.flash>0)screen.rect(0,0,4200,4000,0x041321,sat(s.flash*5));
    if(s.phase==Live){
        auto& d=screen;
        if(latched(MaskItem)){
            // Lens rim stays outside the central field of view.
            for(int n=0;n<56;n++){
                float a=n*tau/56,b=(n+1)*tau/56;
                auto p=[&](float t,float r){return d.pos(cosf(t)*936*r,(sinf(t)*534+31)*r);};
                d.g.faded(.79f).panel(p(a,1),p(b,1),p(b,2),p(a,2),0x071221,Flat);
                d.g.panel(p(a,.984f),p(b,.984f),p(b,1),p(a,1),0x1b2b35,Flat);
            }
            d.g.faded(.77f).rect(d.pos(0,494),.65f,.4f,ink,Halo);
        }
        float topY=input.vr?-312.f:-401.f;
        d.frame(-340,topY,204,75);d.text("Набрано баллов",-340,topY-13,19.5f);
        d.text(fmt("%d из 100",s.book.total()),-340,topY+13,22);
        d.frame(340,topY,118,75);
        d.text(clockText(ceilf(s.limit-s.elapsed)),340,topY,27,s.limit-s.elapsed<30?0xff9358:white);
        if(s.feedbackTime>0){
            float dy=(1.f-sat(s.feedbackTime*3.f))*-14;
            d.g.faded(.42f).rect(d.pos(0,75+dy),1.2f,.69f,0x101b20,Halo);
            if(s.feedback<0){
                for(int sign:{-1,1}){
                    d.line(-146,26+dy,-120,70*sign+26+dy,5,focus);
                    d.line(-94,26+dy,-120,70*sign+26+dy,5,focus);
                }
            }
            d.text(fmt("%+d",s.feedback),s.feedback<0?27:0,26+dy,109,focus);
            d.wrap(s.banner,0,118+dy,550,34,41,focus);
        }
        if(s.tipTime>0){
            float w=clamp(measure(s.tip,24)+74,284.f,1030.f);
            d.round(0,-219,w,57,9,0x2d1f15,.90f);
            d.text(s.tip,0,-219,24,0xffdb82,0,w-32);
        }
        int hand=s.hands[1].focus||s.hands[1].held?1:0;
        if(s.hands[0].held&&!s.hands[1].held)hand=0;
        auto& palm=s.hands[hand];
        if(!input.vr){
            Color c=palm.focus?(palm.held?green:focus):white;
            d.ring(0,0,5,1.8f,ink,18);d.ring(0,0,4,1.6f,c,18);d.round(0,0,2,2,1,c);
        }
        if((s.drillTime>0&&s.drillTime<2.2f)||(s.repair>0&&s.repair<2.4f)){
            float amount=s.course==Tower?s.repair/2.4f:s.drillTime/2.2f;
            d.round(0,56,218,10,5,navy);d.round((amount-1)*106,56,212*amount,6,3,green);
        }
        if(!input.vr&&s.selectTime>0&&onPerson(s.selection)){
            auto text="Tab  ·  Пояс     /     "+prop(s.selection).name+"     /     E  ·  Взять";
            float w=clamp(measure(text,23)+60,374.f,1120.f);
            d.frame(0,-309,w,56,true);d.text(text,0,-309,23,white,0,w-32);
        }
        if(guide){
            auto info=hint();
            if(!input.vr&&onPerson(info.item)&&info.item!=Pouch)info.text="E  ·  "+info.text;
            auto* z=zone(info.item);
            float guideY=input.vr?337.f:429.f;
            if(z){
                V p=s.head.local(z->nearest(s.head.p));
                float a=atan2f(-p.y,p.x);
                float hx=cosf(a),hy=sinf(a);
                float scale=plane/px/std::max(-p.z,.08f);
                float x=p.x*scale,y=-p.y*scale;
                if(p.z>-.04f||fabsf(x)>577||fabsf(y)>299){
                    if(p.z>0&&fabsf(p.x)<.12f){hx=1;hy=0;}
                    x=hx*546;y=hy*279;
                    d.round(x,y,50,50,25,marine,.82f);
                    for(float k:{-1.f,1.f})d.line(x+10*hx,y+10*hy,x-6*hx-k*10*hy,y-6*hy+k*10*hx,4,gold);
                }else if(!palm.focus&&sqrtf(x*x+y*y)>42.f&&p.z<-.35f){
                    d.ring(x,y,13,2.5f,gold);d.ring(x,y,6,2,gold);
                }
            }
            std::string use=context(hand);
            if(!use.empty()){
                float w=std::min(712.f,measure(use,21)+45);
                d.round(0,guideY-68,w,44,7,marine,.83f);
                d.text(use,0,guideY-68,21,palm.held&&palm.focus?green:white,0,w-22);
            }
            float w=clamp(measure(info.text,24)+90,310.f,1020.f);
            d.round(0,guideY,w,64,10,marine,.93f);d.round(-w*.5f+6,guideY,5,40,2,gold);
            d.text(info.text,0,guideY,24,white,0,w-46);
        }
        return;
    }
    if(s.phase==Falling){
        float t=s.fallTime;
        if(t<.68f)screen.rect(0,0,4000,4000,0x100f19,.96f*ease(t/.51f));
        if(t>2.02f||input.vr){
            screen.rect(0,0,4000,4000,0xad1127,.67f*ease(t/.5f));
            screen.text("Срыв без страховки",0,-57,59);
            screen.wrap("Вы потеряли точку опоры, когда страховка была отключена. Посмотрите журнал попытки и повторите упражнение.",0,27,779,29,39,white);
        }
        return;
    }
    Sheet d{{hud,board}};
    auto drawButton=[&](const ButtonRect& b,const std::string& label){
        bool active=s.hover==b.id;
        d.frame(b.x,b.y,b.w,b.h,active,9);
        d.text(label,b.x,b.y,23,active?white:ice,0,b.w-26);
    };
    screen.rect(0,0,4000,4000,0x04172a,s.phase==Lobby?.235f:.38f);
    if(s.phase==Lobby){
        // Left title and actions, right selection panel. Both are on the same virtual plane.
        d.g.faded(.89f).rect(d.pos(-456,84),3.37f,3.31f,0x001222,Halo);
        d.round(-388,0,674,868,22,0x061627,.86f);
        d.round(330,0,766,868,20,0x071c2f,.94f);
        d.round(-593,-346,181,43,6,0x16445c);
        d.icon(2,-659,-345,aqua);
        d.text("ВЫСОТА",-623,-345,21,aqua,-1);
        d.text(input.vr?"OPENXR   /   VR":"РЕЖИМ ПК",-77,-345,17,ice,1);
        d.text("Работы",-689,-196,88,white,-1);
        d.text("на высоте",-689,-103,88,white,-1);
        d.line(-685,-18,-600,-18,6,gold);
        std::string brief=s.hover>=0&&s.hover<6?task(Course(s.hover)):
            "Выберите упражнение на полигоне. Начните с подсказками или пройдите сценарий самостоятельно.";
        d.wrap(brief,-685,52,589,28,40,ice,-1);
        d.text("Выбор упражнения",-17,-359,34,white,-1);
        d.text(input.vr?"06":"Клавиши 1–6",672,-359,18,ice,1);
        for(const auto& b:buttons(Lobby)){
            bool active=s.hover==b.id;
            if(b.id<6){
                Course c=Course(b.id);
                d.round(b.x,b.y,b.w,b.h,10,active?aqua:0x29516a,active?1:.8f);
                d.round(b.x,b.y,b.w-3,b.h-3,9,active?0x154965:0x102e45);
                d.text(fmt("%02d",b.id+1),11,b.y,17,active?white:0x8db6cd);
                d.icon(b.id,69,b.y,active?gold:aqua);
                d.text(title(c),113,b.y,26,white,-1,408);
                if(best[c])d.text(fmt("%d/100",best[c]),554,b.y,16,mint,1);
                d.text(clockText(float(limit(c))),619,b.y,21,active?gold:ice);
            }else if(b.id==Tutorials)drawButton(b,guide?"Подсказки вкл.":"Подсказки выкл.");
            else if(b.id==Instructions)drawButton(b,"Управление");
            else if(b.id==SoundToggle){
                d.text(sound?"Звук включён":"Звук выключен",-604,387,19,active?gold:ice,-1);
            }else drawButton(b,"Выход");
        }
        d.text("Учебная симуляция", -17,390,19,ice,-1);
    }else if(s.phase==Review){
        d.frame(0,0,1220,805);
        d.text(std::string(title(s.course))+(s.success?" · Задание выполнено":" · Попытка завершена"),-543,-332,38,white,-1,1094);
        d.text(fmt("Набрано баллов  %d/100       Время  %s",s.book.total(),clockText(s.elapsed).c_str()),-543,-266,29,s.success?mint:0xff7c76,-1);
        d.line(-542,-217,542,-217,1.8f,edge);
        float y=-171;
        for(const auto& r:s.book.rows){
            d.text(r.at<0?"—":clockText(r.at),-540,y,22,ice,-1);
            d.text(r.label,-407,y,24,white,-1,725);
            if(r.at>=0&&r.points>0)d.check(375,y,20,r.points==r.max?mint:gold);
            else{d.line(368,y-7,382,y+7,3,scarlet);d.line(368,y+7,382,y-7,3,scarlet);}
            d.text(fmt("%d/%d",r.points,r.max),535,y,24,white,1);
            y+=46;
        }
        if(!s.book.errors.empty()){
            const auto& e=s.book.errors.back();
            d.text(clockText(e.time),-540,y,21,ice,-1);
            d.text(e.note,-407,y,22,0xff9689,-1,736);
            if(e.delta)d.text(fmt("%d",e.delta),535,y,24,0xff9689,1);
        }
        d.text(s.reason,-540,226,25,s.success?mint:0xffada5,-1,1060);
        for(auto b:buttons(Review))drawButton(b,b.id==Retry?"Повторить":"Главное меню");
    }else if(s.phase==Manual){
        d.frame(0,0,1270,846);
        d.text("Управление",-566,-351,38,white,-1);
        d.text(input.vr?"Контроллеры OpenXR":"Мышь и клавиатура",567,-351,24,aqua,1);
        const char* pc[][2]={
            {"W A S D  /  мышь","Перемещение и обзор. Ctrl снижает высоту взгляда."},
            {"ЛКМ  /  ПКМ","Правая и левая руки. Нажмите, чтобы взять. Ещё раз, чтобы отпустить."},
            {"B  /  Tab  /  E","B — надеть или убрать. Tab — выбор на поясе. E — взять предмет."},
            {"Q  /  R","Взять левый или правый карабин. Нажмите снова на точке крепления."},
            {"Захват + W / S","Удерживайте кнопку мыши на перекладине для подъёма или спуска."},
            {"F  /  G","Применить инструмент правой или левой рукой. Для подъёма на жумаре — W."},
            {"Пробел","Прицельтесь в пол и отпустите для перемещения по свободному пути."},
            {"H  /  Esc","Подсказки и пауза. В меню доступны повтор и смена упражнения."}};
        const char* vr[][2]={
            {"Левый стик","Перемещение. Нажатие на стик возвращает центр обзора."},
            {"Правый стик","Поворот на 30° за одно отклонение."},
            {"Боковой захват","Поднесите руку, удерживайте предмет, отпустите в точке установки."},
            {"Курок","Дрель, ключ, рация, рычаг спуска. В меню выберите пункт лучом."},
            {"Перекладины","Зажмите боковой захват и тяните руку вниз. Чередуйте руки."},
            {"Жумар","Поднимите в зелёную зону. Удерживайте педаль или курок для подъёма."},
            {"A / X","Удерживайте, чтобы навести дугу на пол. Отпустите для перехода."},
            {"B / Y","Пауза. Здесь доступны подсказки, повтор и смена упражнения."}};
        for(int j=0;j<8;j++){
            float y=-263+j*64;
            const auto& r=input.vr?vr[j]:pc[j];
            d.text(r[0],-566,y,23,aqua,-1,255);
            d.text(r[1],-273,y,22,white,-1,838);
            d.line(-566,y+32,566,y+32,1,edge,.57f);
        }
        d.text("Правила и баллы относятся к симуляции. Для обучения персонала нужна проверка инструктора.",0,258,19,ice,0,1150);
        drawButton(buttons(Manual).front(),"Назад");
    }else if(s.phase==Paused){
        d.frame(0,0,720,815);d.text("Пауза",0,-312,45);
        d.text(title(s.course),0,-241,26,aqua);
        for(auto b:buttons(Paused)){
            std::string l;
            if(b.id==Continue)l="Продолжить";
            if(b.id==Retry)l="Повторить";
            if(b.id==Tutorials)l=guide?"Подсказки вкл.":"Подсказки выкл.";
            if(b.id==Instructions)l="Управление";
            if(b.id==SoundToggle)l=sound?"Звук вкл.":"Звук выкл.";
            if(b.id==Back)l="Главное меню";
            drawButton(b,l);
        }
    }
    if(input.vr&&fabsf(boardCursor.x)<1400&&fabsf(boardCursor.y)<980){
        V p=board.pt(d.pos(boardCursor.x,boardCursor.y));
        d.ring(boardCursor.x,boardCursor.y,10,3,s.hover>=0?gold:aqua);
        d.round(boardCursor.x,boardCursor.y,7,7,3,white);
        Draw{hud}.rod(s.hands[s.activeHand].ray.p,p,.0016f,aqua,Flat,7);
    }
}
}
