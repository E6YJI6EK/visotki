#include "driver.hpp"
#include "offscreen.hpp"
#include <filesystem>

using namespace height;
using namespace height::test;
int main(int argc,char** argv){
    const std::string mode=argc>1?argv[1]:"pc";
    const bool vr=mode=="xr";
    int width=argc>2?atoi(argv[2]):960;
    const int height=vr?width:width*9/16;
    std::string folder="BuildCache/screens/"+mode+"/";
    std::filesystem::create_directories(folder);
    Offscreen ctx(width,height);
    int serial=0;
    auto save=[&](const std::string& tag,Game& g){
        if(tag=="ppe"||tag=="traveller")return;
        if(mode=="es"&&tag!="start"&&tag!="review"&&tag!="menu")return;
        std::string file=folder+fmt("%02d_",serial++)+tag+".png";
        g.paint();
        auto& r=ctx.renderer;
        // The driver starts a fresh game every round. Do not retain the old static mesh.
        if(tag=="start")r.revision=-1;
        r.upload(g.yard,g.revision,g.actors,g.transparent,g.hud);
        r.render(g.s.head,vr?Fov{-1,1,-1,1}:Fov::desktop(float(width)/height),width,height);
        ctx.capture(file);
        std::cout<<file<<"\n";
    };
    for(int id=0;id<7;id++){
        Driver d(vr);d.onMark=save;
        if(id==0){d.tick();d.mark("menu");}
        switch(id){
            case 0:d.rescue();break;
            case 1:d.fire();break;
            case 2:d.tower();break;
            case 3:d.ropeAccess();break;
            case 4:d.ladder();break;
            case 5:d.scaffold();break;
            case 6:d.scaffold(true);break;
        }
    }
}
