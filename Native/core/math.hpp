#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <cstdio>

namespace height {
constexpr float pi = 3.14159265358979f, tau = pi*2, deg = pi/180;
template<class T> inline T clamp(T a, T lo, T hi){return std::min(hi,std::max(a,lo));}
inline float sat(float a){return clamp(a,0.f,1.f);}
inline float sq(float a){return a*a;}
inline float approach(float a,float b,float amount){return a+clamp(b-a,-amount,amount);}
inline float ease(float t){t=sat(t);return t*t*(3-2*t);}
struct V {
    float x=0,y=0,z=0;
    constexpr V()=default;
    constexpr V(float a,float b,float c):x(a),y(b),z(c){}
    V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
    V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
    V operator-()const{return {-x,-y,-z};}
    V operator*(float t)const{return {x*t,y*t,z*t};}
    V operator/(float t)const{return *this*(1.f/t);}
    V& operator+=(V v){return *this=*this+v;}
    V& operator-=(V v){return *this=*this-v;}
    V xz()const{return {x,0,z};}
    V withY(float a)const{return {x,a,z};}
    float len2()const{return x*x+y*y+z*z;}
    float len()const{return std::sqrt(len2());}
    V unit()const{return len2()<1e-12f?V{}:*this/len();}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1},zero{};
inline V operator*(float a,V v){return v*a;}
inline V mul(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline float dist(V a,V b){return (a-b).len();}
inline float flatDist(V a,V b){return (a-b).xz().len();}
inline V closest(V p,V a,V b){return mix(a,b,sat(dot(p-a,b-a)/std::max(1e-8f,(b-a).len2())));}
struct Pose {
    V p{}, r=X, u=Y, b=Z;
    V rot(V a)const{return r*a.x+u*a.y+b*a.z;}
    V pt(V a)const{return p+rot(a);}
    V invRot(V a)const{return {dot(a,r),dot(a,u),dot(a,b)};}
    V local(V a)const{return invRot(a-p);}
    Pose operator*(const Pose& o)const{return {pt(o.p),rot(o.r),rot(o.u),rot(o.b)};}
    Pose at(V v)const{return {pt(v),r,u,b};}
    Pose moved(V v)const{return {v,r,u,b};}
    V forward()const{return -b;}
};
inline Pose at(V p){return {p};}
inline Pose rx(float a){float c=cosf(a),s=sinf(a);return {{},X,{0,c,s},{0,-s,c}};}
inline Pose ry(float a){float c=cosf(a),s=sinf(a);return {{},{c,0,-s},Y,{s,0,c}};}
inline Pose rz(float a){float c=cosf(a),s=sinf(a);return {{},{c,s,0},{-s,c,0},Z};}
inline Pose aim(V origin,V dir,V up=Y){
    V b=-dir.unit();
    if(b.len2()<.5f)return at(origin);
    if(fabsf(dot(b,up))>.998f)up=X;
    V right=cross(up,b).unit();
    return {origin,right,cross(b,right),b};
}
inline Pose along(V a,V b){
    V axis=(b-a).unit(), side=cross(axis,fabsf(axis.z)<.95f?Z:X).unit();
    return {mix(a,b,.5f),side,axis,cross(side,axis)};
}
inline Pose quaternion(V p,float x,float y,float z,float w){
    return {p,{1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w)},
              {2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w)},
              {2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y)}};
}
struct Rng {
    uint32_t state;
    float get(){state=state*1664525u+1013904223u;return (state>>8)*(1.f/16777216.f);}
    float range(float a,float b){return a+(b-a)*get();}
};
template<typename ...A> std::string fmt(const char* f,A... a){
    char buf[640];std::snprintf(buf,sizeof(buf),f,a...);return buf;
}
inline std::string clockText(float s){int t=std::max(0,int(s));return fmt("%02d:%02d",t/60,t%60);}
}
