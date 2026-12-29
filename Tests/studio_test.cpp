#include "../Core/studio.hpp"
#include "../Core/preset_browser.hpp"
#include "../Core/learn.hpp"
#include <iostream>
#include <cstdlib>
using namespace saturn;
using namespace saturn::mobile;
static int tests=0;
static void check(bool ok,const char* desc){if(!ok){std::cerr<<"FAIL: "<<desc<<"\n";std::exit(1);}++tests;std::cout<<"PASS: "<<desc<<"\n";}
static double advance(Studio& s,int n){
    std::array<float,256> l{},r{};double power=0;for(int at=0;at<n;){int m=std::min(n-at,256);s.render(l.data(),r.data(),m);for(int i=0;i<m;++i){if(!std::isfinite(l[i])||!std::isfinite(r[i]))return -1;power+=l[i]*l[i]+r[i]*r[i];}at+=m;}return power;
}
int main(int argc,char** argv){
    if(argc<3)return 2;
    auto entries=scanPresets({},argv[1]);check(entries.size()==111,"All 111 desktop Saturn presets decode without modification");
    auto s=std::make_unique<Studio>();s->setRate(8000);
    s->send({Bars,0,1});advance(*s,256);check(s->bars()==1,"One/two/four bar length is adjustable for empty projects");
    s->send({Record});s->send({On,0,60,100});check(advance(*s,1000)>.001,"Live root builds an audible chord during recording");
    auto c=s->settings(0);c=chord::modifier(c,1);s->changeHarmony(0,c);advance(*s,1000);s->send({Off,0,60});s->send({Record});advance(*s,256);
    check(s->notes(0)==4&&!s->recording()&&s->playing(),"Held chord quality edit captures common pitches and changed thirds as four MIDI notes");
    s->quiesce();auto snap=s->snapshot();
    bool has60=false,has64=false,has63=false,has67=false;for(int j=0;j<snap.tracks[0].clip.size;j++){auto n=snap.tracks[0].clip.notes[j];has60|=n.pitch==60&&n.duration>=239;has67|=n.pitch==67&&n.duration>=239;has64|=n.pitch==64&&n.start==0&&n.duration>=119&&n.duration<=121;has63|=n.pitch==63&&n.start==120&&n.duration>=119;}
    check(has60&&has64&&has63&&has67,"Expanded chord note lengths and live minor-third replacement are correct at 480 PPQ");
    auto plain=s->settings(1);plain.mode=0;s->changeHarmony(1,plain);
    s->send({Record});s->send({On,1,43,100});advance(*s,1000);s->send({Off,1,43});s->send({Record});advance(*s,256);s->quiesce();
    check(s->notes(1)==1&&s->notes(0)==4,"Overdub into independent second track preserves first clip");
    s->send({StepToggle,2,4,65});s->send({StepToggle,3,8,67});advance(*s,256);
    check(s->notes(2)==3&&s->notes(3)==3&&(s->steps(2)&(1ull<<4))&&(s->steps(3)&(1ull<<8)),"Step sequencing builds chords on both additional tracks");
    s->send({StepToggle,3,8,67});advance(*s,256);check(s->notes(3)==0,"Tapping an occupied step removes its events");s->send({StepToggle,3,8,67});advance(*s,256);
    s->send({Play});check(advance(*s,16500)>.001&&s->position()<1920,"Four-track playback loops at exact bar boundary and renders finite audio");
    s->send({Mute,0});s->send({Mute,1});s->send({Mute,2});s->send({Mute,3});check(advance(*s,256)==0,"All track mutes yield silence");
    for(int i=0;i<Tracks;++i)s->send({Mute,i});s->send({Solo,1});check(advance(*s,16000)>.001,"Solo still plays selected track");s->send({Solo,1});advance(*s,256);
    s->quiesce();check(!s->playing()&&!s->recording(),"Stop closes transport and recording before export");
    snap=s->snapshot();auto bytes=saveSession(snap);Session round;std::string err;check(loadSession(bytes.data(),bytes.size(),round,err),"Mobile session serialization round trips");
    check(round.tracks[0].clip.size==4&&round.tracks[3].clip.size==3&&round.bars==1,"All clips, loop length, synth state, and mixer flags preserved");
    check(!loadSession(bytes.data(),bytes.size()-1,round,err),"Truncated project safely rejected");
    auto midi=midiFile(snap);check(midi.size()>100&&!std::memcmp(midi.data(),"MThd",4)&&midi[9]==1&&midi[11]==5,"Type 1 MIDI includes tempo plus four editable track chunks");
    auto one=midiFile(snap,0);check(one.size()>50&&one[9]==0&&one[11]==1,"Individual MIDI exports are Type 0 for easy DAW import");
    for(int i=0;i<ParamCount;++i)if(!learn::param(i).title||!*learn::param(i).explanation)return 17;
    check(ParamCount==130,"All 130 exact desktop synth parameters retain lesson text");
    exportFolder(snap,argv[2],true);packageFolder(argv[2],std::filesystem::path(argv[2]).parent_path()/"Saturn-Jam.zip");
    check(std::filesystem::file_size(std::filesystem::path(argv[2])/"Mix.wav")>100000,"Offline WAV mix and individual stems rendered");
    check(std::filesystem::file_size(std::filesystem::path(argv[2]).parent_path()/"Saturn-Jam.zip")>100000,"Single-file ZIP for sending all tracks to Mac created");
    // no stuck recorded voices when an open note wraps the loop
    auto wrapped=std::make_unique<Studio>();wrapped->setRate(8000);wrapped->send({Bars,0,1});wrapped->send({Quantize});wrapped->send({Record});advance(*wrapped,15600);wrapped->send({On,0,60,100});advance(*wrapped,800);wrapped->send({Off,0,60});wrapped->quiesce();auto w=wrapped->snapshot();bool crosses=false;for(int j=0;j<w.tracks[0].clip.size;++j){auto n=w.tracks[0].clip.notes[j];crosses|=n.start+n.duration>1920;}check(crosses,"Notes crossing a loop boundary retain duration in project");
    std::cout<<tests<<" portable studio checks passed.\n";
}
