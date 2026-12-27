#pragma once
#include "math.hpp"
#include <initializer_list>
#include <string_view>

namespace height {
using Color=uint32_t; // RRGGBB, alpha is independent
enum Surface : int { Paint, Cement, Timber, Metal, Carbon, Fiber, Window, Luminous, Sky, Flat, Letter, Halo, Rubber };
constexpr Color blue=0x203e84, cobalt=0x284f9c, ink=0x12223a, charcoal=0x202830,
      steel=0xa8b5bd, zinc=0xd4e1e6, chrome=0xe6edf2, gunmetal=0x495969,
      orange=0xff842d, signal=0xe81333, scarlet=0xff2342, gold=0xffce36,
      focus=0xffef1f, aqua=0x65e5ff, green=0x87f277, white=0xf5fbff;
inline Color shade(Color c,float k){
    auto d=[&](int i){return (uint32_t)clamp(int(((c>>i)&255)*k),0,255)<<i;};
    return d(16)|d(8)|d(0);
}
inline uint32_t rgba(Color c,float a=1.f){
    return ((c&255)<<16)|(c&0xff00)|((c>>16)&255)|(uint32_t(sat(a)*255+.5f)<<24);
}
struct Vertex { V p,n; uint32_t color; float u,v,kind; };
static_assert(sizeof(Vertex)==40,"Vertex ABI");
struct Batch {
    std::vector<Vertex> v;
    std::vector<uint32_t> i;
    void clear(){v.clear();i.clear();}
    void tri(unsigned a,unsigned b,unsigned c){i.push_back(a);i.push_back(b);i.push_back(c);}
    void four(unsigned a,unsigned b,unsigned c,unsigned d){tri(a,b,c);tri(a,c,d);}
};
struct Glyph {uint32_t cp; int x,y,w,h,dx,dy; float advance;};
inline const Glyph& glyph(uint32_t c){
    static constexpr Glyph table[]={
#include "glyphs.inc"
    };
    if(c>=32&&c<=126)return table[c-32];
    if(c>=1040&&c<=1103)return table[c-1040+95];
    for(size_t j=159;j<sizeof(table)/sizeof(Glyph);++j)if(table[j].cp==c)return table[j];
    return table['?'-32];
}
inline uint32_t nextChar(std::string_view s,size_t& j){
    unsigned char c=s[j++];if(c<128)return c;
    int n=c<224?1:(c<240?2:3);
    uint32_t cp=c&(0x3f>>n);
    while(n-->0 && j<s.size())cp=(cp<<6)|(s[j++]&63);
    return cp;
}
inline float measure(std::string_view s,float size){
    float w=0;
    for(size_t j=0;j<s.size();)w+=glyph(nextChar(s,j)).advance;
    return w*size/58;
}

struct Draw {
    Batch& mesh;
    Pose t{};
    float opacity=1;
    Color highlight=0;
    Draw child(Pose local)const{return {mesh,t*local,opacity,highlight};}
    Draw offset(V p)const{return child(at(p));}
    Draw faded(float k)const{return {mesh,t,k*opacity,highlight};}
    Draw shine(Color c)const{return {mesh,t,opacity,c};}
    unsigned add(V p,V n,Color c,float u,float v,int kind){
        unsigned index=unsigned(mesh.v.size());
        mesh.v.push_back({t.pt(p),t.rot(n),rgba(highlight?highlight:c,opacity),u,v,float(highlight?Luminous:kind)});
        return index;
    }
    void panel(V a,V b,V c,V d,Color col,int type,float u0=0,float v0=0,float u1=1,float v1=1){
        V n=cross(b-a,d-a).unit();
        unsigned j=add(a,n,col,u0,v0,type); add(b,n,col,u1,v0,type);
        add(c,n,col,u1,v1,type);add(d,n,col,u0,v1,type);
        mesh.four(j,j+1,j+2,j+3);
    }
    void rect(V p,float w,float h,Color c,int type=Flat){
        V a=X*(w*.5f),b=Y*(h*.5f);
        panel(p-a+b,p+a+b,p+a-b,p-a-b,c,type);
    }
    void box(V p,V s,Color c,int type=Paint,float uv=0.f){
        V x=X*(s.x*.5f),y=Y*(s.y*.5f),z=Z*(s.z*.5f);
        auto face=[&](V k,V a,V b,float offset){
            float w=2*a.len(),h=2*b.len();
            float rr=(type==Timber?.82f:1.f);
            if(type==Timber&&h>w) {V tmp=b;b=-a;a=tmp;std::swap(w,h);}
            panel(k-a-b,k+a-b,k+a+b,k-a+b,c,type,uv+offset,uv,uv+offset+w*rr,uv+h);
        };
        face(p+z,x,y,0);face(p-z,-x,y,.26f);
        face(p+x,-z,y,.18f);face(p-x,z,y,.45f);
        face(p+y,x,-z,.55f);face(p-y,x,z,.88f);
    }
    void beam(V a,V b,float w,float d,Color c,int k=Metal){
        if((a-b).len2()<1e-10f)return;
        child(along(a,b)).box({}, {w,(a-b).len(),d},c,k);
    }
    void cone(V a,V b,float r,float r2,Color c,int k=Metal,int sides=12,bool caps=true){
        const float h=dist(a,b);if(h<=1e-6f)return;
        Draw g=child(along(a,b));
        unsigned j=(unsigned)mesh.v.size();
        for(int i=0;i<=sides;i++){
            float u=float(i)/sides,angle=u*tau;V radial{cosf(angle),0,sinf(angle)};
            V normal=(radial+Y*((r-r2)/h)).unit();
            g.add(radial*r-Y*(h*.5f),normal,c,u,0,k);
            g.add(radial*r2+Y*(h*.5f),normal,c,u,h,k);
            if(i){unsigned n=j+2*i;mesh.four(n-2,n-1,n+1,n);}
        }
        if(!caps)return;
        for(int kside:{-1,1}){
            float rad=kside==1?r2:r;
            if(rad<=.00001f)continue;
            unsigned start=unsigned(mesh.v.size());
            for(int i=0;i<sides;i++){
                float angle=-kside*i*tau/sides;
                V q{cosf(angle),0,sinf(angle)};
                g.add(q*rad+Y*(kside*h*.5f),Y*float(kside),c,q.x*.1f,q.z*.1f,k);
                if(i>1)mesh.tri(start,start+i-1,start+i);
            }
        }
    }
    void rod(V a,V b,float radius,Color c,int k=Metal,int sides=10,bool cap=true){
        cone(a,b,radius,radius,c,k,sides,cap);
    }
    void ell(V p,V r,Color c,int k=Paint,int sides=14,int steps=9,float from=-pi*.5f,float to=pi*.5f){
        unsigned index=(unsigned)mesh.v.size();
        for(int y=0;y<=steps;y++){
            float v=float(y)/steps,angle=from+(to-from)*v;
            float h=sinf(angle),w=cosf(angle);
            for(int i=0;i<=sides;i++){
                float u=float(i)/sides,q=u*tau;
                V a{cosf(q)*w,h,sinf(q)*w};
                V n=V{a.x/r.x,a.y/r.y,a.z/r.z}.unit();
                unsigned j=add(p+mul(r,a),n,c,u,v,k);
                if(i&&y)mesh.four(j-sides-2,j-1,j,j-sides-1);
            }
        }
        (void)index;
    }
    void ball(V p,float r,Color c,int k=Paint,int n=9){ell(p,{r,r,r},c,k,n,std::max(4,n/2));}
    // Continuous tube with shared rings. Avoids seams when a tether changes direction.
    void tube(const V* points,int count,float rad,Color c,int k=Fiber,int sides=7,bool loop=false){
        if(count<2)return;
        V prev{};float len=0;
        for(int j=0;j<count+int(loop);++j){
            int a=j%count;
            V p=points[a], b=points[loop?(a+1)%count:std::min(count-1,a+1)];
            V l=points[loop?(a+count-1)%count:std::max(a-1,0)];
            V axis=((p-l).unit()+(b-p).unit()).unit();
            if(axis.len2()<.5f)axis=(b-l).unit();
            if(axis.len2()<.5f)axis=Y;
            V right=(prev-axis*dot(prev,axis)).unit();
            if(right.len2()<.5f)right=cross(axis,fabsf(axis.z)<.95f?Z:X).unit();
            prev=right;
            V back=cross(right,axis);
            if(j)len+=dist(p,l);
            for(int f=0;f<=sides;f++){
                float u=float(f)/sides;
                V n=right*cosf(tau*u)+back*sinf(tau*u);
                unsigned id=add(p+n*rad,n,c,u,len,k);
                if(f&&j)mesh.four(id-sides-2,id-1,id,id-sides-1);
            }
        }
    }
    void path(std::initializer_list<V> p,float r,Color c,int k=Metal,int n=9){
        tube(p.begin(),int(p.size()),r,c,k,n);
    }
    void cable(V a,V b,float sag,float radius,Color col,int kind=Fiber,int steps=12){
        V pts[33];steps=clamp(steps,2,32);
        for(int i=0;i<=steps;i++){
            float t0=float(i)/steps;
            pts[i]=mix(a,b,t0)-Y*(4*t0*(1-t0)*sag);
        }
        tube(pts,steps+1,radius,col,kind,8);
    }
    void hoop(V p,float w,float h,float rad,Color col,int kind=Metal,int steps=26){
        V pts[80];steps=clamp(steps,4,80);
        for(int i=0;i<steps;i++){
            float a=i*tau/steps;
            pts[i]=p+V{cosf(a)*w,sinf(a)*h,0};
        }
        tube(pts,steps,rad,col,kind,8,true);
    }
    // Text positions are the center of the cap height. Width and em size are world units.
    void text(std::string_view s,V p,float size,Color color,int align=0,float maxWidth=0){
        if(s.empty())return;
        float w=measure(s,size);
        if(maxWidth>0&&w>maxWidth){size*=maxWidth/w;w=maxWidth;}
        float ratio=size/58.f; p.x-=w*(align+1)*.5f;p.y-=size*.35f;
        for(size_t i=0;i<s.size();){
            const auto& g=glyph(nextChar(s,i));
            if(g.cp!=32){
                V top=p+V{ratio*g.dx,-ratio*g.dy,0};
                V dx=X*(ratio*g.w),dy=-Y*(ratio*g.h);
                panel(top,top+dx,top+dx+dy,top+dy,color,Letter,g.x/1536.f,g.y/1024.f,(g.x+g.w)/1536.f,(g.y+g.h)/1024.f);
            }
            p.x+=ratio*g.advance;
        }
    }
};
}
