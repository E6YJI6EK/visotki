#pragma once
#include "services.hpp"
#include <memory>

namespace height {
struct XRState;
struct XRHost {
    std::unique_ptr<XRState> state;
    XRHost();
    ~XRHost();
    XRHost(const XRHost&)=delete;
    XRHost& operator=(const XRHost&)=delete;
    bool init(void* vm=nullptr,void* activity=nullptr,void* config=nullptr);
    bool poll(Game& game);
    bool running()const;
    bool frame(Game& game,Renderer& renderer,Services& services);
};
}

