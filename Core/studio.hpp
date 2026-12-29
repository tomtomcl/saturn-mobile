#pragma once
#include "saturn.hpp"
#include <limits>
#include <fstream>
#include <stdexcept>
#include <filesystem>
namespace saturn::mobile {
constexpr int Tracks=4, PPQ=480, Step=120, MaxBars=4, MaxNotes=1024, Block=256;
struct Note {uint16_t start=0,duration=1;uint8_t pitch=60,velocity=100;};
struct Clip {std::array<Note,MaxNotes> notes{};int size=0;};
struct TrackData {Snapshot sound;Clip clip;float level=.8f;bool muted=false,solo=false;};
struct Session {double bpm=120;int bars=4;bool quantize=true;std::array<TrackData,Tracks> tracks;};
enum Op { On,Off,Harmony,Play,Stop,Record,StepToggle,Clear,Tempo,Bars,Quantize,Mute,Solo,AllOff };
struct Command {Op op;int track=0,a=0,b=0;uint32_t config=0;};
class Studio {
    struct Root {chord::Notes notes{};int velocity=0;};
    struct Open {double tick=-1;int velocity=0;};
    struct Track {
        std::unique_ptr<Engine> synth=std::make_unique<Engine>();
        Clip clip;
        std::array<Root,128> roots{};
        std::array<int,128> recordRefs{},seqRefs{};
        std::array<Open,128> open{};
        std::array<bool,MaxNotes> seqActive{};
        chord::Settings harmony;
        std::atomic<uint32_t> publishedHarmony{0};
        std::atomic<uint64_t> steps{0};
        std::atomic<int> count{0};
        std::atomic<float> level{.8f};
        std::atomic<bool> muted{false},solo{false};
        std::array<Midi,4096> events{};
        int countEvents=0;
    };
    std::array<Track,Tracks> tracks_;
    std::array<Command,1024> queue_{};
    std::atomic<unsigned> write_{0},read_{0};
    std::atomic<bool> overflow_{false},playing_{false},recording_{false},quantize_{true},full_{false};
    std::atomic<int> bars_{4},position_{0},bpm_{120};
    double absoluteTick_=0,rate_=48000;
    int64_t nextTick_=0;
    int loop()const{return bars_.load()*4*PPQ;}
    void push(Track& t,int offset,int status,int pitch,int velocity,bool literal=false){
        if(t.countEvents<int(t.events.size()))t.events[t.countEvents++]={offset,uint8_t(status),uint8_t(pitch),uint8_t(velocity),literal};
        else overflow_=true;
    }
    void publish(Track& t){
        uint64_t mask=0;for(int j=0;j<t.clip.size;++j){int s=t.clip.notes[j].start/Step;if(s<64)mask|=uint64_t(1)<<s;}
        t.steps.store(mask);t.count.store(t.clip.size);
    }
    void add(Track& t, Note n){
        if(t.clip.size>=MaxNotes){full_=true;return;}
        t.seqActive[t.clip.size]=false;t.clip.notes[t.clip.size++]=n;publish(t);
    }
    void finish(Track& t,int pitch,double end){
        auto& o=t.open[pitch];if(o.tick<0)return;
        int start=int(std::llround(o.tick)),dur=std::max(1,int(std::llround(end-o.tick)));
        if(quantize_.load())start=int(std::llround(double(start)/Step))*Step;
        int len=loop();start=chord::wrap(start,len);dur=std::min(dur,len-1);
        add(t,{uint16_t(start),uint16_t(dur),uint8_t(pitch),uint8_t(o.velocity)});
        o=Open{};
    }
    void recAdd(Track& t,int pitch,int vel){
        if(t.recordRefs[pitch]++==0&&recording_.load())t.open[pitch]={absoluteTick_,vel};
    }
    void recRemove(Track& t,int pitch){
        if(t.recordRefs[pitch]>0&&--t.recordRefs[pitch]==0)finish(t,pitch,absoluteTick_);
    }
    void stopRecording(){
        if(recording_.exchange(false))for(auto& t:tracks_)for(int p=0;p<128;++p)finish(t,p,absoluteTick_);
    }
    void startRecording(){
        if(!playing_.load())startPlaying();
        recording_=true;
        for(auto& t:tracks_)for(int p=0;p<128;++p)if(t.recordRefs[p]>0)t.open[p]={absoluteTick_,100};
    }
    void startPlaying(){absoluteTick_=0;nextTick_=0;position_=0;playing_=true;full_=false;}
    void seqOff(Track& t){push(t,0,0xb1,123,0,true);t.seqRefs.fill(0);t.seqActive.fill(false);}
    void stopPlaying(){stopRecording();playing_=false;for(auto& t:tracks_)seqOff(t);absoluteTick_=0;nextTick_=0;position_=0;}
    void releaseLive(Track& t){
        for(int p=0;p<128;++p)if(t.roots[p].velocity){push(t,0,0x80,p,0);for(int j=0;j<t.roots[p].notes.count;++j)recRemove(t,t.roots[p].notes.pitch[j]);t.roots[p]=Root{};}
    }
    void noteOff(Track& t,int root){
        auto& r=t.roots[root];if(!r.velocity)return;
        push(t,0,0x80,root,0);
        for(int j=0;j<r.notes.count;++j)recRemove(t,r.notes.pitch[j]);r=Root{};
    }
    void noteOn(Track& t,int root,int velocity){
        if(t.roots[root].velocity)noteOff(t,root);
        auto notes=chord::map(t.harmony,root);t.roots[root]={notes,velocity};
        push(t,0,0x90,root,velocity);
        for(int j=0;j<notes.count;++j)recAdd(t,notes.pitch[j],velocity);
    }
    void setHarmony(Track& t,chord::Settings next){
        // Mode changes release old roots. Chord modifiers in Build preserve common notes.
        if(next.mode!=t.harmony.mode)releaseLive(t);
        t.harmony=next;t.synth->setChordSettings(next);
        if(chord::liveBuilder(next.mode))for(int r=0;r<128;++r)if(t.roots[r].velocity&&chord::expands(next,r)){
            auto& old=t.roots[r];auto n=chord::build(next,r);
            for(int j=0;j<old.notes.count;++j)if(!chord::contains(n,old.notes.pitch[j]))recRemove(t,old.notes.pitch[j]);
            for(int j=0;j<n.count;++j)if(!chord::contains(old.notes,n.pitch[j]))recAdd(t,n.pitch[j],old.velocity);
            old.notes=n;
        }
    }
    void command(Command c){
        int i=chord::limit(c.track,0,Tracks-1);auto& t=tracks_[i];
        switch(c.op){
            case On:if(c.b>0)noteOn(t,chord::limit(c.a,0,127),chord::limit(c.b,1,127));break;
            case Off:noteOff(t,chord::limit(c.a,0,127));break;
            case Harmony:setHarmony(t,chord::unpack(c.config));break;
            case Play:if(!playing_.load())startPlaying();else stopPlaying();break;
            case Stop:stopPlaying();break;
            case Record:if(recording_.load())stopRecording();else startRecording();break;
            case StepToggle:{
                int tick=chord::limit(c.a,0,loop()/Step-1)*Step;
                bool found=false;for(int n=0;n<t.clip.size;++n)if(t.clip.notes[n].start/Step==tick/Step)found=true;
                if(found){int w=0;for(int n=0;n<t.clip.size;++n)if(t.clip.notes[n].start/Step!=tick/Step)t.clip.notes[w++]=t.clip.notes[n];t.clip.size=w;seqOff(t);publish(t);}
                else {auto n=chord::map(t.harmony,chord::limit(c.b,0,127));for(int j=0;j<n.count;++j)add(t,{uint16_t(tick),100,uint8_t(n.pitch[j]),100});}
                break;}
            case Clear:seqOff(t);t.clip.size=0;for(auto& o:t.open)o=Open{};publish(t);break;
            case Tempo:if(!playing_.load())bpm_=chord::limit(c.a,40,240);break;
            case Bars:if(!playing_.load()&&(c.a==1||c.a==2||c.a==4)) {bool empty=true;for(auto& a:tracks_)if(a.clip.size)empty=false;if(empty)bars_=c.a;}break;
            case Quantize:quantize_=!quantize_.load();break;
            case Mute:t.muted=!t.muted.load();break;
            case Solo:t.solo=!t.solo.load();break;
            case AllOff:stopRecording();for(auto& a:tracks_)releaseLive(a);break;
        }
    }
    void consume(){
        unsigned r=read_.load(std::memory_order_relaxed),w=write_.load(std::memory_order_acquire);
        while(r!=w){command(queue_[r%queue_.size()]);++r;}read_.store(r,std::memory_order_release);
        if(overflow_.exchange(false)){stopPlaying();for(auto& t:tracks_){releaseLive(t);t.synth->panic();}}
    }
    void tick(int64_t k,int offset){
        int p=int(k%loop());position_=p;
        for(auto& t:tracks_){
            // Release first so repeated steps retrigger normally; overlapping notes retain ownership.
            for(int j=0;j<t.clip.size;++j){const auto& n=t.clip.notes[j];
                if((n.start+n.duration)%loop()==p&&t.seqActive[j]){t.seqActive[j]=false;if(t.seqRefs[n.pitch]>0&&--t.seqRefs[n.pitch]==0)push(t,offset,0x81,n.pitch,0,true);}}
            for(int j=0;j<t.clip.size;++j){const auto& n=t.clip.notes[j];
                if(n.start==p&&!t.seqActive[j]){t.seqActive[j]=true;if(t.seqRefs[n.pitch]++==0)push(t,offset,0x91,n.pitch,n.velocity,true);}}
        }
    }
    void renderBlock(float* l,float* r,int frames){
        for(auto& t:tracks_)t.countEvents=0;
        consume();
        double start=absoluteTick_,delta=bpm_.load()*PPQ/60./rate_;
        if(playing_.load()){
            double end=start+frames*delta;
            while(double(nextTick_)<end-1e-9){int off=chord::limit(int(std::ceil((nextTick_-start)/delta-1e-8)),0,frames-1);tick(nextTick_++,off);}
            absoluteTick_=end;
        }
        std::fill(l,l+frames,0);std::fill(r,r+frames,0);
        bool solo=false;for(auto& t:tracks_)solo|=t.solo.load();
        std::array<float,Block> tl{},tr{};
        for(auto& t:tracks_){
            t.synth->setTempo(bpm_.load());t.synth->setHostBeat(start/PPQ,playing_.load());
            t.synth->render(tl.data(),tr.data(),frames,t.events.data(),t.countEvents);
            float level=t.level.load()*.5f;if(!t.muted.load()&&(!solo||t.solo.load()))for(int j=0;j<frames;++j){l[j]+=tl[j]*level;r[j]+=tr[j]*level;}
        }
        for(int j=0;j<frames;++j){l[j]=std::tanh(l[j]);r[j]=std::tanh(r[j]);}
    }
public:
    Studio(){for(auto& t:tracks_){t.harmony.mode=5;t.publishedHarmony=chord::pack(t.harmony);t.synth->setChordSettings(t.harmony);}}
    // Exactly one producer (main/UI thread), one consumer (audio render).
    bool send(Command c){
        unsigned w=write_.load(std::memory_order_relaxed),r=read_.load(std::memory_order_acquire);
        if(w-r>=queue_.size()){overflow_=true;return false;}
        queue_[w%queue_.size()]=c;write_.store(w+1,std::memory_order_release);
        if(c.op==Harmony&&c.track>=0&&c.track<Tracks)tracks_[c.track].publishedHarmony=c.config;
        return true;
    }
    void render(float* l,float* r,int n){for(int offset=0;offset<n;offset+=Block)renderBlock(l+offset,r+offset,std::min(Block,n-offset));}
    // Call only with the audio graph stopped. Drain all pending UI commands before snapshot.
    void quiesce(){std::array<float,Block> l{},r{};send({Stop});send({AllOff});render(l.data(),r.data(),Block);}
    void setRate(double r){rate_=r;for(auto& t:tracks_)t.synth->setRate(r);}
    Engine& engine(int i){return *tracks_[i].synth;}
    chord::Settings settings(int i)const{return chord::unpack(tracks_[i].publishedHarmony.load());}
    uint64_t steps(int i)const{return tracks_[i].steps.load();}
    int notes(int i)const{return tracks_[i].count.load();}
    bool playing()const{return playing_.load();}bool recording()const{return recording_.load();}bool quantized()const{return quantize_.load();}
    int bars()const{return bars_.load();}int bpm()const{return bpm_.load();}int position()const{return position_.load();}
    bool full()const{return full_.load();}
    bool muted(int i)const{return tracks_[i].muted.load();}bool solo(int i)const{return tracks_[i].solo.load();}
    float level(int i)const{return tracks_[i].level.load();}void setLevel(int i,float v){tracks_[i].level=clamp(v);}
    void changeHarmony(int i,chord::Settings c){send({Harmony,i,0,0,chord::pack(c)});}
    // Patch loading must pause the graph; preserve the existing clip and selected harmony.
    void loadSound(int i,const Snapshot& s){
        auto& t=tracks_[i];t.synth->install(s.patch,&s.params);t.synth->setPerformanceSettings(performance::unpack(s.scene));
        t.synth->clearReference();t.synth->setChordSettings(t.harmony);
    }
    Session snapshot()const{
        Session s;s.bpm=bpm();s.bars=bars();s.quantize=quantized();
        for(int i=0;i<Tracks;++i){const auto& t=tracks_[i];auto& d=s.tracks[i];d.sound=t.synth->snapshot();d.sound.performance=chord::pack(t.harmony);d.sound.scene=performance::pack(t.synth->performanceSettings());d.clip=t.clip;d.level=t.level;d.muted=t.muted;d.solo=t.solo;}
        return s;
    }
    void restore(const Session& s){
        quiesce();bars_=s.bars;bpm_=int(s.bpm);quantize_=s.quantize;full_=false;
        for(int i=0;i<Tracks;++i){auto& t=tracks_[i];const auto& d=s.tracks[i];t.roots={};t.recordRefs={};t.seqRefs={};t.open={};t.clip=d.clip;t.harmony=d.sound.performance==UINT32_MAX?chord::Settings{}:chord::unpack(d.sound.performance);t.publishedHarmony=chord::pack(t.harmony);loadSound(i,d.sound);t.level=d.level;t.muted=d.muted;t.solo=d.solo;publish(t);}
    }
};
std::vector<uint8_t> saveSession(const Session&);
bool loadSession(const void*,size_t,Session&,std::string&);
std::vector<uint8_t> midiFile(const Session&,int track=-1);
void exportFolder(const Session&,const std::filesystem::path&,bool stems=true);
void packageFolder(const std::filesystem::path&,const std::filesystem::path&);
}
