#pragma once
#include "saturn.hpp"
#include "rotary.hpp"
namespace saturn::spectralui {
// Screen-space coordinates (no nonuniform transform): the caps stay circular.
struct Rect {
    double x,y,w,h;
    constexpr double cx() const {return x+w/2.;}
    constexpr double cy() const {return y+h/2.;}
    constexpr bool contains(double a,double b)const{return a>=x&&b>=y&&a<x+w&&b<y+h;}
};
constexpr Rect harmonicPanel{28,331,516,205},partialPanel{554,331,398,205};
constexpr Rect allFrames{430,337,102,22},spectrumScreen{42,363,488,58};
constexpr Rect harmonicBar(int i){return {44.+10*i,367,10,50};}
constexpr double harmonicX(int j){return 72.+69*j;}
constexpr double harmonicY=474, harmonicRadius=22;
constexpr Rect harmonicDial(int j){return {harmonicX(j)-32,433,64,88};}
constexpr Rect partialGroup(int i){return {563.+128*(i%3),361.+81*(i/3),123,77};}
constexpr double partialRadius=18.5;
constexpr double partialX(int i,bool level){return partialGroup(i).x+(level?91.:35.);}
constexpr double partialY(int i){return partialGroup(i).y+35.;}
constexpr Rect partialDial(int i,bool level){auto r=partialGroup(i);return {partialX(i,level)-26,r.y+2,52,73};}
inline float actual(const Patch& p,ModelField field,int frame,int index){
    const auto& f=p.frames[frame];
    switch(field){case ModelField::Harmonic:return f.amp[index];case ModelField::PartialLevel:return f.extra[index];case ModelField::PartialRatio:return p.ratios[index];case ModelField::Noise:return f.noise[index];case ModelField::Duration:return p.duration;} return 0;
}
inline float normalized(ModelField field,float value){
    switch(field){case ModelField::PartialRatio:return std::sqrt(clamp(value/64.f));case ModelField::Noise:return std::sqrt(clamp(value/1.5f));case ModelField::Duration:return clamp(float(std::log(std::max(.045f,value)/.045)/std::log(8./.045)));default:return std::sqrt(clamp(value/2.5f));}
}
inline float fromNorm(ModelField field,float n){
    n=clamp(n);
    switch(field){case ModelField::PartialRatio:return 64*n*n;case ModelField::Noise:return 1.5f*n*n;case ModelField::Duration:return float(.045*std::pow(8./.045,n));default:return 2.5f*n*n;}
}
inline int selection(float n,int count){return int(std::lround(clamp(n)*(count-1)));}
inline float selectionNorm(int index,int count){return float(std::max(0,std::min(count-1,index)))/float(count-1);}
}
