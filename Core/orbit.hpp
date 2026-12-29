#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace saturn {
// One self-contained atomic word per voice; no UI access to mutable audio voices.
struct OrbitVoice { bool active=false,releasing=false; int note=0; float envelope=0,velocity=0,progress=0; };
inline unsigned orbitQuantize(float x,unsigned max){return unsigned(std::lround(std::max(0.f,std::min(1.f,x))*max));}
inline uint32_t packOrbitVoice(OrbitVoice v){if(!v.active)return 0;return 0x80000000u|(v.releasing?0x40000000u:0)|(uint32_t(v.note&127))|(orbitQuantize(v.envelope,255)<<7)|(orbitQuantize(v.progress,255)<<15)|(orbitQuantize(v.velocity,127)<<23);}
inline OrbitVoice unpackOrbitVoice(uint32_t word){OrbitVoice v;v.active=(word&0x80000000u)!=0;v.releasing=(word&0x40000000u)!=0;v.note=int(word&127);v.envelope=float((word>>7)&255)/255.f;v.progress=float((word>>15)&255)/255.f;v.velocity=float((word>>23)&127)/127.f;return v;}
inline float orbitProgress(float age,float motion,float duration){return std::pow(std::max(0.f,std::min(1.f,age*motion/std::max(.045f,duration))),2.f/3.f);}
// Shared UI-only motion law. Each satellite follows its actual voice, not a global decorative loop.
struct OrbitMotion {
    double rotation=0,angle=-.31; float pulse=0;
    std::array<double,16> satellite{};
    void advance(const std::array<OrbitVoice,16>& voices,float meter,double dt){
        dt=std::max(0.,std::min(.1,dt));float total=0,weightedNote=0;
        for(size_t i=0;i<voices.size();++i){auto v=voices[i];if(!v.active)continue;float weight=v.envelope*v.velocity;total+=weight;weightedNote+=v.note*weight;satellite[i]=std::fmod(satellite[i]+dt*(.42+.8*std::pow(2.,(v.note-60)/48.))* (0.25+0.75*weight),6.283185307179586);}
        float target=std::min(1.f,meter*3.f);if(total==0)target=0;
        pulse+=(target-pulse)*float(1-std::exp(-dt*(target>pulse?24.:9.)));
        if(total>0){double pitch=weightedNote/total;rotation=std::fmod(rotation+dt*(.45+.025*std::max(0.,pitch-36.))*(.35+pulse),6.283185307179586);double targetAngle=-.31+.16*std::tanh((pitch-60.)/24.);angle+=(targetAngle-angle)*(1-std::exp(-dt*5));}
        else angle+=(-.31-angle)*(1-std::exp(-dt*4));
    }
};
}
