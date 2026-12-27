#include "scene.hpp"

namespace height {
namespace {
constexpr float shadowSpan=52.f;
V projectShadow(V p){
    return {((p.x-.56f*p.y-6)/shadowSpan+.5f)*shadowSize,
            ((p.z-.39f*p.y+7)/shadowSpan+.5f)*shadowSize,p.y};
}
void wheel(Draw g,V p,float r){
    g.rod(p-X*.12f,p+X*.12f,r,0x1e272d,Rubber,24);
    for(int s:{1,-1}){
        V a=p+X*(.12f*s);
        g.rod(a,a+X*(.018f*s),.62f*r,0x879597,Metal,18);
        g.rod(a,a+X*(.04f*s),.28f*r,0x454d55,Metal,12);
    }
}
void forklift(Draw g){
    constexpr Color lemon=0xc4be39;
    g.box({0,.5f,0},{1.17f,.49f,2.38f},lemon,Metal);
    g.box({0,.85f,.69f},{1.14f,.54f,.98f},lemon,Metal);
    g.box({0,.805f,-.2f},{.93f,.18f,1},charcoal,Rubber);
    g.box({0,1.10f,.255f},{.63f,.55f,.13f},charcoal,Rubber);
    for(float s:{-1.f,1.f}){
        wheel(g,{s*.565f,.35f,-.79f},.35f); wheel(g,{s*.55f,.29f,.83f},.29f);
        g.box({s*.38f,1.36f,-1.23f},{.112f,2.6f,.13f},charcoal,Metal);
        g.box({s*.24f,1.36f,-1.24f},{.05f,2.6f,.075f},zinc,Metal);
        g.box({s*.32f,.11f,-1.83f},{.14f,.055f,1.2f},gunmetal,Metal);
        g.box({s*.32f,.42f,-1.36f},{.14f,.69f,.07f},gunmetal,Metal);
        g.beam({s*.54f,.86f,-.72f},{s*.54f,2.25f,-.50f},.061f,.081f,charcoal);
        g.beam({s*.54f,.86f,.86f},{s*.54f,2.25f,.76f},.07f,.098f,charcoal);
        g.rod({s*.53f,2.25f,-.54f},{s*.53f,2.25f,.78f},.043f,charcoal);
    }
    for(int j=0;j<=7;j++)g.box({0,2.25f,-.5f+j*.18f},{1.11f,.05f,.06f},gunmetal);
    for(float y:{.34f,.78f,2.61f})g.box({0,y,-1.23f},{.91f,.07f,.14f},charcoal);
    g.rod({0,2.29f,.6f},{0,2.43f,.6f},.071f,orange);
    g.text("27",{0,.88f,1.184f},.25f,ink);
    g.child(at({0,1.1f,-.53f})*rx(-.7f)).hoop({},.19f,.19f,.022f,charcoal);
}
void trailer(Draw g){
    g.box({0,2.38f,0},{2.5f,2.68f,10.3f},0xb0bec5,Metal);
    g.box({0,.88f,0},{2.38f,.34f,10.24f},0x253342,Metal);
    for(float s:{-1.f,1.f}){
        for(float z:{3.9f,2.87f,1.84f})wheel(g,{s*1.03f,.5f,z},.5f);
        g.box({s*1.26f,1.17f,0},{.03f,.075f,10.3f},0xc44c3f);
        for(int j=0;j<20;j++)g.box({s*1.257f,2.42f,-4.95f+j*.52f},{.032f,2.5f,.045f},0x7d919e);
        g.box({s*.76f,.42f,-3.16f},{.16f,.84f,.19f},ink);
        g.box({s*.6f,2.4f,5.17f},{.07f,2.52f,.04f},gunmetal);
    }
}
void factory(Draw g,float length,Color stripe,int mode){
    int n=int(length/4);
    constexpr Color grey=0x9aa9ae;
    g.box({0,7,-.31f},{length,14,.60f},mode?0xa4afb0:0xc2c5bd,Cement);
    g.box({0,2.32f,.009f},{length,4.64f,.026f},mode?0x536d7c:0x466f83,Cement);
    g.box({0,13.8f,.14f},{length,.38f,.52f},zinc,Metal);
    g.box({0,10.2f,.02f},{length,.52f,.07f},stripe);
    g.box({0,.13f,.06f},{length,.26f,.17f},0x52636c,Cement);
    for(int j=0;j<n;j++){
        float x=-length*.5f+2+4*j;
        g.box({x-1.99f,6.83f,.075f},{.28f,13.72f,.28f},grey,Cement);
        if(mode){
            for(int k=0;k<15;k++)g.box({x-1.73f+.24f*k,7.4f,.02f},{.043f,5.48f,.05f},0x879699,Metal);
        }
        for(float y:{11.41f,6.82f}){
            if(y<8 && mode)continue;
            g.box({x,y,.062f},{3.47f,1.34f,.096f},gunmetal,Metal);
            g.box({x,y,.121f},{3.27f,1.15f,.033f},0x365263,Window);
            for(float q:{-.83f,0.f,.83f})g.box({x+q,y,.151f},{.049f,1.18f,.035f},0x617584,Metal);
            g.box({x,y-.69f,.18f},{3.53f,.07f,.30f},zinc,Metal);
        }
        if((j+mode)%4==2){
            g.box({x,2.29f,.093f},{3.53f,4.56f,.2f},0x354858,Metal);
            for(int h=0;h<26;h++)g.box({x, .11f+h*.165f,.204f},{3.25f,.153f,.059f},0x74858c,Metal);
            g.box({x,4.6f,.216f},{3.72f,.32f,.38f},gunmetal);
            g.text(fmt("%02d",j+1),{x,5.095f,.27f},.46f,0xe3e8e4);
        }
    }
}
void barrel(Draw g,V p){
    g.rod(p,p+Y*.88f,.30f,0x65727a,Metal,24);
    g.rod(p+Y*.31f,p+Y*.55f,.302f,0xcd9e35,Metal,24,false);
    for(float s:{0.f,.28f,.585f,.87f})g.rod(p+Y*s,p+Y*(s+.026f),.314f,gunmetal,Metal,24);
    g.rod(p+Y*.87f+X*.15f,p+Y*.92f+X*.15f,.052f,charcoal);
}
void container(Draw g) {
    constexpr Color red=0x9f3940;
    g.box({0,1.33f,0},{6.05f,2.6f,2.42f},red,Metal);
    for(float s:{-1.f,1.f}){
        for(int j=0;j<37;j++)g.box({-2.87f+j*.16f,1.33f,s*1.219f},{.081f,2.46f,.09f},0xb04445,Metal);
        for(float y:{.065f,2.59f})g.box({0,y,s*1.22f},{6.16f,.125f,.13f},0x852d32,Metal);
        for(float z:{-.91f,-.32f,.32f,.91f})g.rod({s*3.07f,.08f,z},{s*3.07f,2.57f,z},.026f,steel);
    }
    g.text("R-047",{1.96f,1.97f,1.27f},.24f,0xddd4bf);
}
}

void Shadow::bake(const Batch& batch) {
    texels.assign(shadowSize*shadowSize,0);
    for(size_t j=0;j<batch.i.size();j+=3){
        const auto& v=batch.v[batch.i[j]];
        if(v.kind>=Luminous&&v.kind<=Halo)continue;
        V a=projectShadow(v.p),b=projectShadow(batch.v[batch.i[j+1]].p),c=projectShadow(batch.v[batch.i[j+2]].p);
        V e=b-a,f=c-a;
        float area=e.x*f.y-e.y*f.x;if(fabsf(area)<1e-4f)continue;
        float scale=1.f/area;
        int left=std::max(0,int(std::min({a.x,b.x,c.x}))),right=std::min(shadowSize-1,int(std::max({a.x,b.x,c.x})));
        int low=std::max(0,int(std::min({a.y,b.y,c.y}))),high=std::min(shadowSize-1,int(std::max({a.y,b.y,c.y})));
        for(int y=low;y<=high;y++){
            float v0=y+.5f-a.y;
            for(int x=left;x<=right;x++){
                float h=x+.5f-a.x;
                float s=(h*f.y-v0*f.x)*scale,t=(v0*e.x-h*e.y)*scale;
                if(s<0||t<0||s+t>1.f)continue;
                int value=int((a.z+e.z*s+f.z*t)*2048);
                uint16_t& dst=texels[x+y*shadowSize];if(value>dst)dst=(uint16_t)std::min(65535,value);
            }
        }
    }
}

void makeBench(Draw g){
    for(int k=-1;k<=1;k++)g.box({0,.876f,.235f*k},{2.38f,.048f,.232f},0xf3cb85,Timber,.31f*k);
    for(float x:{-.86f,.86f}){
        for(float z:{-.31f,.31f}){
            g.beam({x,0,z},{x,.86f,z*.48f},.055f,.075f,0xc8b652,Timber);
            g.box({x,.035f,z},{.07f,.07f,.09f},0x474835);
        }
        g.box({x,.82f,0},{.095f,.072f,.66f},0xe4c274,Timber);
        g.box({x,.33f,0},{.053f,.07f,.53f},0xc8b364,Timber);
        g.beam({x,.29f,0},{x*.32f,.84f,0},.034f,.055f,0xc8b652,Timber);
    }
    g.box({0,.28f,0},{1.82f,.064f,.078f},0xd2b660,Timber);
}
void makeAC(Draw g){
    g.box({0,0,0},{1.17f,.74f,.51f},0xb9c4c6,Metal);
    g.box({0,.38f,0},{1.19f,.045f,.54f},0xe1e7e5,Metal);
    g.rod({-.19f,0,.257f},{-.19f,0,.278f},.319f,0x263444,Metal,32);
    for(int j=0;j<5;j++)g.child(at({-.19f,0,.29f})*rz(j*tau/5)).ell({0,.15f,0},{.072f,.154f,.012f},0x576370,Metal,10,5);
    for(int j=0;j<22;j++)g.box({-.19f,-.317f+.03f*j,.312f},{.67f,.009f,.019f},zinc);
    for(float x:{-.5f,-.37f,-.19f,-.01f,.12f})g.box({x,0,.322f},{.013f,.657f,.014f},zinc);
    g.box({.354f,0,.264f},{.38f,.67f,.021f},0xcdd4da,Metal);
    g.text("ARCTIC",{.355f,.122f,.282f},.069f,0x286584);
    g.text("AC   480",{.355f,.044f,.282f},.032f,gunmetal);
    for(float x:{-.41f,.41f}){
        g.box({x,-.416f,0},{.08f,.062f,.68f},zinc);
        g.beam({x,-.43f,.23f},{x,-.78f,-.33f},.048f,.051f,steel);
    }
}
void shadowSpot(Draw g,V p,float w,float h,float alpha){
    g.faded(alpha).child(at(p)*rx(-pi/2)).rect({},w,h,0x091626,Halo);
}

void makeScaffold(Draw g){
    Rng rng{4123};
    // Three 2.4 m lifts. The open face at z=0 is the ladder and evacuation bay.
    for(int j=0;j<=6;j++){
        float z=-2.38f*j;
        for(float x:{-.68f,.68f}){
            g.box({x,.035f,z},{.25f,.07f,.25f},0xb68e55,Timber);
            g.box({x,.085f,z},{.19f,.03f,.19f},blue);
            g.rod({x,.09f,z},{x,8.52f,z},.038f,blue,Metal,10);
            for(float y:{2.32f,4.72f,7.12f,8.28f}){
                g.rod({x,y-.054f,z},{x,y+.054f,z},.054f,cobalt,Metal,9);
                g.box({x+.05f,y,z},{.034f,.048f,.085f},0xa83d38,Metal);
            }
            if(j==6)continue;
            for(float y:{2.23f,4.63f,7.03f,7.78f,8.32f})
                g.rod({x,y,z},{x,y,z-2.38f},.029f,blue,Metal,8,false);
            if(x>0)for(float y:{2.94f,3.54f,5.34f,5.94f})
                g.rod({x,y,z},{x,y,z-2.38f},.024f,blue,Metal,8,false);
            for(int m=0;m<3;m++){
                float h=m*2.4f;
                g.rod({x,h+.15f,z},{x,h+2.25f,z-2.38f},.019f,blue,Metal,7,false);
                if((j+m)%2==1)g.rod({x,h+2.25f,z},{x,h+.15f,z-2.38f},.019f,blue,Metal,7,false);
            }
        }
        for(int m=1;m<=3;m++){
            float y=2.40f*m;
            g.rod({-.68f,y-.168f,z},{.68f,y-.168f,z},.042f,blue);
            if(j==6)continue;
            for(int k=0;k<11;k++){
                float f=z-(k+.5f)*2.38f/11;
                g.box({0,y-.034f,f},{1.25f,.066f,.211f},shade((k+j)%4==0?0xc68844:0xe6a45e,rng.range(.83f,1.08f)),Timber,rng.get());
                if(m==3)for(float x:{-.51f,.51f})
                    g.rod({x,y-.002f,f},{x,y+.001f,f},.007f,0x775538,Metal,6);
            }
            for(float x:{-.52f,.52f})g.box({x,y-.102f,z-1.19f},{.12f,.081f,2.38f},0x97552e,Timber);
        }
    }
    for(float x:{-.39f,.39f}){
        g.rod({x,0,.12f},{x,8.65f,.12f},.036f,blue,Metal,12);
        for(float y:{.2f,2.3f,4.7f,7.1f,8.26f})g.rod({x,y,.12f},{x>0?.68f:-.68f,y,0},.026f,blue);
    }
    for(int i=1;i<=24;i++)g.rod({-.39f,i*.30f,.12f},{.39f,i*.30f,.12f},.026f,blue,Metal,12);
    g.rod({-.39f,8.63f,.12f},{-.67f,8.52f,0},.028f,blue);
    g.box({.49f,8.87f,.1f},{.106f,1.32f,.107f},0x284384,Metal);
    g.box({.166f,9.49f,.165f},{.76f,.114f,.15f},0x254588,Metal);
    g.beam({.49f,9.01f,.11f},{.14f,9.45f,.13f},.074f,.079f,blue);
    g.box({0,9.46f,.185f},{.125f,.125f,.19f},zinc,Metal);
    g.rod({0,9.45f,.19f},{0,9.35f,.239f},.023f,steel);
    g.hoop(hookPoint,.053f,.06f,.013f,steel);
    g.rod({-.68f,8.29f,-14.28f},{.68f,8.29f,-14.28f},.03f,blue);
    for(float x:{-.67f,.67f})g.rod({x,8.52f,0},{x,8.52f,-14.3f},.009f,0x616d77,Fiber,8);
}

void makeMast(Draw g){
    for(int j=0;j<12;j++){
        float y=j*1.16f;
        for(float x:{-.64f,.64f}){
            for(float z:{0.f,-1.28f}){
                g.box({x,y+.58f,z},{.072f,1.17f,.072f},0xe7eeed,Metal);
                if(j%2==0){
                    g.box({x,y+.05f,z},{.106f,.18f,.094f},steel,Metal);
                    if(z==0)for(float s:{0.f,.094f})g.rod({x,y+s,.047f},{x,y+s,.06f},.014f,gunmetal,Metal,6);
                }
                if(j==0){g.box({x,.049f,z},{.30f,.095f,.30f},0xbac7c8,Metal);}
            }
            g.box({x,y+1.16f,-.64f},{.062f,.068f,1.28f},zinc,Metal);
            g.beam({x,y,0},{x,y+1.16f,-1.28f},.046f,.059f,0xc0d3d9);
            g.beam({x,y,-1.28f},{x,y+1.16f,0},.046f,.059f,0xc0d3d9);
        }
        for(float z:{0.f,-1.28f}){
            g.box({0,y+1.16f,z},{1.28f,.071f,.072f},0xe9f0f3,Metal);
            g.beam({-.64f,y,z},{.64f,y+1.16f,z},.052f,.052f,zinc);
            g.beam({.64f,y,z-.045f},{-.64f,y+1.16f,z-.045f},.048f,.05f,steel);
        }
    }
    for(float x:{-.27f,.27f})g.rod({x,13.8f,-.5f},{x,15.59f,-.5f},.032f,gunmetal);
    g.box({0,15.55f,-.5f},{.88f,.1f,.12f},gunmetal);
    g.ball({0,15.72f,-.5f},.088f,0xfe4848,Luminous);
    g.rod({-.64f,8.16f,.012f},{-.96f,8.16f,.22f},.063f,steel);
    g.rod({-.94f,7.59f,.22f},{-.94f,8.98f,.22f},.051f,gunmetal);
    Gear::dish(g.child(at({-.93f,8.49f,.31f})*ry(-.38f)*rx(-.29f)));
    g.box({-.48f,8.34f,.16f},{.47f,.115f,.093f},gunmetal,Metal);
    g.box({-.31f,8.34f,.214f},{.18f,.20f,.02f},zinc,Metal);
    g.hoop({-.31f,8.34f,.229f},.026f,.026f,.007f,0x233440);
    g.rod({-.31f,8.34f,.218f},{-.31f,8.34f,.227f},.02f,charcoal);
    g.child(at({.68f,6.32f,-.46f})*ry(1.84f)*rx(-.16f)).ell({},{.42f,.42f,.111f},white,Metal,20,10);
    g.rod({.64f,6.33f,-.45f},{1.02f,6.33f,-.48f},.045f,steel);
}
void Yard::build(Course stage){
    fixed.clear();walls.clear();Draw g{fixed};
    fixed.v.reserve(160000);fixed.i.reserve(340000);
    g.ell({7,1,-6},{91,91,91},white,Sky,48,20);
    g.box({11,-.15f,-6},{41,.3f,43},0x71777c,Cement);
    g.box({-.834f,.006f,-6},{.68f,.012f,35},0xbcb9ac,Cement);
    factory(g.offset({12,0,-24}),28,0x255c9e,1);
    factory(g.child(at({-1.17f,0,-6})*ry(pi/2)),36,0x95313b,0);
    factory(g.child(at({25.9f,0,-6})*ry(-pi/2)),36,0x255c9e,1);
    factory(g.child(at({12,0,11.93f})*ry(pi)),28,0x9a3946,0);
    auto wall=[&](V p,V s){walls.push_back({p,s});};
    for(float x:{1.86f,7.6f,19.5f}){
        g.box({x,4.69f,-23.76f},{.26f,9.4f,.28f},0x65727a,Cement);
    }
    // Continuous areas for access exercises, in front of the corrugated facade.
    g.box({5,4.5f,-23.68f},{4.85f,9,.35f},0x536e80,Cement);
    g.box({13,2.79f,-23.78f},{5.97f,5.58f,.24f},0x667f8b,Cement);
    makeAC(g.offset({4.98f,6.88f,-23.17f}));
    for(float x:{4.76f,5.24f})g.hoop({x,8.35f,-23.28f},.064f,.075f,.018f,steel);
    g.box({5,8.48f,-23.38f},{1.55f,.13f,.61f},0xaab7be,Metal);
    if(stage==Access){
        for(V v:{ropeTopA,ropeTopB})g.rod(v,v.withY(.08f),.011f,0x849da4,Fiber,10);
    }
    makeMast(g.offset(mast));wall({12,6.8f,-6.63f},{1.38f,13.6f,1.31f});
    makeScaffold(g);
    for(int j=0;j<=6;j++)for(float s:{-1.f,1.f})wall({s*.68f,3.6f,-2.38f*j},{.085f,7.2f,.085f});
    if(stage==Rescue||stage==Fire){
        for(float z:{-.874f,-1.84f}){
            V p={-.396f,top+.386f,z};
            g.box(p,{.47f,.77f,.87f},0xa14346,Metal);
            g.box(p+Y*.4f,{.493f,.065f,.895f},0xba5554,Metal);
            for(float s:{-.32f,.32f}){
                g.box(p+V{.242f,.348f,s},{.034f,.11f,.083f},steel,Metal);
                g.box(p+V{.244f,.347f,s},{.035f,.055f,.054f},charcoal);
            }
            for(float d:{-.47f,.47f})g.child(at(p+Y*.433f)*ry(d)).box({},{.025f,.012f,.75f},0x903535,Metal);
            wall(p,{.47f,.8f,.87f});
        }
    }
    if(stage>=Tower){
        V station=stage==Tower?V{12,0,-3.35f}:(stage==Climb?V{2.6f,0,2.92f}:stage==Ladder?V{13,0,-18.54f}:V{5,0,-20.56f});
        for(int i=0;i<2;i++){
            V p=station+X*((i-.5f)*2.96f);
            makeBench(g.offset(p));wall(p+Y*.45f,{2.38f,.9f,.71f});
        }
    }
    if(stage==Tower)g.box({12,.007f,-5.84f},{2.85f,.014f,2.48f},0xb1b342,Cement);
    if(stage==Climb){
        g.box({0,7.62f,.095f},{.132f,.236f,.139f},steel,Metal);
        g.rod({0,7.58f,.203f},{0,7.58f,.11f},.03f,gunmetal);
        g.hoop({0,7.58f,.2f},.041f,.052f,.008f,signal);
    }
    if(stage==Ladder){
        V p={13,3.98f,-23.64f};
        for(float s:{-.7854f,.7854f})g.child(at(p)*rz(s)).box({},{.071f,.41f,.012f},0xffda28);
        g.rod({13,4.52f,-23.66f},{13,4.52f,-23.54f},.026f,steel);
        g.hoop({13,4.52f,-23.52f},.05f,.06f,.012f,steel);
        g.box({12.40f,3.36f,-23.37f},{.63f,.061f,.54f},0x94613c,Timber);
        for(float x:{12.20f,12.58f})g.beam({x,3.04f,-23.635f},{x,3.34f,-23.18f},.055f,.06f,steel);
        g.box({13,.017f,-22.82f},{.92f,.014f,.46f},0xc5bd5e);
        g.box({13.49f,1.19f,-23.6f},{.243f,.44f,.13f},0xc9d2d3,Metal);
        g.text("ПУСК",{13.49f,1.31f,-23.52f},.053f,ink);
    }
    forklift(g.child(at({18.76f,0,-19.98f})*ry(-.8f)));wall({18.76f,1,-19.98f},{2.5f,2,2.7f});
    trailer(g.child(at({23.26f,0,-9.6f})*ry(.1f)));wall({23.26f,1.9f,-9.6f},{2.7f,3.8f,10.48f});
    trailer(g.child(at({16.2f,0,8.03f})*ry(-1.6f)));wall({16.2f,1.95f,8.03f},{10.4f,3.9f,2.8f});
    container(g.offset({5.95f,0,9.15f}));wall({5.95f,1.4f,9.15f},{6.14f,2.79f,2.67f});
    for(V p:{V{1.58f,0,-8},V{1.5f,0,-9},V{4,0,7},V{22,0,3.2f},V{15,0,-10}}){
        barrel(g,p);wall(p+Y*.44f,{.60f,.89f,.60f});
    }
    for(int j=0;j<9;j++)for(int k=0;k<4;k++){
        V p={19.3f+.37f*j,.22f+.355f*k,5.5f};
        g.rod(p,p-Z*4,.171f,steel,Metal,10,false);
        g.rod(p-Z*4,p-Z*4.01f,.138f,0x192b35,Metal,10);
    }
    wall({20.77f,.82f,3.56f},{3.59f,1.58f,4.25f});
    for(float i:{2.50f,16.9f})for(int j=0;j<14;j++)
        g.box({i,.008f,-16.f+j*1.57f},{.072f,.013f,1.05f},0xd0bb83);
    shadow.bake(fixed);
}
V Yard::move(V feet,V step,float radius)const {
    V pos=feet;
    for(int axis:{0,1}){
        V next=pos+(axis?Z*step.z:X*step.x);
        next.x=clamp(next.x,-.82f+radius,25.39f-radius);
        next.z=clamp(next.z,-23.49f+radius,11.33f-radius);
        bool hit=false;
        for(auto& c:walls){
            V d=next-c.p;
            if(d.y>c.s.y*.5f||d.y+1.55f < -c.s.y*.5f)continue;
            if(fabsf(d.x)<c.s.x*.5f+radius && fabsf(d.z)<c.s.z*.5f+radius){
                V prev=pos-c.p;
                if((axis?fabsf(d.z)<=fabsf(prev.z):fabsf(d.x)<=fabsf(prev.x))){hit=true;break;}
            }
        }
        if(!hit)pos=next;
    }
    return pos;
}
bool Yard::clear(V a,V b)const{
    int steps=1+int(dist(a,b)/.09f);
    V p=a;
    for(int i=0;i<steps;i++){
        V next=move(p,(b-a)/float(steps));
        if(flatDist(next,mix(a,b,(i+1.f)/steps))>.045f)return false;
        p=next;
    }
    return true;
}
}
