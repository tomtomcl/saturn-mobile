#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace saturn::performance {
struct Settings {
    int strum=0,slop=0,harp=0;
    bool arp=false,fast=false,down=false,octave=false,pattern=false;
    uint16_t gates=0xffff, accents=0;
};
inline uint64_t pack(Settings s){
    return uint64_t(s.strum&127)|uint64_t(s.slop&127)<<7|uint64_t(s.harp&127)<<14|
        uint64_t(s.arp)<<21|uint64_t(s.fast)<<22|uint64_t(s.down)<<23|uint64_t(s.octave)<<24|
        uint64_t(s.pattern)<<25|uint64_t(s.gates^0xffff)<<26|uint64_t(s.accents)<<42;
}
inline Settings unpack(uint64_t w){
    Settings s;s.strum=w&127;s.slop=(w>>7)&127;s.harp=(w>>14)&127;s.arp=(w>>21)&1;
    s.fast=(w>>22)&1;s.down=(w>>23)&1;s.octave=(w>>24)&1;s.pattern=(w>>25)&1;
    s.gates=uint16_t((w>>26)^0xffff);s.accents=uint16_t(w>>42);return s;
}
inline int delay(Settings s,int rank,int note,double sr){
    unsigned h=(unsigned(note)*2654435761u);return int(sr*(rank*(s.strum*.00028+s.harp*.00040)+((h>>24)/255.)*s.slop*.00016));
}
inline int step(Settings s,double beat){return int(std::fmod(std::floor(beat/(s.fast?.25:.5)),4096.)+4096)%4096;}
inline float level(Settings s,int rank,int count,double beat){
    if(!s.pattern&&!s.arp)return 1;int k=step(s,beat);float a=1;
    if(s.pattern){if(!(s.gates&(1<<(k&15))))a=0;else if(s.accents&(1<<(k&15)))a=1.25f;}
    if(s.arp){int index=k%(std::max(1,count)*(s.octave?2:1)),target=index%std::max(1,count);
        if(s.down)target=count-1-target;if(rank!=target)a=0;
        if(beat/(s.fast?.25:.5)-std::floor(beat/(s.fast?.25:.5))>.82)a=0;}
    return a;
}
inline float pitch(Settings s,int count,double beat){return s.arp&&s.octave&&step(s,beat)%std::max(2,count*2)>=count?2.f:1.f;}
}
