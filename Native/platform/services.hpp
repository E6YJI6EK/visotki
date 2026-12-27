#pragma once
#include "../core/training.hpp"
#include "render.hpp"
#include <atomic>
#include <filesystem>

namespace height {
// Only the audio thread touches positions. Decoded PCM is immutable while a stream is open.
class Audio {
    struct Voice { const std::vector<int16_t>* sound=nullptr; size_t frame=0; float gain=0; };
    static constexpr unsigned capacity=64;
    std::array<std::vector<int16_t>,SoundCount> clips;
    std::array<Voice,12> voices{};
    std::array<Cue,capacity> queue{};
    std::atomic<unsigned> first{0},last{0};
    std::atomic<bool> muted{false},suspended{false};
    int revision=-1;
    void submit(Cue c);
public:
    bool load(FileLoader read);
    void process(const Game& game);
    void mix(int16_t* output,size_t frames);
    void silence(bool value){suspended.store(value);}
};
struct Services {
    Audio audio;
    std::filesystem::path folder;
    int report=0;
    bool guide=true,sound=true;
    void init(Game& game,const std::string& path);
    void process(Game& game);
};
}

