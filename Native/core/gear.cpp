#include "scene.hpp"

namespace height {
void Gear::hook(Draw g,float open,bool big){
    if(big){
        // Scaffold hook. The lower lever and the spring gate move together.
        g.path({{.057f,.02f,0},{.057f,.054f,0},{.049f,.073f,0},{.031f,.086f,0},{.005f,.089f,0},
                {-.021f,.086f,0},{-.045f,.067f,0},{-.055f,.041f,0},{-.05f,.012f,0},
                {-.028f,-.044f,0},{-.014f,-.079f,0},{0,-.094f,0}},.0115f,steel,Metal,12);
        g.rod({.057f,.02f,0},{.044f,.017f,0},.011f,zinc);
        g.hoop({0,-.09f,0},.017f,.018f,.007f,steel,Metal,14);
        g.box({-.008f,-.057f,0},{.036f,.059f,.018f},0x9ca6aa,Metal);
        auto gate=g.child(at({.006f,-.076f,0})*rz(open*.93f));
        gate.beam({},{.049f,.095f,0},.013f,.02f,zinc);
        gate.beam({.016f,.032f,0},{.024f,.014f,0},.007f,.014f,gunmetal);
        g.beam({-.011f,-.073f,0},{-.061f+.017f*open,-.006f,0},.01f,.018f,steel);
        for(V p:{V{.005f,-.076f,0},V{-.013f,-.044f,0}})g.rod(p-Z*.013f,p+Z*.013f,.0047f,gunmetal,Metal,8);
    }else{
        g.path({{.024f,.024f,0},{.022f,.041f,0},{.017f,.049f,0},{.006f,.055f,0},
            {-.007f,.054f,0},{-.018f,.05f,0},{-.025f,.039f,0},{-.023f,-.029f,0},
            {-.02f,-.043f,0},{-.013f,-.048f,0},{-.001f,-.051f,0},{.011f,-.048f,0},{.016f,-.039f,0},{.016f,-.028f,0}},.0068f,signal,Metal,12);
        auto gate=g.child(at({.016f,-.034f,0})*rz(.89f*open));
        gate.rod({},{.008f,.061f,0},.0055f,chrome,Metal,10);
        gate.rod({.005f,.024f,0},{.007f,.047f,0},.007f,zinc,Metal,12);
        for(float t:{.028f,.033f,.038f,.043f})gate.rod({.005f,t,0},{.005f,t+.001f,0},.0075f,0x899799);
        g.rod({.016f,-.033f,-.007f},{.016f,-.033f,.007f},.0027f,charcoal,Metal,8);
        g.child(at({-.023f,0,.0069f})*rz(pi/2)).text("V  /  04  ·  LOCK",{0,0,0},.00365f,white);
    }
}
void Gear::helmet(Draw g,int variant){
    Color orangeShell=variant==1?0xf9aa42:0xff862e;
    g.ell({0,.008f,0},{.121f,.127f,.15f},orangeShell,Paint,23,10,-.15f,1.57f);
    g.ell({0,.004f,-.038f},{.128f,.012f,.163f},orangeShell,Paint,22,6);
    g.ell({0,-.003f,0},{.113f,.018f,.139f},0x292f33,Rubber,18,6);
    for(float side:{-1.f,1.f}){
        g.child(at({.044f*side,.119f,-.007f})*rz(-side*.36f)).ell({},{.011f,.009f,.077f},0xe76924,Paint,11,6);
        for(int i=0;i<4;i++){
            float z=-.047f+.034f*i;
            g.child(at({.099f*side,.076f,z})*rz(-side*.64f)*ry(-z)).box({},{.005f,.024f,.017f},0x292d33,Rubber);
        }
        g.box({side*.117f,.031f,-.012f},{.011f,.024f,.042f},charcoal,Rubber);
        g.beam({side*.112f,-.003f,-.054f},{side*.091f,-.115f,-.015f},.009f,.016f,ink,Rubber);
        g.beam({side*.106f,-.003f,.069f},{side*.091f,-.115f,-.015f},.009f,.016f,ink,Rubber);
    }
    g.path({{-.09f,-.115f,-.015f},{0,-.142f,-.041f},{.09f,-.115f,-.015f}},.007f,ink,Rubber,6);
    g.box({.048f,-.131f,-.025f},{.031f,.022f,.014f},gunmetal);
    if(variant==1)g.path({{0,.129f,.025f},{.021f,.118f,.046f},{.011f,.105f,.084f},{.044f,.069f,.117f}},.0028f,0x683424);
}
void Gear::harness(Draw g,bool body){
    for(float s:{-1.f,1.f}){
        V a{.095f*s,.015f,.041f},b{.14f*s,.43f,-.065f},c{.117f*s,.39f,-.22f},d{.063f*s,.06f,-.182f};
        if(!body){
            for(float q:{-.023f,.023f})g.path({a+X*q,b+X*q,c+X*q,d+X*q},.006f,0xc52936,Paint,7);
            for(auto l:{std::pair<V,V>{a,b},{b,c},{c,d}})g.beam(l.first,l.second,.045f,.016f,0x282e36,Rubber);
            g.box({s*.114f,.24f,.006f},{.058f,.044f,.029f},gunmetal,Metal);
            g.box({s*.114f,.24f,.024f},{.047f,.025f,.012f},0x272d31,Rubber);
        }
        auto strap=g.child(at({s*.101f,-.164f,-.068f})*rz(.15f*s)*rx(-pi*.5f));
        strap.hoop({},.102f,.136f,.022f,0x242931,Rubber);
        strap.hoop({0,0,.018f},.104f,.136f,.005f,0xab2336);
        g.beam({s*.173f,-.178f,.005f},{s*.16f,-.019f,.029f},.04f,.019f,0xb51e30);
        g.box({s*.149f,.007f,.069f},{.061f,.063f,.026f},0x677374,Metal);
        g.hoop({s*.19f,-.022f,.032f},.034f,.046f,.008f,0xa9d0a6);
    }
    auto belt=g.child(at({0,0,-.083f})*rx(-pi/2));
    belt.hoop({},.213f,.177f,.037f,0x272a31,Rubber);
    for(float y:{-.032f,.032f})belt.hoop({0,0,y},.226f,.188f,.006f,0xbe2933,Paint);
    g.box({0,.003f,.11f},{.138f,.063f,.024f},0x27292a);
    g.box({0,.002f,.123f},{.081f,.051f,.014f},steel,Metal);
    g.box({0,0,.133f},{.056f,.032f,.01f},charcoal);
    g.hoop({0,.056f,.136f},.045f,.042f,.0075f,0xc4d89b);
    if(!body){
        g.box({0,.275f,0},{.248f,.031f,.018f},0xb6292e);
        g.box({0,.275f,.014f},{.071f,.043f,.022f},gunmetal,Metal);
    }
}
void Gear::glove(Draw g,int hand,float grip,float trigger,bool worn,bool near){
    float side=hand==0?-1.f:1.f;
    Color back=near?0xd4f600:(worn?0xfff6b2:0xecf4fb);
    Color pad=near?0xbbeb00:(worn?0x51c4bf:0xb8e0ec);
    // Palm runs from wrist (+z) to metacarpals (-z). Each finger has 3 articulated links.
    g.cone({0,0,.089f},{0,0,.024f},.034f,.041f,back,Paint,12);
    g.ell({0,0,.003f},{.051f,.025f,.067f},back,Paint,14,9);
    g.ell({-.004f*side,-.013f,-.002f},{.047f,.017f,.058f},pad,Rubber,14,7);
    g.rod({0,0,.07f},{0,0,.088f},.0355f,worn?0x93d7ce:0xafcddf,Rubber,14);
    float lengths[4]={.086f,.094f,.087f,.069f};
    for(int k=0;k<4;++k){
        float s=(k-1.5f)*side;
        float curl=sat(k==0?trigger:grip), len=lengths[k];
        Pose root=at({s*.0214f,0,-.04f+.005f*fabsf(s)})*ry(-s*.056f*(1-curl));
        float r=.0125f-k*.00064f;
        for(int l=0;l<3;l++){
            root=root*rx(-(.14f+.034f*k+curl*(l==1?1.30f:.91f)));
            float part=len*(l==0?.45f:(l==1?.31f:.24f));
            Draw ph=g.child(root);V q={0,0,-part};
            ph.cone({},q,r,r*.91f,back,Paint,9,false);
            ph.rod(-Y*(r*.33f),q-Y*(r*.33f),r*.81f,pad,Rubber,8,false);
            ph.ball({},r,back,Paint,8);
            if(l==2)ph.ball(q,r*.93f,back,Paint,9);
            root=root.at(q);r*=.92f;
        }
    }
    V a={-.034f*side,-.006f,.022f};
    V b=mix({-.069f*side,-.023f,-.005f},{-.052f*side,-.044f,-.004f},grip);
    V c=mix({-.078f*side,-.041f,-.043f},{-.018f*side,-.059f,-.035f},grip);
    g.cone(a,b,.021f,.015f,back,Paint,10);
    g.cone(b,c,.015f,.013f,back,Paint,10);
    g.ball(b,.015f,back);g.ball(c,.013f,back);
    if(worn)g.ell({-.036f*side,-.018f,.012f},{.018f,.014f,.034f},pad,Rubber,10,7);
}
void Gear::drill(Draw g,float spin){
    constexpr Color body=0x286372, grip=0x212e36;
    g.box({0,-.093f,.007f},{.09f,.056f,.127f},charcoal,Rubber);
    g.box({0,-.064f,.007f},{.086f,.014f,.13f},body);
    g.box({0,-.09f,.071f},{.043f,.025f,.01f},0xb83229);
    g.beam({0,-.068f,.012f},{0,.06f,-.009f},.048f,.061f,body);
    g.beam({0,-.054f,.022f},{0,.042f,.009f},.045f,.056f,grip,Rubber);
    g.box({0,.023f,-.043f},{.031f,.034f,.025f},0x101419);
    V p={0,.079f,0};
    g.rod(p-Z*.075f,p+Z*.063f,.048f,body,Paint,20);
    g.cone(p+Z*.062f,p+Z*.084f,.048f,.039f,grip,Rubber,20);
    g.box({0,.124f,-.011f},{.036f,.013f,.046f},0x1e303e);
    for(float x:{-.047f,.047f}){
        for(int k=0;k<6;k++)g.box({x,.082f,.014f+k*.007f},{.005f,.024f,.004f},grip);
        g.box({x,.079f,-.031f},{.004f,.025f,.061f},0x1c3439,Metal);
        g.child(at({x*1.065f,.081f,-.031f})*ry(x<0?-pi/2:pi/2)).text("VOLT",{0,0,0},.014f,white);
    }
    auto bit=g.child(at(p)*rz(spin));
    bit.rod({0,0,-.072f},{0,0,-.104f},.044f,gunmetal,Metal,20);
    bit.cone({0,0,-.103f},{0,0,-.16f},.042f,.021f,charcoal,Metal,16);
    for(int k=0;k<9;k++)bit.rod({0,0,-.11f-k*.005f},{0,0,-.113f-k*.005f},.041f-k*.00188f,0x313a43,Metal,16,false);
    bit.rod({0,0,-.152f},{0,0,-.288f},.0054f,steel,Metal,9);
    V pth[43];for(int i=0;i<43;i++)pth[i]={.0054f*cosf(.79f*i),.0054f*sinf(.79f*i),-.28f+i*.0022f};
    bit.tube(pth,43,.0016f,gunmetal,Metal,5);
    bit.cone({0,0,-.286f},{0,0,-.297f},.0054f,0,zinc,Metal,7);
}

void Gear::winch(Draw g,float turn,bool loose){
    g.rod({0,0,-.071f},{0,0,.03f},.116f,0x1c242c,Metal,24);
    g.rod({0,0,-.028f},{0,0,-.012f},.119f,0x404a4e,Metal,24);
    g.rod({0,0,.03f},{0,0,.062f},.048f,gunmetal,Metal,16);
    g.rod({0,0,.064f},{0,0,.075f},.025f,zinc,Metal,6);
    auto wheel=g.child(at({0,0,.057f})*rz(turn));
    for(int k=0;k<4;k++){
        auto r=wheel.child(rz(k*pi*.5f));
        r.box({0,.087f,0},{.023f,.12f,.019f},charcoal,Metal);
        r.box({0,.132f,.001f},{.034f,.015f,.024f},0x495057);
    }
    wheel.hoop({},.142f,.142f,.016f,0x141d25,Rubber,42);
    wheel.rod({.14f,0,0},{.14f,0,.067f},.011f,steel);
    wheel.rod({.14f,0,.026f},{.14f,0,.094f},.015f,gold);
    hook(g.child(at({0,.148f,-.023f})*rz(.3f)),0,false);
    g.box({0,-.091f,.035f},{.081f,.028f,.007f},0xe2edee);
    g.text("R-300",{0,-.091f,.04f},.017f,ink);
    if(loose){
        V pts[82];
        for(int i=0;i<82;i++){
            float a=.39f*i;
            pts[i]={.132f*sinf(a),-.25f+.076f*cosf(a),-.08f+i*.0017f};
        }
        g.tube(pts,82,.007f,scarlet,Fiber,7);
    }
}
void Gear::ladder(Draw g,int type,float length,bool marks){
    for(float s:{-1.f,1.f}){
        g.box({.313f*s,length*.5f,0},{.039f,length,.071f},0xc5cfd4,Metal);
        g.box({.313f*s,.039f,0},{.048f,.078f,.087f},type==2?steel:blue,Rubber);
        g.box({.313f*s,length-.024f,0},{.046f,.06f,.082f},blue,Rubber);
        for(float y=.3f;y<length-.14f;y+=.30f)g.box({s*.334f,y,0},{.005f,.016f,.038f},ink);
    }
    for(float y=.30f;y<length-.15f;y+=.30f){
        if(type==2&&fabsf(y-1.2f)<.03f) {
            g.beam({-.302f,y,0},{.05f,y-.08f,0},.034f,.044f,steel);continue;
        }
        g.box({0,y,0},{.62f,.034f,.046f},steel,Metal);
        if(marks)for(float p:{-.015f,0.f,.015f})g.box({0,y+.018f,p},{.6f,.003f,.002f},0x627788);
    }
    g.box({.313f,1.08f,.036f},{.034f,.155f,.004f},white);
    auto sticker=g.child(at({.313f,1.08f,.039f})*rz(.5f*pi));
    sticker.text(fmt("№ 04%d   /   %.1f М",type+1,length),{},.013f,ink);
    if(type==2)g.box({0,1.5f,.024f},{.106f,.034f,.004f},0xe65544);
}
void Gear::dish(Draw g){
    g.ell({0,0,-.07f},{.53f,.53f,.119f},white,Metal,32,14);
    g.hoop({0,0,.002f},.527f,.527f,.014f,zinc,Metal,42);
    g.rod({0,-.51f,.01f},{0,-.12f,.47f},.019f,steel);
    g.rod({0,-.115f,.4f},{0,-.118f,.5f},.061f,0xb7c9d4,Metal,18);
    g.rod({0,-.115f,.377f},{0,-.115f,.407f},.071f,0x607a93,Metal,20);
    g.cable({0,-.11f,.5f},{.016f,-.58f,-.088f},.088f,.008f,ink);
}
void Gear::draw(Draw g,Tool item,float state,int variant){
    switch(item){
    case Tool::Harness:harness(g);break;
    case Tool::Lid:helmet(g,variant);break;
    case Tool::Gloves:
        for(int i=0;i<2;i++)glove(g.child(at({(i-.5f)*.16f,0,0})*ry((i-.5f)*.37f)),i,.02f,0,true,false);
        break;
    case Tool::Single:case Tool::Double:case Tool::Reel:{
        const bool two=item==Tool::Double;
        if(item==Tool::Reel){
            g.rod({0,-.014f,0},{0,.036f,0},.071f,charcoal,Metal,22);
            g.rod({0,.036f,0},{0,.037f,0},.057f,white,Metal,22);
            g.child(at({0,.039f,0})*rx(-pi/2)).text("STOP",{},.021f,ink);
        }else{
            g.box({0,0,0},{.087f,.055f,.138f},0x192331,Rubber);
            g.box({0,.03f,0},{.064f,.004f,.084f},0xe8edeb);
            g.child(at({0,.033f,0})*rx(-pi/2)).text(two?"Y · 2":"I · 1",{},.018f,ink);
        }
        hook(g.child(at({0,0,.111f})*rx(pi/2)),0,false);
        for(int j=0;j<(two?2:1);j++){
            float x=two?(j-.5f)*.188f:0;
            g.path({{0,0,-.04f},{x,0,-.105f},{x,0,-.16f}},.007f,scarlet,Fiber);
            hook(g.child(at({x,0,-.246f})*rx(-pi/2)));
        }
        break;
    }
    case Tool::SteelHook: hook(g,state,true);break;
    case Tool::RescueClip:case Tool::Connector:hook(g,state,false);break;
    case Tool::AnchorSling:{
        for(float s:{-.014f,.014f})g.hoop({0,0,s},.041f,.151f,.011f,0xbbd8a1,Fiber);
        g.box({0,-.116f,0},{.08f,.028f,.048f},0x293d32);
        break;
    }
    case Tool::Mask:
        g.ell({},{.103f,.116f,.083f},0x212932,Rubber,18,12);
        g.ell({0,.028f,.039f},{.099f,.075f,.062f},0x5c8192,Window,20,10);
        g.hoop({0,.033f,.058f},.101f,.07f,.0095f,ink,Rubber);
        g.rod({0,-.043f,.068f},{0,-.043f,.118f},.039f,charcoal);
        for(float s:{-1.f,1.f}){
            V ax={s*.7f,-.27f,.67f},a={s*.064f,-.064f,.02f};
            g.rod(a,a+ax*.074f,.046f,0xe6e7dc,Paint,14);
            g.rod(a+ax*.043f,a+ax*.054f,.047f,0x99bd56);
            g.rod(a+ax*.074f,a+ax*.08f,.037f,0x848885);
        }
        g.child(at({0,.045f,-.06f})*rx(1.37f)).hoop({},.115f,.158f,.01f,charcoal,Rubber);
        break;
    case Tool::Winch:winch(g,state,variant!=0);break;
    case Tool::Talkie:
        g.box({},{.071f,.154f,.054f},charcoal,Rubber);
        g.box({0,.018f,.028f},{.059f,.033f,.004f},0xb1cfaa);
        g.text("CH  03",{0,.018f,.031f},.013f,ink);
        for(int j=0;j<5;j++)g.box({0,.046f+.005f*j,.028f},{.052f,.002f,.003f},0x11161d);
        for(int j=0;j<4;j++)for(int k=0;k<3;k++)g.box({(k-1)*.019f,-.016f-j*.014f,.029f},{.015f,.009f,.004f},j==0&&k==0?green:gunmetal);
        g.rod({-.02f,.06f,0},{-.02f,.30f,0},.007f,0x14202b);
        g.rod({.018f,.077f,0},{.018f,.098f,0},.012f,0x13181c);
        g.box({-.036f,.026f,0},{.009f,.036f,.032f},orange);
        break;
    case Tool::Drill:drill(g,state);break;
    case Tool::Ascender:
        g.box({-.033f,0,0},{.026f,.161f,.036f},gold,Metal);
        g.box({-.032f,-.014f,.001f},{.031f,.113f,.04f},0x1e292c,Rubber);
        g.box({0,.076f,0},{.083f,.043f,.035f},0xffbd22,Metal);
        g.box({0,-.082f,0},{.087f,.021f,.034f},gold,Metal);
        g.box({.03f,.043f,0},{.02f,.064f,.029f},0xe9a919,Metal);
        g.hoop({.018f,-.103f,0},.02f,.02f,.006f,gold);
        g.rod({.01f,.052f,-.021f},{.01f,.052f,.022f},.014f,gunmetal);
        g.rod({-.008f,.077f,.018f},{-.008f,.077f,.024f},.006f,charcoal);
        g.text("UP",{.019f,.077f,.0181f},.0095f,ink);break;
    case Tool::Arrest:case Tool::Descender:{
        bool d=item==Tool::Descender;
        g.box({},{.074f,.109f,.046f},d?charcoal:gunmetal,Metal);
        for(float y:{-.046f,.046f}){
            g.rod({0,y,-.021f},{0,y,.024f},.036f,d?charcoal:gunmetal,Metal,16);
            g.rod({0,y,.023f},{0,y,.034f},.012f,zinc,Metal,6);
        }
        g.box({0,0,.029f},{.061f,.037f,.009f},d?0x364249:steel,Metal);
        g.hoop({0,-.098f,0},.018f,.022f,.006f,d?charcoal:steel);
        if(d){
            auto handle=g.child(at({-.011f,.023f,.047f})*rz(state*1.27f));
            handle.box({0,-.059f,0},{.023f,.162f,.022f},0x131921);
            handle.box({0,-.114f,0},{.028f,.064f,.029f},gold);
        }
        break;
    }
    case Tool::Spanner:
        g.box({0,0,0},{.019f,.18f,.012f},steel,Metal);
        g.box({0,0,.006f},{.011f,.124f,.002f},0x758586,Metal);
        g.hoop({0,-.101f,0},.02f,.02f,.007f,zinc);
        g.path({{-.021f,.126f,0},{-.022f,.096f,0},{-.012f,.082f,0},{.012f,.082f,0},{.022f,.096f,0},{.021f,.126f,0}},.008f,zinc);
        break;
    case Tool::Bolt:
        g.rod({0,0,-.054f},{0,0,.026f},.012f,steel,Metal,14);
        g.rod({0,0,.024f},{0,0,.043f},.023f,chrome,Metal,6);
        for(int j=0;j<9;j++)g.rod({0,0,-.05f+.006f*j},{0,0,-.047f+.006f*j},.013f,gunmetal,Metal,10);
        break;
    case Tool::Box:
        g.box({0,-.021f,0},{.224f,.059f,.145f},0x993c32,Metal);
        for(float x:{-.108f,.108f})g.box({x,.027f,0},{.01f,.044f,.15f},0xb54b40);
        g.box({0,.02f,.071f},{.218f,.04f,.008f},0xb24542);
        g.box({0,.018f,0},{.203f,.017f,.132f},0x432d31,Rubber);
        {
            auto lid=g.child(at({0,.048f,-.07f})*rx(-state*1.60f));
            lid.box({0,0,.07f},{.231f,.024f,.15f},0xbf5142,Metal);
            lid.box({0,.002f,.143f},{.055f,.036f,.016f},steel,Metal);
            lid.child(at({0,.013f,.066f})*rx(-pi/2)).text("ИНСТРУМЕНТ",{},.017f,0xffdbac);
        }break;
    case Tool::Brake: g.rod({0,-.06f,0},{0,.06f,0},.014f,0xc0e550);break;
    default:break;
    }
}
void Gear::worker(Draw g,float tilt,bool prone){
    // Local origin is the casualty's attachment point. +Z is the front of the chest.
    g.t=g.t*rz(tilt);
    constexpr Color jacket=0x30475b, cloth=0x253649, skin=0xce9b78, web=0x91a69f;
    g.ell({0,-.139f,-.135f},{.192f,.32f,.137f},jacket,Rubber,18,14);
    g.ell({0,-.382f,-.147f},{.195f,.162f,.148f},cloth,Rubber,16,10);
    g.rod({0,.077f,-.148f},{0,.234f,-.106f},.071f,skin);
    auto h=g.child(at({0,.261f,-.105f})*rz(prone?.47f:.24f)*rx(prone?.05f:.19f)*ry(-.28f));
    h.ell({0,.022f,0},{.093f,.122f,.098f},skin,Paint,21,16);
    h.ell({0,-.035f,.023f},{.075f,.079f,.078f},skin,Paint,18,12);
    h.ell({0,.039f,-.021f},{.095f,.114f,.092f},0x412c25,Rubber,16,10);
    h.ell({0,-.012f,.094f},{.014f,.028f,.018f},0xc48e69,Paint,10,7);
    h.ell({0,-.052f,.096f},{.028f,.004f,.003f},0x7d4638,Paint,11,5);
    for(float s:{-1.f,1.f}){
        h.ell({.09f*s,0,0},{.015f,.033f,.021f},skin,Paint,10,6);
        V e={s*.036f,.011f,.089f};
        h.child(at(e)*rz(s*.13f)).ell({},{.021f,.0032f,.004f},0x4b3127,Paint,9,5);
        h.child(at(e+Y*.017f)*rz(-s*.12f)).ell({},{.023f,.005f,.006f},0x5d3923,Paint,9,5);
        V shoulder={s*.194f,.021f,-.133f},elbow={s*(prone?.32f:.233f),-.269f,-.12f},wrist={s*(prone?.49f:.247f),-.502f,-.012f};
        g.ball(shoulder,.086f,jacket);
        g.cone(shoulder,elbow,.083f,.062f,jacket,Paint,13);
        g.ball(elbow,.064f,cloth);
        g.cone(elbow,wrist,.067f,.047f,jacket,Paint,12);
        g.rod(mix(elbow,wrist,.71f),mix(elbow,wrist,.85f),.056f,0xacc7cb,Metal);
        glove(g.child(at(wrist+V{0,-.062f,.022f})*rx(-1.36f)*rz(s*1.12f)),s<0?0:1,.34f,.31f,true,false);
        V hip={s*.106f,-.391f,-.136f},knee={s*.144f,-.803f,-.067f},ankle={s*(prone?.248f:.161f),-1.189f,-.155f};
        g.cone(hip,knee,.108f,.078f,cloth,Paint,14);
        g.ball(knee,.082f,jacket);
        g.cone(knee,ankle,.079f,.059f,cloth,Paint,12);
        g.rod(mix(knee,ankle,.51f),mix(knee,ankle,.65f),.076f,0x8aacb6);
        g.rod(mix(hip,knee,.36f),mix(hip,knee,.5f),.104f,0x218092);
        g.ell(ankle+V{0,-.041f,.058f},{.076f,.084f,.144f},charcoal,Rubber);
        g.box(ankle+V{0,-.101f,.053f},{.14f,.041f,.25f},0x121921);
        g.beam({s*.14f,.111f,-.112f},{s*.145f,.017f,-.014f},.069f,.046f,web);
        g.beam({s*.145f,.022f,-.014f},{s*.099f,-.32f,-.023f},.046f,.024f,web);
        g.beam({s*.143f,.012f,0},{0,-.014f,.017f},.048f,.025f,web);
        g.hoop({s*.179f,-.278f,.002f},.044f,.054f,.008f,0x9956b5);
    }
    helmet(h.child(at({0,.069f,0})*ry(pi)),0);
    g.child(at({0,-.281f,-.124f})*rx(-pi/2)).hoop({},.204f,.151f,.034f,0x172125,Rubber);
    g.hoop({0,0,.032f},.052f,.046f,.01f,chrome);
}
}
