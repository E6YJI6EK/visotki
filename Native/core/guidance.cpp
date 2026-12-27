#include "training.hpp"

namespace height {
Guide Game::hint()const{
    const bool vr=input.vr;
    for(int h:{1,0}){
        int id=s.hands[h].held;
        if(!id)continue;
        if(id==Helmet||id==Mitts||id==Body||id==MaskItem||id==SpareHelmet||id==BadBody){
            if(!vr)return {"B  ·  Надеть предмет",0};
            if(id==Helmet||id==SpareHelmet||id==MaskItem)return {"Поднесите предмет к голове и отпустите",TargetHead};
            if(id==Mitts)return {"Поднесите перчатки к груди",TargetMitts};
            return {"Поднесите привязь к поясу и отпустите",TargetBelt};
        }
        if(id==Device&&s.course==Rescue)return {"Подвесьте лебёдку к верхнему кольцу",TargetAnchor};
        if(id==RescueEnd)return s.course==Fire?Guide{"Закрепите конец каната на верхнем кольце",TargetAnchor}:
            Guide{"Присоедините канат к кольцу пострадавшего",TargetVictim};
        if(id==RadioItem)return !s.called?Guide{vr?"Удерживайте курок рации":"F  ·  Вызвать напарника",0}:Guide{"Верните рацию на ящик",TargetStore};
        if(id==LeftHook||id==RightHook){
            if(s.course==Tower){
                int j=clamp(int((s.feet.y+1.81f)/1.16f),1,8);
                return {vr?"Перенесите карабин на элемент мачты":"Наведите на балку и нажмите кнопку руки",TargetRung+j*2};
            }
            if(s.course==Ladder&&s.atWork&&!s.drilled)return {"Закрепите карабин на кольце над меткой",TargetAnchor};
            if(s.course==Climb&&s.route==Deck&&!prop(Machine).belt())return {"Перестегнитесь на поручень настила",TargetRail};
            return {vr?"Закрепите на опоре или верните на пояс":"Укажите опору или нажмите B для возврата на пояс",TargetBelt};
        }
        if(id==Nut)return {"Вставьте болт в отверстие кронштейна",TargetBolt};
        if(id==Wrench&&!s.fixed)return {vr?"Подведите ключ к болту и нажмите курок":"Наведите ключ на болт и удерживайте F",TargetBolt};
        if(id==Machine&&s.course==Ladder){
            if(!s.drilled)return {vr?"Подведите сверло к кресту и удерживайте курок":"Наведите на жёлтый крест и удерживайте F",TargetDrill};
            if(s.route==Floor)return {"Положите дрель на правый стол у старта",TargetStore};
        }
        if(id>=ShortLadder&&id<=DamagedLadder)return s.drilled?Guide{"Верните лестницу на стойку",TargetRack}:
            Guide{"Перенесите лестницу к жёлтой площадке",TargetStand};
        if(id==Wrap&&s.atWork&&!s.fixed)return {"Закрепите строп на ферме мачты",TargetRail};
        if(id==Safety&&prop(id).previous==Location::Belt)return {"Закрепите зажим на правом канате",TargetBackup};
        if(id==Jumar&&prop(id).previous==Location::Belt)return {"Закрепите жумар на левом канате",TargetAscend};
        if(id==DownGear&&s.atWork)return {"Установите спусковое устройство на рабочий канат",TargetAscend};
        return {vr?"Поднесите к поясу и отпустите захват":"B  ·  Закрепить на поясе",TargetBelt};
    }
    if(!latched(Body))return {"Возьмите и наденьте страховочную привязь",Body};
    if(!latched(Helmet))return {"Наденьте исправную каску",Helmet};
    if(!latched(Mitts))return {"Наденьте перчатки",Mitts};
    if(s.course==Rescue){
        if(!latched(Device))return {"Возьмите лебёдку с дальнего ящика",Device};
        if(!s.ropeReady)return {"Возьмите свободный конец каната под лебёдкой",RescueEnd};
        if(!s.raisedOnce)return {vr?"Поверните штурвал, чтобы разгрузить карабин":"Удерживайте ЛКМ на штурвале",Crank};
        if(!s.oldOff)return {"Отстегните исходный карабин пострадавшего",OldClip};
        if(!s.called)return {"Свяжитесь с напарником по рации",RadioItem};
        return {vr?"Потяните рычаг вниз и удерживайте":"Удерживайте ЛКМ на рычаге спуска",BrakeItem};
    }
    if(s.course==Fire){
        if(!latched(MaskItem))return {"Наденьте маску с ближнего ящика",MaskItem};
        if(!prop(Device).belt())return {"Возьмите устройство эвакуации",Device};
        if(!s.ropeReady)return {"Возьмите свободный карабин на груди",RescueEnd};
        if(latched(LeftHook)||latched(RightHook))return {"Верните карабин с ограждения на пояс",latched(LeftHook)?LeftHook:RightHook};
        if(s.startedDown)return {"Идёт спуск",0};
        if(s.feet.z<-.83f)return {"Подойдите к краю настила",TargetAnchor};
        return {vr?"Потяните рычаг на поясе":"Удерживайте ЛКМ на рычаге у пояса",BrakeItem};
    }
    if(s.course==Access){
        if(s.startedDown&&s.route==Floor){
            if(latched(Safety))return {"Отсоедините карабин от правого каната",Safety};
            if(latched(DownGear))return {"Отсоедините карабин спускового устройства",DownGear};
            if(!prop(Machine).belt())return {"Верните дрель на пояс",Machine};
            return {"Вернитесь за стол со снаряжением",TargetStore};
        }
        for(int id:{Safety,Jumar,DownGear})if(prop(id).place==Location::World)return {"Закрепите на поясе · "+prop(id).name,id};
        if(flatDist(base(Access),s.feet)>.79f)return {"Подойдите к двум канатам у стены",TargetAscend};
        if(!latched(Safety))return {"Снимите с пояса страховочный зажим",Safety};
        if(!latched(Jumar)&&!latched(DownGear))return {"Возьмите жумар с пояса",Jumar};
        if(!s.atWork){
            if(s.safetyY-s.feet.y<.53f)return {vr?"Сдвиньте правый зажим выше":"Удерживайте ЛКМ на правом зажиме",Safety};
            if(s.stroke>.01f)return {vr?"Подтянитесь за педаль или нажмите курок":"Удерживайте W, чтобы встать на педаль",Loop};
            return {vr?"Сдвиньте жумар в зелёную зону":"Удерживайте ЛКМ на жёлтом жумаре",Jumar};
        }
        if(!prop(Machine).belt())return {"Возьмите дрель с кондиционера",Machine};
        if(!latched(DownGear))return {"Перенесите спусковое устройство с пояса на канат",DownGear};
        if(latched(Jumar))return {"Снимите жумар и верните на пояс",Jumar};
        return {vr?"Удерживайте рукоять и курок для спуска":"Удерживайте ЛКМ на спусковом устройстве",DownGear};
    }
    if(!equipped()){
        if(s.course==Tower&&latched(YLine))return {"Возьмите строп позиционирования",Wrap};
        if(s.course==Ladder)return {"Выберите строп и закрепите на привязи",ILine};
        return {"Закрепите двухплечевой строп на привязи",YLine};
    }
    if(s.course==Ladder){
        if(!s.ladderId&&!s.drilled)return {"Осмотрите лестницы у стены и выберите подходящую",GoodLadder};
        if(!s.switched)return {"Нажмите кнопку справа от лестницы",Switch};
        if(s.drilled&&s.route==Floor){
            if(prop(Machine).place!=Location::Returned)return {"Снимите дрель с пояса и отнесите к столу",Machine};
            if(s.ladderId)return {"Уберите лестницу на место",GoodLadder};
            return {"Вернитесь к месту начала работы",TargetStore};
        }
        if(s.atWork&&!s.drilled&&s.route==LadderRoute){
            if(!covered())return {"Закрепите карабин над жёлтым крестом",LeftHook};
            return {"Возьмите дрель с полки слева",Machine};
        }
        if(s.drilled&&!prop(Machine).belt()&&s.route!=Floor)return {"Снимите и закрепите дрель на поясе",Machine};
        if(s.drilled&&covered()){
            if(!s.hands[0].climbing&&!s.hands[1].climbing)return {vr?"Держитесь за ступень перед спуском":"Зажмите ПКМ на ступени для спуска",TargetRung+12};
            return {vr?"Держась за ступень, верните карабин на пояс":"Снимите карабин свободной рукой, затем B",latched(LeftHook)?LeftHook:RightHook};
        }
    }
    if(s.course==Tower){
        if(!covered())return {vr?"Прикрепите карабин к ферме мачты":"Q или R  ·  Взять карабин у мачты",LeftHook};
        if(s.atWork&&s.route==LadderRoute){
            if(!s.fixed){
                if(!latched(Wrap))return {"Закрепите строп позиционирования на мачте",Wrap};
                if(!s.open)return {vr?"Нажмите курок над крышкой поясного ящика":"B  ·  Открыть ящик с инструментами",Pouch};
                if(!latched(Nut))return {"Возьмите болт из ящика",Nut};
                return {"Возьмите гаечный ключ",Wrench};
            }
            if(latched(Wrap))return {"Снимите строп позиционирования",Wrap};
        }
        for(int id:{LeftHook,RightHook}){
            const auto& p=prop(id);
            if(p.attached()&&((!s.fixed&&s.feet.y>p.base.p.y+.35f)||(s.fixed&&p.base.p.y-s.feet.y>2.36f))){
                int other=id==LeftHook?RightHook:LeftHook;
                if(!latched(other))return {s.fixed?"Пристегните второй карабин ниже":"Пристегните второй карабин выше",other};
                return {"Переставьте карабин на следующую балку",id};
            }
        }
    }
    if(s.course==Climb){
        for(int id:{LeftHook,RightHook}){
            if(latched(id)&&prop(id).fixedAt>=TargetRung&&prop(id).fixedAt<TargetRail)
                return {"Переместите строп с перекладины на поручень",id};
        }
        if(s.route==Deck){
            if(!prop(Machine).belt()){
                if(latched(Lifeline)&&!latched(LeftHook)&&!latched(RightHook))return {"Закрепите карабин стропа на поручне",LeftHook};
                if(latched(Lifeline))return {"Отстегните карабин вертикальной линии у пояса",Lifeline};
                return {"Пройдите по настилу и возьмите дрель",Machine};
            }
            if(!latched(Lifeline))return {"У лестницы верните карабин линии на пояс",Lifeline};
            if(latched(LeftHook)||latched(RightHook))return {"Снимите строп с поручня",latched(LeftHook)?LeftHook:RightHook};
            return {"Возьмитесь за синюю стойку лестницы у края",TargetRail+5};
        }
        if(!latched(Lifeline)&&(!s.atWork||(s.route==Floor&&!prop(Machine).belt())))return {"Закрепите красный карабин вертикальной линии на поясе",Lifeline};
    }
    if(s.route==Floor&&flatDist(s.feet,base(s.course))>1.18f)return {"Подойдите к месту подъёма",TargetRung+4};
    bool downwards=s.drilled||s.fixed||prop(Machine).belt();
    if(vr)return {downwards?"Перехватывайте перекладины и спускайтесь":"Захватите перекладину и потяните руку вниз",0};
    return {downwards?"ЛКМ на перекладине + S  ·  Спуск":"ЛКМ на перекладине + W  ·  Подъём",0};
}
std::string Game::context(int h)const{
    const Hand& hand=s.hands[h];
    if(hand.pulling||hand.climbing)return "";
    if(hand.focus){
        const auto* z=zone(hand.focus);
        if(z){
            std::string action=hand.held?"Отпустить":(hand.focus>=TargetRung?"Захват":"Взять");
            if(hand.focus==Switch||hand.focus==Pouch)action="Нажать";
            if(hand.focus==OldClip||(hand.focus==Lifeline&&latched(Lifeline)))action="Отстегнуть";
            if(s.startedDown&&s.route==Floor&&(hand.focus==Safety||hand.focus==DownGear))action="Отсоединить";
            if(hand.focus==TargetDrill||hand.focus==TargetBolt)return z->label;
            if(hand.focus==BrakeItem||hand.focus==Crank)action="Удерживать";
            return z->label+"   ·   "+(input.vr?action:(h==1?"ЛКМ":"ПКМ"));
        }
    }
    if(hand.held)return prop(hand.held).name;
    return "";
}
}
