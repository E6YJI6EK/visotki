#include "services.hpp"
#include <fstream>
#include <cstring>
#include <chrono>
#include <ctime>

namespace height {
bool Audio::load(FileLoader read){
    bool ready=true;
    for(int id=0;id<SoundCount;id++){
        auto file=read(audioFile(Sound(id)));
        if(file.size()<44||memcmp(file.data(),"RIFF",4)||memcmp(file.data()+8,"WAVE",4)||
            memcmp(file.data()+36,"data",4)||file[20]!=1||file[22]!=1||file[34]!=16){
            VT_LOG("Unexpected audio resource %s",audioFile(Sound(id)));ready=false;continue;
        }
        // Our supplied voice and effects clips are 24 kHz mono. Interpolate once at load.
        size_t n=(file.size()-44)/2;
        uint32_t rate;memcpy(&rate,file.data()+24,4);
        if(rate!=24000||!n){ready=false;continue;}
        auto& dst=clips[id];dst.resize(2*n);
        for(size_t j=0;j<n;j++)memcpy(&dst[j*2],&file[44+j*2],2);
        for(size_t j=0;j<n;j++)dst[j*2+1]=int16_t((dst[j*2]+dst[std::min(j+1,n-1)*2])/2);
    }
    return ready;
}
void Audio::submit(Cue c){
    unsigned end=last.load(std::memory_order_relaxed),next=(end+1)%capacity;
    if(next==first.load(std::memory_order_acquire))return;
    queue[end]=c;last.store(next,std::memory_order_release);
}
void Audio::process(const Game& game){
    muted.store(!game.sound);
    if(revision!=game.revision){submit({SoundCount,0});revision=game.revision;}
    for(Cue c:game.cues)submit(c);
}
void Audio::mix(int16_t* out,size_t frames){
    std::fill_n(out,frames,int16_t(0));
    if(suspended.load())return;
    unsigned start=first.load(std::memory_order_relaxed);
    while(start!=last.load(std::memory_order_acquire)){
        auto c=queue[start];
        if(c.id==SoundCount)voices={};
        else {
            // Voice prompts share channel zero to keep simultaneous instructions intelligible.
            size_t index=0;
            if(c.id>=snd_snap){
                index=1;
                for(size_t j=1;j<voices.size();j++){
                    if(!voices[j].sound){index=j;break;}
                    if(voices[j].frame>voices[index].frame)index=j;
                }
            }
            voices[index]={&clips[c.id],0,c.gain};
        }
        start=(start+1)%capacity;
    }
    first.store(start,std::memory_order_release);
    if(muted.load()){voices={};return;}
    for(auto& channel:voices)if(channel.sound){
        const auto& src=*channel.sound;
        const size_t n=std::min(frames,src.size()-channel.frame);
        for(size_t j=0;j<n;j++){
            int v=out[j]+int(channel.gain*src[channel.frame++]);
            out[j]=int16_t(clamp(v,-32768,32767));
        }
        if(channel.frame==src.size())channel={};
    }
}
void Services::init(Game& g,const std::string& path){
    if(path.empty())return;
    folder=path;
    std::ifstream f(folder/"profile.txt");
    int a=1,b=1;
    if(f>>a>>b){
        guide=g.guide=a!=0;sound=g.sound=b!=0;
        for(int& score:g.best){int v=0;if(f>>v)score=clamp(v,0,100);}
    }
}
void Services::process(Game& game){
    audio.process(game);
    if(folder.empty()||(game.reportId==report&&guide==game.guide&&sound==game.sound))return;
    std::error_code ec;
    std::filesystem::create_directories(folder/"attempts",ec);
    guide=game.guide;sound=game.sound;
    std::ofstream f(folder/"profile.new");
    f<<guide<<' '<<sound<<'\n';
    for(int score:game.best)f<<score<<' ';
    f<<'\n';f.close();
    if(f)std::filesystem::rename(folder/"profile.new",folder/"profile.txt",ec);
    if(!f||ec)VT_LOG("Profile save failed, folder: %s",folder.c_str());
    if(report==game.reportId)return;
    report=game.reportId;
    auto now=std::chrono::system_clock::now();
    auto sec=std::chrono::system_clock::to_time_t(now);
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()%1000;
    char date[32]{};
    std::tm local{};
    localtime_r(&sec,&local);
    strftime(date,sizeof(date),"%Y-%m-%d_%H-%M-%S",&local);
    auto name=folder/"attempts"/fmt("%s-%03d_%02d.csv",date,int(ms),int(game.s.course)+1);
    std::ofstream out(name);
    out<<"\xEF\xBB\xBF"<<game.latestReport;out.close();
    if(out)VT_LOG("Saved result: %s",name.c_str());
    else VT_LOG("Failed to save: %s",name.c_str());
}
}

