#pragma once
#include "performance_scene.hpp"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "orbit.hpp"
#include "chord_mode.hpp"

namespace saturn {
constexpr int Frames=16, Harmonics=48, Partials=6, Table=512, Bands=9, Voices=16;
constexpr double Pi=3.14159265358979323846;
inline float clamp(float x,float a=0,float b=1){return std::max(a,std::min(b,x));}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline double midiHz(int n){return 440.0*std::pow(2.,(n-69)/12.);}
inline float frameTime(int i){return std::pow(float(i)/(Frames-1),1.5f);}
struct Audio { double rate=44100; std::vector<float> mono; };
struct Frame { std::array<float,Harmonics> amp{}; std::array<float,Partials> extra{}; std::array<float,3> noise{}; };
struct Patch {
    std::string name="Init Patch";
    float root=261.6256f, confidence=1, duration=1, attack=.015f, decay=.35f, sustain=.75f, release=.25f;
    std::array<float,Partials> ratios{};
    std::array<Frame,Frames> frames{};
};
// UI-side snapshot of the actual interpolated synthesis frames, not a separate audio engine.
struct OrbitSpectrum {std::array<float,8> bands{};float texture=0;int voices=0;};
inline OrbitSpectrum orbitSpectrum(const Patch& patch,const std::array<OrbitVoice,Voices>& voices){
    OrbitSpectrum result;float total=0;
    auto accumulate=[&](float progress,float weight){float pos=clamp(progress)*(Frames-1);int a=std::min(Frames-2,int(pos));float q=pos-a;const auto& f=patch.frames[a];const auto& g=patch.frames[a+1];
        for(int h=0;h<Harmonics;++h){int k=h==0?0:std::min(7,1+(h-1)/7);result.bands[k]+=weight*mix(f.amp[h],g.amp[h],q);}
        for(int h=0;h<Partials;++h)result.bands[std::min(7,2+h)]+=weight*mix(f.extra[h],g.extra[h],q);for(int h=0;h<3;++h)result.texture+=weight*mix(f.noise[h],g.noise[h],q);total+=weight;};
    for(const auto& v:voices)if(v.active){++result.voices;accumulate(v.progress,std::max(.001f,v.envelope*v.velocity));}if(total<=0)accumulate(0,1);
    for(auto& b:result.bands)b/=total;result.texture/=total;return result;
}
enum class ModelField { Harmonic, PartialLevel, PartialRatio, Noise, Duration };
// frame -1 edits every frame. Ratios and duration are global.
bool editPatch(Patch&,ModelField,int frame,int index,float value);
struct Analysis { Patch patch; double fitBefore=0, fitAfter=0; double seconds=0; bool pitched=true; };
Analysis reconstruct(const Audio&, const std::string& name);
Patch factoryPatch();
Audio readWave(const std::string& path);
void writeWave(const std::string& path, const Audio& audio);

enum Param { Gain, Attack, Decay, Sustain, Release, Brightness, Texture, Motion, Drift, LfoRate, LfoDepth, LfoShape, LfoSync, LfoTarget, SubLevel, OscALevel, OscAWave, OscAOctave, OscAFine, OscBLevel, OscBWave, OscBOctave, OscBFine, ModelLevel, OscCLevel, OscCWave, OscCOctave, OscCFine, OscDLevel, OscDWave, OscDOctave, OscDFine, FilterMode, FilterCutoff, FilterResonance, FilterEnvAmount, FilterAttack, FilterHold, FilterDecay, FilterSustain, FilterRelease, FilterKeyTrack, OscASemi, OscBSemi, OscCSemi, OscDSemi, SynthMode, FmIndex, EPDecay, EPHardness, EPPickup, Env3A, Env3D, Env3S, Env3R, Env4A, Env4D, Env4S, Env4R, Lfo2Rate, Lfo2Shape, Lfo2Sync, Lfo2Depth, Lfo3Rate, Lfo3Shape, Lfo3Sync, Lfo3Depth, Lfo4Rate, Lfo4Shape, Lfo4Sync, Lfo4Depth, Mod1Source, Mod1Target, Mod1Amount, Mod2Source, Mod2Target, Mod2Amount, Mod3Source, Mod3Target, Mod3Amount, Mod4Source, Mod4Target, Mod4Amount, Mod5Source, Mod5Target, Mod5Amount, Mod6Source, Mod6Target, Mod6Amount, Mod7Source, Mod7Target, Mod7Amount, Mod8Source, Mod8Target, Mod8Amount, FxDrive, ChorusMix, ChorusRate, ChorusDepth, DelayMix, DelayTime, DelayFeedback, ReverbMix, ReverbDecay, PulseWidthA, PulseWidthB, PulseWidthC, PulseWidthD, AnalogDrift, AnalogDrive, OscABeat, OscADepth, OscAShape, OscBBeat, OscBDepth, OscBShape, OscCBeat, OscCDepth, OscCShape, OscDBeat, OscDDepth, OscDShape, OscAClock, OscARate, OscBClock, OscBRate, OscCClock, OscCRate, OscDClock, OscDRate, ParamCount };
constexpr int PreviousParamCount=OscABeat;
constexpr int BeatParamCount=OscAClock;
inline int oscClock(int osc){return OscAClock+2*osc;}
inline int oscFreeRate(int osc){return OscARate+2*osc;}
inline int oscBeat(int osc,int k){return OscABeat+3*osc+k;}
constexpr int BaseParamCount=9, WobbleParamCount=15, LegacyLayerParamCount=24;
constexpr int LayerCount=4, ArchitectureParamCount=46;
constexpr int ModSources=11, ModTargets=12;
inline int modSource(int row){return Mod1Source+3*row;}
inline int modTarget(int row){return Mod1Target+3*row;}
inline int modAmount(int row){return Mod1Amount+3*row;}
inline const char* sourceName(int i){constexpr const char* n[]={"Off","Env 1","Env 2","Env 3","Env 4","LFO 1","LFO 2","LFO 3","LFO 4","Velocity","Key track"};return n[std::max(0,std::min(ModSources-1,i))];}
inline const char* targetName(int i){constexpr const char* n[]={"Pitch","Cutoff","Amp","Osc A","Osc B","Osc C","Osc D","FM Index","Pan","Texture","Resonance","Pulse width"};return n[std::max(0,std::min(ModTargets-1,i))];}
inline int extraEnv(int e,int k){return Env3A+4*e+k;}
inline int extraLfo(int l,int k){return Lfo2Rate+4*l+k;}

constexpr float DefaultLfoRate=.5f;
inline int lfoChoice(float x,int n){return std::min(n-1,std::max(0,int(std::lround(clamp(x)*(n-1)))));}
constexpr int LayerMinOctave=-10, LayerMaxOctave=10, LayerOctaveCount=LayerMaxOctave-LayerMinOctave+1;
inline int layerOctave(float x){return lfoChoice(x,LayerOctaveCount)+LayerMinOctave;}
inline float layerOctaveNormal(int oct){return float(std::max(LayerMinOctave,std::min(LayerMaxOctave,oct))-LayerMinOctave)/(LayerOctaveCount-1);}
inline float stepLayerOctave(float value,int direction){return layerOctaveNormal(layerOctave(value)+direction);}
inline float migrateLayerOctave(float legacy){return layerOctaveNormal(lfoChoice(legacy,4)-1);}
inline float migrateSevenOctaves(float legacy){return layerOctaveNormal(lfoChoice(legacy,7)-3);}
inline int layerSemi(float x){return lfoChoice(x,25)-12;}
inline float layerSemiNormal(int x){return (std::max(-12,std::min(12,x))+12)/24.f;}
inline float layerCents(float x){return 100.f*(clamp(x)-.5f);}
inline double beatDivision(float rate){constexpr double beats[]={4,2,1,.5,1./3,.25,1./6,.125};return beats[lfoChoice(rate,8)];}
inline double lfoHz(float rate,float sync,double tempo){return sync>=.5f?tempo/60./beatDivision(rate):.1*std::pow(200.,clamp(rate));}
inline const char* lfoDivision(float rate){constexpr const char* names[]={"1/1","1/2","1/4","1/8","1/8T","1/16","1/16T","1/32"};return names[lfoChoice(rate,8)];}
inline float lfoWave(double phase,int shape){switch(shape){case 1:return float(1-std::abs(2*phase-1));case 2:return phase<.5?1.f:0.f;case 3:return float(1-phase);default:return float(.5-.5*std::cos(2*Pi*phase));}}
inline float filterEnvelope(float age,float a,float h,float d,float s){return age<a?age/std::max(a,.0001f):age<a+h?1.f:mix(1,s,clamp((age-a-h)/std::max(d,.0001f)));}
const char* paramName(int);
const char* paramUnit(int);
float paramPhysical(int,float);
float paramNormal(int,float);
std::array<float,ParamCount> defaults(const Patch&);
std::string paramDisplay(int,float);
struct Snapshot { Patch patch; std::array<float,ParamCount> params{}; uint32_t performance=UINT32_MAX; uint64_t scene=0; bool bassEnabled=false; std::vector<uint8_t> bassState; };
std::vector<uint8_t> encode(const Snapshot&);
bool decode(const void*,size_t,Snapshot&,std::string& error);

struct Compiled {
    Patch patch;
    // Each band uses a power-of-two harmonic cap; audio only reads these tables.
    std::array<std::array<std::array<float,Table>,Bands>,Frames> wave{};
    uint64_t generation=0;
};
void compilePatch(const Patch&,Compiled&);
struct Reference { Audio audio; uint64_t generation=0; };
// Three slots, one writer at a time. The audio reader never locks or allocates.
// Published storage and the pinned reader storage are never overwritten by the writer.
template<class T> class Triple {
    std::array<T,3> slots_{};
    std::atomic<int> published_{0},reader_{-1};
    mutable std::mutex writer_;
public:
    template<class F> void publish(F fn){
        std::lock_guard<std::mutex> l(writer_);
        int p=published_.load(),r=reader_.load(),i=0;
        while(i==p||i==r) ++i;
        fn(slots_[i]); published_.store(i);
    }
    template<class F> bool revise(F fn){
        std::lock_guard<std::mutex> l(writer_);
        int p=published_.load(),r=reader_.load(),i=0;
        while(i==p||i==r) ++i;
        if(!fn(slots_[i],slots_[p])) return false;
        published_.store(i); return true;
    }
    const T& pin(){ int i; do {i=published_.load();reader_.store(i);} while(i!=published_.load()); return slots_[i]; }
    void unpin(){reader_.store(-1);}
    template<class F> auto inspect(F fn) const -> decltype(fn(std::declval<const T&>())) {
        std::lock_guard<std::mutex> l(writer_); return fn(slots_[published_.load()]);
    }
};
struct Midi { int offset=0; uint8_t status=0,a=0,b=0; bool literal=false; uint32_t chordConfig=UINT32_MAX; };
struct Voice {
    bool active=false,releasing=false,held=false;
    int note=0,channel=0,trigger=0,delaySamples=0,arpRank=0,arpCount=1; float arpGain=1; bool literal=false; float velocity=0,env=0,relStart=0,age=0,relAge=0,lp=0,noiseLow=0,noiseHighLP=0;
    double phase=0,subPhase=0,lfoPhase=0; float lfoSmooth=0,lfoDepthSmooth=0,subSmooth=0; std::array<double,Partials> extraPhase{}; std::array<double,LayerCount> layerPhase{}; std::array<float,LayerCount> layerSmooth{}; std::array<double,LayerCount> beatPhase{}; std::array<float,LayerCount> beatGain{{1,1,1,1}}; float modelSmooth=1; float sv1=0,sv2=0,filterEnv=0,filterRelStart=0,filterRelAge=0; std::array<double,3> modPhase{}; std::array<float,2> modEnv{},modRelease{}; uint32_t rng=1; uint64_t serial=0;
};
class Engine {
    Triple<Compiled> patches_;
    Triple<Reference> refs_;
    std::atomic<uint64_t> patchCounter_{0},refCounter_{0};
    std::array<std::atomic<float>,ParamCount> params_{};
    std::array<Voice,Voices> voices_{};
    std::array<float,16> bend_{}; std::array<bool,16> sustainPedal_{};
    uint64_t serial_=0,seenPatch_=0,seenRef_=0;
    std::atomic<double> rate_{44100},tempo_{120};
    // Audio-thread only. Host PPQ applies at the beginning of each processing block.
    double hostBeat_=0, freeBeat_=0; bool hostBeatValid_=false;
    std::atomic<uint64_t> scene_{0}; std::atomic<int> performanceStep_{0};
    std::atomic<uint64_t> controlSeq_{0},reset_{0},previewReq_{0};
    uint64_t seenReset_=0,seenPreview_=0;
    std::atomic<unsigned> discardBefore_{0};
    bool preview_=false; double previewPos_=0;
    std::array<Midi,128> uiEvents_{};
    std::atomic<unsigned> uiHead_{0},uiTail_{0};
    std::atomic<float> meter_{0}; std::atomic<int> active_{0};
    std::array<std::atomic<uint32_t>,Voices> orbit_{};
    std::atomic<uint64_t> orbitReset_{0};
    std::atomic<bool> hasRef_{false};
    std::atomic<uint32_t> chordSettings_{chord::pack(chord::Settings{})};
    std::atomic<int> lastChordDegree_{-1},lastBuildRoot_{-1};
    // Audio-thread-owned roots in live Build mode; note-off ownership is
    // independent of the currently selected modifiers.
    struct BuildRoot {int velocity=0;chord::Notes notes{};};
    std::array<std::array<BuildRoot,128>,16> buildRoots_{};
    uint32_t seenBuildConfig_=UINT32_MAX;
    void refreshBuild();
    void handle(Midi);
    void startVoice(int note,int channel,int velocity,int trigger,bool literal,int rank=0,int count=1);
    // Allocate delay storage before entering the real-time audio thread.
    struct Fx {
        static constexpr size_t Size=1<<20, Mask=Size-1;
        std::vector<float> dl=std::vector<float>(Size),dr=std::vector<float>(Size);
        std::vector<float> cl=std::vector<float>(1<<15),cr=std::vector<float>(1<<15);
        std::vector<float> rl=std::vector<float>(1<<17),rr=std::vector<float>(1<<17);
        size_t cursor=0,valid=0; double phase=0;
        void reset(){cursor=0;valid=0;phase=0;}
        static float tap(const std::vector<float>& v,size_t cursor,size_t valid,double delay){size_t d=size_t(delay);if(d+1>=valid||d+1>=v.size())return 0;size_t mask=v.size()-1;return mix(v[(cursor-d)&mask],v[(cursor-d-1)&mask],float(delay-d));}
        void process(float*,float*,int,double,const std::array<float,ParamCount>&);
    } fx_;
    void allOff();
    void renderSpan(float*,float*,int,const Compiled&,const Reference&,double,const std::array<float,ParamCount>&);
public:
    Engine();
    void resetPatch();
    chord::Settings chordSettings() const{return chord::unpack(chordSettings_.load(std::memory_order_relaxed));}
    void setChordSettings(chord::Settings s){chordSettings_.store(chord::pack(s),std::memory_order_relaxed);lastChordDegree_.store(-1);}
    int lastBuildRoot()const{return lastBuildRoot_.load(std::memory_order_relaxed);}
    int lastChordDegree()const{return lastChordDegree_.load(std::memory_order_relaxed);}
    void setRate(double r){ if(std::isfinite(r)&&r>=8000&&r<=384000) rate_.store(r); }
    double rate() const{return rate_.load();}
    void setHostBeat(double ppq,bool valid){hostBeatValid_=valid&&std::isfinite(ppq);if(hostBeatValid_)hostBeat_=ppq;}
    void setTempo(double bpm){if(std::isfinite(bpm)&&bpm>=20&&bpm<=400)tempo_.store(bpm);}
    void set(int i,float v){if(i>=0&&i<ParamCount&&std::isfinite(v)) params_[i].store(clamp(v));}
    float get(int i) const{return i>=0&&i<ParamCount?params_[i].load():0;}
    void install(const Patch&,const std::array<float,ParamCount>* values=nullptr);
    Snapshot snapshot() const;
    bool editModel(ModelField,int frame,int index,float value);
    void setReference(Audio);
    void clearReference(){setReference(Audio{});}
    bool hasReference() const{return hasRef_.load();}
    void preview(){previewReq_.store(controlSeq_.fetch_add(1)+1);}
    void panic(){lastBuildRoot_.store(-1,std::memory_order_relaxed);lastChordDegree_.store(-1,std::memory_order_relaxed);discardBefore_.store(uiHead_.load(std::memory_order_acquire));reset_.store(controlSeq_.fetch_add(1)+1);}
    bool uiMidi(Midi);
    void render(float*,float*,int,const Midi* events=nullptr,int eventCount=0,Midi* mirrored=nullptr,int* mirrorCount=nullptr,int mirrorCapacity=0);
    int performanceStep()const{return performanceStep_.load(std::memory_order_relaxed);}
    performance::Settings performanceSettings()const{return performance::unpack(scene_.load(std::memory_order_relaxed));}
    void setPerformanceSettings(performance::Settings s){scene_.store(performance::pack(s),std::memory_order_relaxed);}
    float meter() const{return meter_.load();}
    int active() const{return active_.load();}
    std::array<OrbitVoice,Voices> orbitVoices() const{std::array<OrbitVoice,Voices> result{};auto epoch=reset_.load();if(orbitReset_.load(std::memory_order_acquire)!=epoch)return result;for(int i=0;i<Voices;++i)result[i]=unpackOrbitVoice(orbit_[i].load(std::memory_order_relaxed));if(reset_.load()!=epoch)return {};return result;}
};
}
