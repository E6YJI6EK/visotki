#include "driver.hpp"
using namespace height;
using namespace height::test;
int main(int argc,char** argv){
    int fail=0;
    for(bool vr:{false,true})for(int level=0;level<9;level++){
        if(argc>1&&std::atoi(argv[1])!=level+1)continue;
        if(argc>2&&std::atoi(argv[2])!=int(vr))continue;
        try{
            Driver d(vr);
            if(level==0)d.rescue();
            else if(level==1)d.fire();
            else if(level==2)d.tower();
            else if(level==3)d.ropeAccess();
            else if(level==4)d.ladder();
            else if(level==5)d.scaffold();
            else if(level==6)d.scaffold(true);
            else if(level==7)d.scaffold(false,true);
            else if(level==8)d.scaffold(true,false,true);
        }catch(std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";++fail;}
    }
    return fail?1:0;
}
