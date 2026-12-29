#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>
// No dynamic allocation or locks: the same mapping serves host MIDI, the editor
// and the UI MIDI recorder. Harmony Explorer's composition state is separate.
namespace saturn::chord {
inline constexpr int ModeCount=8, BankCount=8, ProfileCount=7;
inline constexpr const char* profileNames[]={"From bank","Emotional","Underground","Soulful","Euphoric","Dreamlike","Experimental"};
inline constexpr const char* modeNames[]={"Normal","Scale","Chord","Split","Top note","Build","Print","Octave"};
inline constexpr const char* bankNames[]={"Classic","Soul","UK Garage","Neo Soul","Dream","House","Cinematic","Experimental"};
inline constexpr const char* voicingNames[]={"Root","Close","Open"};
inline constexpr const char* colours[]={"Triad","7th","Add 9","9th"};
inline constexpr std::array<std::array<int,7>,8> scales{{{{0,2,4,5,7,9,11}},{{0,2,3,5,7,8,10}},{{0,2,3,5,7,9,10}},{{0,2,4,5,7,9,10}},{{0,2,3,5,7,8,11}},{{0,2,4,6,7,9,11}},{{0,1,3,5,7,8,10}},{{0,2,3,5,7,9,11}}}};
inline int wrap(int n,int d){return (n%d+d)%d;}
inline int limit(int x,int a,int b){return std::max(a,std::min(b,x));}
struct Settings {int mode=0,key=0,scale=1,bank=1,colour=1,voicing=1,spread=0,profile=0,quality=0,extensions=0,inversion=0,keyLock=0;};
inline Settings bank(Settings s,int b){s.bank=wrap(b,BankCount);constexpr int color[]={0,1,3,3,2,1,2,3};constexpr int voice[]={0,1,1,2,2,0,2,1};constexpr int spread[]={0,0,0,1,1,1,2,2};s.colour=color[s.bank];s.voicing=voice[s.bank];s.spread=spread[s.bank];return s;}
inline uint32_t pack(Settings s){return uint32_t(limit(s.mode,0,7)|(limit(s.key,0,11)<<3)|(limit(s.scale,0,7)<<7)|(limit(s.bank,0,7)<<10)|(limit(s.colour,0,3)<<13)|(limit(s.voicing,0,2)<<15)|(limit(s.spread,0,2)<<17)|(limit(s.profile,0,6)<<19)|(limit(s.quality,0,3)<<22)|(limit(s.extensions,0,15)<<24)|(limit(s.inversion,0,5)<<28)|(uint32_t(!!s.keyLock)<<31));}
inline Settings unpack(uint32_t v){return {limit(v&7,0,7),limit((v>>3)&15,0,11),int((v>>7)&7),int((v>>10)&7),int((v>>13)&3),limit((v>>15)&3,0,2),limit((v>>17)&3,0,2),limit((v>>19)&7,0,6),int((v>>22)&3),int((v>>24)&15),limit((v>>28)&7,0,5),int(v>>31)};}
struct Notes {std::array<int,6> pitch{};int count=0,degree=-1;};
inline int step(int scale,int degree){return scales[scale][wrap(degree,7)]+12*((degree-wrap(degree,7))/7);}
inline int degreeFor(int note){constexpr int map[]={0,0,1,1,2,3,3,4,4,5,5,6};return map[wrap(note,12)];}
inline bool inScale(Settings s,int note){int p=wrap(note-s.key,12);for(int v:scales[s.scale])if(v==p)return true;return false;}
inline int snap(Settings s,int note){for(int d=0;d<=11;++d){if(note-d>=0&&inScale(s,note-d))return note-d;if(note+d<=127&&inScale(s,note+d))return note+d;}return limit(note,0,127);}
// Independent, chromatic chord construction. Extensions are additive; the two
// seventh qualities are mutually exclusive in the controls (major wins in saved
// legacy/externally constructed masks containing both).
inline constexpr const char* qualityNames[]={"Major","Minor","Dim","Sus4"};
inline constexpr const char* extensionNames[]={"6","b7","Maj7","9"};
inline bool liveBuilder(int mode){return mode==5||mode==7;}
inline bool builder(int mode){return liveBuilder(mode)||mode==6;}
inline bool chordZone(int note){return note>=60&&note<72;}
inline bool expands(Settings s,int n){return s.mode==5||(s.mode==7&&chordZone(n));}
inline bool contains(const Notes& n,int pitch){return std::find(n.pitch.begin(),n.pitch.begin()+n.count,pitch)!=n.pitch.begin()+n.count;}
inline Settings modifier(Settings s,int j){
    if(j>=0&&j<4){constexpr int order[]={2,1,0,3};s.quality=order[j];}
    else if(j>=4&&j<8){int bit=1<<(j-4);s.extensions^=bit;if(s.extensions&bit){if(bit==2)s.extensions&=~4;if(bit==4)s.extensions&=~2;}}
    else if(j==8||j==9){int count=3+bool(s.extensions&1)+bool(s.extensions&6)+bool(s.extensions&8);s.inversion=wrap(s.inversion+(j==8?-1:1),count);}
    else if(j==10)s.keyLock=!s.keyLock;else if(j==11)s.voicing=wrap(s.voicing+1,3);
    else if(j==12)s.spread=wrap(s.spread+1,3);
    s.inversion=wrap(s.inversion,3+bool(s.extensions&1)+bool(s.extensions&6)+bool(s.extensions&8));
    return s;
}
inline Notes build(Settings s,int note,const Notes& previous={}){
    int root=limit(note,0,127);if(s.keyLock)root=snap(s,root);
    Notes n;constexpr int thirds[]={4,3,3,5};constexpr int fifths[]={7,7,6,7};
    n.pitch[0]=root;n.pitch[1]=root+thirds[limit(s.quality,0,3)];n.pitch[2]=root+fifths[limit(s.quality,0,3)];n.count=3;
    if(s.extensions&1)n.pitch[n.count++]=root+9;
    if(s.extensions&4)n.pitch[n.count++]=root+11;else if(s.extensions&2)n.pitch[n.count++]=root+10;
    if(s.extensions&8)n.pitch[n.count++]=root+14;
    // Choose a different bass pitch and arrange chord tones immediately above it.
    auto rotate=[](Notes a,int inv){
        if(!inv)return a;int bass=a.pitch[inv];
        for(int j=0;j<a.count;++j){int& p=a.pitch[j];while(p<bass)p+=12;while(p>=bass+12)p-=12;}
        std::sort(a.pitch.begin(),a.pitch.begin()+a.count);return a;
    };
    if(s.inversion)n=rotate(n,s.inversion%n.count);
    else if(s.voicing==1&&previous.count>=3){
        auto base=n;float best=1e9f;
        for(int i=0;i<base.count;++i)for(int oct=-2;oct<=1;++oct){auto trial=rotate(base,i);float score=0;
            for(int j=0;j<trial.count;++j){auto& p=trial.pitch[j];p+=12*oct;int d=128;for(int k=0;k<previous.count;++k)d=std::min(d,std::abs(p-previous.pitch[k]));score+=d+.13f*std::abs(p-(root+5));}
            if(trial.pitch[0]>=0&&trial.pitch[trial.count-1]<=127&&std::abs(trial.pitch[0]-root)<=19&&score<best){best=score;n=trial;}
        }
    }
    if(s.voicing==1&&!s.inversion&&previous.count<3){for(int j=1;j<n.count;++j)while(n.pitch[j]>=n.pitch[0]+12)n.pitch[j]-=12;}
    if(s.voicing==2)n.pitch[n.count-2]-=12;
    std::sort(n.pitch.begin(),n.pitch.begin()+n.count);
    if(s.spread)n.pitch[0]-=12;if(s.spread==2)n.pitch[n.count-1]+=12;
    while(n.pitch[0]<0)for(int j=0;j<n.count;++j)n.pitch[j]+=12;
    while(n.pitch[n.count-1]>127)for(int j=0;j<n.count;++j)n.pitch[j]-=12;
    if(s.keyLock){for(int j=0;j<n.count;++j)n.pitch[j]=snap(s,n.pitch[j]);std::sort(n.pitch.begin(),n.pitch.begin()+n.count);n.count=int(std::unique(n.pitch.begin(),n.pitch.begin()+n.count)-n.pitch.begin());}
    return n;
}
inline Notes scaleChord(Settings s,int degree,int octaveBase){Notes n;n.degree=wrap(degree,7);n.count=(s.colour==0?3:s.colour==3?5:4);int root=octaveBase+s.key+step(s.scale,degree);n.pitch[0]=root;n.pitch[1]=octaveBase+s.key+step(s.scale,degree+2);n.pitch[2]=octaveBase+s.key+step(s.scale,degree+4);if(n.count>3)n.pitch[3]=octaveBase+s.key+step(s.scale,degree+(s.colour==2?8:6));if(n.count>4)n.pitch[4]=octaveBase+s.key+step(s.scale,degree+8);
    // Stable close inversions in the played octave; no surprise remapping as
    // recommendations change. Root and open voicings remain selectable.
    if(s.voicing){auto original=n.pitch;double best=1e9;std::array<int,6> chosen=original;double centre=octaveBase+7.;for(int inv=0;inv<n.count;++inv){auto trial=original;for(int j=0;j<inv;++j)trial[j]+=12;std::sort(trial.begin(),trial.begin()+n.count);if(s.voicing==2)trial[n.count-2]-=12;std::sort(trial.begin(),trial.begin()+n.count);for(int o=-2;o<=1;++o){auto p=trial;double avg=0;for(int j=0;j<n.count;++j){p[j]+=12*o;avg+=p[j];}avg/=n.count;double cost=std::abs(avg-centre)+.025*(p[n.count-1]-p[0])+.01*inv;if(cost<best){best=cost;chosen=p;}}}n.pitch=chosen;}
    if(s.spread>0)n.pitch[0]-=12;if(s.spread>1)n.pitch[n.count-1]+=12;std::sort(n.pitch.begin(),n.pitch.begin()+n.count);
    while(n.pitch[0]<0)for(int j=0;j<n.count;++j)n.pitch[j]+=12;while(n.pitch[n.count-1]>127)for(int j=0;j<n.count;++j)n.pitch[j]-=12;return n;}
inline Notes map(Settings s,int note,bool literal=false){note=limit(note,0,127);if(literal||s.mode==0||s.mode==6){Notes n;n.count=1;n.pitch[0]=note;return n;}if(liveBuilder(s.mode)){if(expands(s,note))return build(s,note);Notes n;n.count=1;n.pitch[0]=note;return n;}if(s.mode==1||(s.mode==3&&note>=60)){Notes n;n.count=1;n.pitch[0]=snap(s,note);return n;}if(s.mode==4){ // Keep the snapped melody at the top; add scale thirds below it.
    Notes n;int top=snap(s,note);int degree=0;for(int j=0;j<7;++j)if(scales[s.scale][j]==wrap(top-s.key,12))degree=j;int count=s.colour==0?3:s.colour==3?5:4;n.degree=wrap(degree-(s.colour==2?8:2*(count-1)),7);n.count=1;n.pitch[0]=top;int base=top-s.key-step(s.scale,degree);for(int j=1;j<count;++j){int p=base+s.key+step(s.scale,degree-(s.colour==2?2*j+2:2*j));if(p>=0)n.pitch[n.count++]=p;}std::sort(n.pitch.begin(),n.pitch.begin()+n.count);return n;}
    return scaleChord(s,degreeFor(note),note/12*12);}
}
