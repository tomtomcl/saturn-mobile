#include "saturn.hpp"
#include <chrono>
#include <complex>
#include <cstdio>
#include <fstream>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace saturn {
namespace {
struct Pitch { double hz=0, conf=0; };
Pitch pitchAt(const std::vector<float>& x,double sr,size_t center){
    // Decimated, DC-free normalized autocorrelation. First near-global maximum
    // avoids octave-down errors from repeating periods.
    int stride=std::max(1,int(sr/12000)); double fs=sr/stride;
    int n=std::min<int>(int(x.size()/stride),int(fs*.20));
    if(n<int(fs*.045))return {};
    size_t start=std::min(x.size()-size_t(n*stride),center>size_t(n*stride/2)?center-n*stride/2:0);
    std::vector<double> a(n); double mean=0;
    for(int i=0;i<n;++i){for(int j=0;j<stride;++j)a[i]+=x[start+i*stride+j]/double(stride);mean+=a[i];}
    mean/=n;for(auto& y:a)y-=mean;
    int lo=std::max(2,int(fs/1800)),hi=std::min(n/2,int(fs/35));
    std::vector<double> c(hi+2); double best=0;
    for(int k=lo-1;k<=hi+1;++k){double dot=0,e0=0,e1=0;for(int i=0;i<n-k;++i){dot+=a[i]*a[i+k];e0+=a[i]*a[i];e1+=a[i+k]*a[i+k];}c[k]=dot/std::sqrt(e0*e1+1e-20);if(k>=lo&&k<=hi)best=std::max(best,c[k]);}
    if(best<.30)return {};
    int chosen=0;for(int k=lo;k<=hi;++k)if(c[k]>=c[k-1]&&c[k]>c[k+1]&&c[k]>=std::max(.37,best*.90)){chosen=k;break;}
    if(!chosen)for(int k=lo;k<=hi;++k)if(c[k]>=best-1e-8){chosen=k;break;}
    if(!chosen)return {};
    double l=c[chosen-1],m=c[chosen],r=c[chosen+1],d=l-2*m+r;
    double frac=std::abs(d)>1e-10?std::max(-.5,std::min(.5,.5*(l-r)/d)):0;
    return {fs/(chosen+frac),m};
}
// Standard radix-2 FFT for discovering stable, non-integer spectral peaks.
void fft(std::vector<std::complex<double>>& a){
    int n=int(a.size());for(int i=1,j=0;i<n;++i){int bit=n>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j)std::swap(a[i],a[j]);}
    for(int len=2;len<=n;len<<=1){std::complex<double> w0=std::polar(1.,-2*Pi/len);for(int i=0;i<n;i+=len){std::complex<double> w=1;for(int j=0;j<len/2;++j){auto u=a[i+j],v=a[i+j+len/2]*w;a[i+j]=u+v;a[i+j+len/2]=u-v;w*=w0;}}}
}
struct Peak{double hz,mag;};
std::vector<Peak> peaks(const std::vector<float>& x,double sr,size_t center){
    constexpr int N=8192; int n=std::min<int>(x.size(),N);size_t st=std::min(x.size()-n,center>size_t(n/2)?center-n/2:0);
    std::vector<std::complex<double>> a(N);for(int i=0;i<n;++i)a[i]=double(x[st+i])*(.5-.5*std::cos(2*Pi*i/std::max(1,n-1)));fft(a);
    std::vector<Peak> out;for(int i=2;i<N/2-1;++i){double f=i*sr/N;if(f<35||f>15000)continue;double l=std::abs(a[i-1]),m=std::abs(a[i]),r=std::abs(a[i+1]);if(m<=l||m<r)continue;double dl=std::log(l+1e-12),dm=std::log(m+1e-12),dr=std::log(r+1e-12);double d=dl-2*dm+dr;double frac=std::abs(d)>1e-10?std::max(-.5,std::min(.5,.5*(dl-dr)/d)):0;out.push_back({(i+frac)*sr/N,m});}
    std::sort(out.begin(),out.end(),[](auto a,auto b){return a.mag>b.mag;});return out;
}
struct Envelope{float a,d,s,r;};
Envelope fitEnvelope(const std::vector<float>& rms,double hop,float duration){
    float mx=*std::max_element(rms.begin(),rms.end());if(mx<1e-8f)return {.01f,.2f,.5f,.15f};
    // Fit attack, decay and sustain against observed short-time RMS; optimize a
    // bounded grid around the measured peak, rather than copying a sample envelope.
    size_t peak=std::max_element(rms.begin(),rms.end())-rms.begin();
    float pa=clamp(float((peak+.5)*hop),.003f,2.f);
    std::array<float,9> aa{{.003f,.008f,.018f,.04f,.09f,.2f,clamp(pa*.5f,.003f,2.f),pa,clamp(pa*1.35f,.003f,2.f)}};
    std::array<float,11> dd{{.015f,.04f,.08f,.16f,.32f,.65f,1.2f,2.4f,4.f,clamp(duration-pa,.015f,4.f),clamp((duration-pa)*.5f,.015f,4.f)}};
    float best=1e30f;Envelope e{pa,.3f,.5f,.2f};
    for(float a:aa)for(float d:dd)for(int si=0;si<=20;++si){float s=si*.05f,loss=0;for(size_t i=0;i<rms.size();++i){float t=float((i+.5)*hop),v=t<a?t/a:mix(1,s,clamp((t-a)/d));float y=rms[i]/mx;float z=v-y;loss+=z*z*(.5f+.5f*y);}if(loss<best){best=loss;e.a=a;e.d=d;e.s=s;}}
    // Sample note-off is ambiguous; provide a short, editable inferred release.
    e.r=clamp(duration*.16f,.055f,.8f);return e;
}
struct Basis { int slot;double cs=0,sn=0,cc=0,ss=0,csdot=0;std::vector<float> c,s; };
Frame fitFrame(const std::vector<float>& x,double sr,size_t center,double root,const std::array<float,Partials>& ratios,bool harmonic,double& before,double& after){
    // At least 5 periods, but bounded for old laptop CPUs. All basis coefficients
    // are determined by iterative weighted least squares on the actual recording.
    int n=std::min<int>(x.size(),int(sr*std::max(.026,std::min(.14,5.5/root))));n=std::max(8,n);
    if(size_t(n)>x.size())n=int(x.size());size_t st=std::min(x.size()-n,center>size_t(n/2)?center-n/2:0);
    std::vector<float> weight(n),res(n),orig(n);double ws=0,mean=0;
    for(int i=0;i<n;++i){weight[i]=float(.5-.5*std::cos(2*Pi*i/std::max(1,n-1)));ws+=weight[i];mean+=weight[i]*x[st+i];}mean/=std::max(ws,1e-12);
    double energy=0;for(int i=0;i<n;++i){orig[i]=res[i]=float(x[st+i]-mean);energy+=weight[i]*res[i]*res[i];}
    std::vector<Basis> basis;basis.reserve(Harmonics+Partials);
    auto add=[&](int slot,double freq){if(freq<25||freq>sr*.45)return;Basis b;b.slot=slot;b.c.resize(n);b.s.resize(n);double co=1,si=0,dc=std::cos(2*Pi*freq/sr),ds=std::sin(2*Pi*freq/sr);for(int i=0;i<n;++i){b.c[i]=float(co);b.s[i]=float(si);b.cc+=weight[i]*co*co;b.ss+=weight[i]*si*si;b.csdot+=weight[i]*co*si;double nc=co*dc-si*ds;si=si*dc+co*ds;co=nc;}basis.push_back(std::move(b));};
    if(harmonic)for(int h=0;h<Harmonics;++h)add(h,root*(h+1));
    for(int j=0;j<Partials;++j)if(ratios[j]>0)add(Harmonics+j,root*ratios[j]);
    // First independent projections, then two residual-correction passes.
    // Each correction solves a 2x2 weighted least-squares problem.
    auto solve=[&](Basis& b,const std::vector<float>& signal){double c=0,s=0;for(int i=0;i<n;++i){c+=weight[i]*signal[i]*b.c[i];s+=weight[i]*signal[i]*b.s[i];}double det=b.cc*b.ss-b.csdot*b.csdot;if(det<1e-12)return std::array<double,2>{{0,0}};return std::array<double,2>{{(c*b.ss-s*b.csdot)/det,(s*b.cc-c*b.csdot)/det}};};
    for(auto& b:basis){auto d=solve(b,orig);b.cs=d[0];b.sn=d[1];for(int i=0;i<n;++i)res[i]-=float(d[0]*b.c[i]+d[1]*b.s[i]);}
    auto loss=[&](){double v=0;for(int i=0;i<n;++i)v+=weight[i]*res[i]*res[i];return v;};before+=loss();
    for(int pass=0;pass<2;++pass)for(auto& b:basis){auto d=solve(b,res);b.cs+=d[0];b.sn+=d[1];for(int i=0;i<n;++i)res[i]-=float(d[0]*b.c[i]+d[1]*b.s[i]);}
    after+=loss();Frame f;
    // Use normalized relative magnitudes; these are oscillator parameters, not
    // original PCM. Residual is reduced to three stochastic noise-band energies.
    double rms=std::sqrt(energy/std::max(ws,1e-12));if(rms<.0003)return f;
    for(auto& b:basis){float a=clamp(float(std::hypot(b.cs,b.sn)/rms),0,2.5f);if(b.slot<Harmonics)f.amp[b.slot]=a;else f.extra[b.slot-Harmonics]=a;}
    double low=0,high=0,elo=0,emid=0,ehi=0;double al=1-std::exp(-2*Pi*400/sr),ah=1-std::exp(-2*Pi*3500/sr);
    for(int i=0;i<n;++i){double v=res[i];low+=al*(v-low);high+=ah*(v-high);elo+=weight[i]*low*low;emid+=weight[i]*(high-low)*(high-low);ehi+=weight[i]*(v-high)*(v-high);}
    f.noise[0]=clamp(float(std::sqrt(elo/ws)/rms),0,1.5f);f.noise[1]=clamp(float(std::sqrt(emid/ws)/rms),0,1.5f);f.noise[2]=clamp(float(std::sqrt(ehi/ws)/rms),0,1.5f);
    return f;
}
}
Analysis reconstruct(const Audio& audio,const std::string& name){
    auto t0=std::chrono::steady_clock::now();double sr=audio.rate;
    if(!std::isfinite(sr)||sr<8000||sr>192000||audio.mono.size()<size_t(sr*.045))throw std::runtime_error("Use an audio clip at least 45 ms long (8-192 kHz).");
    size_t maxN=std::min(audio.mono.size(),size_t(sr*8));std::vector<float> x(maxN);double dc=0;float peak=0;for(size_t i=0;i<maxN;++i){float v=audio.mono[i];if(!std::isfinite(v))v=0;x[i]=clamp(v,-4,4);dc+=x[i];}dc/=maxN;for(auto& v:x){v-=float(dc);peak=std::max(peak,std::abs(v));}if(peak<.0005f)throw std::runtime_error("No audible sound found in the clip.");for(auto& v:x)v/=peak;
    int hop=std::max(1,int(sr*.005));std::vector<float> rms;for(size_t i=0;i<x.size();i+=hop){double e=0;size_t end=std::min(x.size(),i+hop);for(size_t j=i;j<end;++j)e+=x[j]*x[j];rms.push_back(float(std::sqrt(e/(end-i))));}
    float mx=*std::max_element(rms.begin(),rms.end());size_t first=0,last=rms.size()-1;while(first<last&&rms[first]<mx*.025f)++first;while(last>first&&rms[last]<mx*.025f)--last;
    size_t st=first*hop,en=std::min(x.size(),(last+1)*hop);if(en-st<size_t(sr*.045))throw std::runtime_error("The audible part is too short for this version.");x=std::vector<float>(x.begin()+st,x.begin()+en);rms=std::vector<float>(rms.begin()+first,rms.begin()+last+1);
    size_t loud=(std::max_element(rms.begin(),rms.end())-rms.begin())*hop+hop/2;Pitch best;
    for(size_t c:{std::min(x.size()-1,loud),x.size()/4,x.size()/2}){auto p=pitchAt(x,sr,c);if(p.conf>best.conf)best=p;}
    auto pk=peaks(x,sr,loud);bool pitched=best.conf>=.63&&best.hz>=35&&best.hz<=1800;
    // Refine correlation estimate using a nearby strong FFT harmonic.
    if(pitched&&!pk.empty()){double sum=0,w=0;for(auto q:pk){int h=int(std::round(q.hz/best.hz));if(h<1||h>16||std::abs(q.hz/h-best.hz)>std::max(1.2,best.hz*.012))continue;double wt=q.mag*q.mag;sum+=wt*q.hz/h;w+=wt;}if(w>0)best.hz=sum/w;}
    double root=pitched?best.hz:(!pk.empty()?std::max(35.,std::min(1800.,pk[0].hz)):261.6256);
    Analysis result;auto& p=result.patch;p.name=name.empty()?"New Orbit":name.substr(0,120);p.root=float(root);p.confidence=float(clamp(float(best.conf)));p.duration=float(x.size()/sr);result.pitched=pitched;
    // Only isolated prominent non-harmonic peaks become extra oscillators.
    // Broadband noise is deliberately not misrepresented as dozens of tones.
    int extra=0;if(!pk.empty()){double floor=0;int n=std::min<int>(pk.size(),60);for(int i=n/2;i<n;++i)floor+=pk[i].mag;floor/=std::max(1,n-n/2);for(auto q:pk){if(extra==Partials||q.mag<pk[0].mag*.065||q.mag<floor*3.5)break;double ratio=q.hz/root;if(ratio<.20||ratio>64)continue;int near=int(std::round(ratio));if(pitched&&near>=1&&near<=Harmonics&&std::abs(q.hz-near*root)<std::max(sr/8192.*2.,root*.035))continue;bool dup=false;for(int j=0;j<extra;++j)if(std::abs(p.ratios[j]-ratio)*root<sr/8192.*2.5)dup=true;if(!dup)p.ratios[extra++]=float(ratio);}}
    if(!pitched&&extra==0&&!pk.empty()&&best.conf>.30)p.ratios[0]=1;
    auto e=fitEnvelope(rms,double(hop)/sr,p.duration);p.attack=e.a;p.decay=e.d;p.sustain=e.s;p.release=e.r;
    for(int i=0;i<Frames;++i){size_t center=std::min(x.size()-1,size_t(frameTime(i)*(x.size()-1)));p.frames[i]=fitFrame(x,sr,center,root,p.ratios,pitched,result.fitBefore,result.fitAfter);}
    // Avoid freezing a silent analysis window at note sustain.
    auto strength=[](const Frame& f){double s=0;for(auto a:f.amp)s+=a*a;for(auto a:f.extra)s+=a*a;for(auto a:f.noise)s+=a*a;return s;};
    for(int i=0;i<Frames;++i)if(strength(p.frames[i])<1e-5){int j=i-1;while(j>=0&&strength(p.frames[j])<1e-5)--j;if(j>=0)p.frames[i]=p.frames[j];else for(int k=i+1;k<Frames;++k)if(strength(p.frames[k])>=1e-5){p.frames[i]=p.frames[k];break;}}
    result.seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();return result;
}
// A clean, playable starting point, independent of any imported recording.
Patch factoryPatch(){Patch p;p.name="Init Patch";p.attack=.005f;p.decay=.2f;p.sustain=1.f;p.release=.15f;p.duration=1.f;for(auto& f:p.frames)f.amp[0]=.85f;return p;}
const char* paramName(int i){static const char* n[]={"Gain","Attack","Decay","Sustain","Release","Bright","Texture","Motion","Drift","LfoRate","Depth","Shape","Sync","Target","Sub","A Level","A Wave","A Oct","A Fine","B Level","B Wave","B Oct","B Fine","Model","C Level","C Wave","C Oct","C Fine","D Level","D Wave","D Oct","D Fine","F Mode","F Cut","F Res","F Env","F Att","F Hold","F Dec","F Sus","F Rel","F Key","A Semi","B Semi","C Semi","D Semi","Engine","FM Index","EP Decay","EP Hard","EP Pick","E3 A","E3 D","E3 S","E3 R","E4 A","E4 D","E4 S","E4 R","L2 Rate","L2 Shape","L2 Sync","L2 Depth","L3 Rate","L3 Shape","L3 Sync","L3 Depth","L4 Rate","L4 Shape","L4 Sync","L4 Depth","M1 Src","M1 Dst","M1 Amt","M2 Src","M2 Dst","M2 Amt","M3 Src","M3 Dst","M3 Amt","M4 Src","M4 Dst","M4 Amt","M5 Src","M5 Dst","M5 Amt","M6 Src","M6 Dst","M6 Amt","M7 Src","M7 Dst","M7 Amt","M8 Src","M8 Dst","M8 Amt","Drive","Cho Mix","ChoRate","ChoDepth","Dly Mix","DlyTime","Dly Feed","Rev Mix","Rev Dec","A Width","B Width","C Width","D Width","VA Drift","VA Drive","A Beat","A Pulse","A Shape","B Beat","B Pulse","B Shape","C Beat","C Pulse","C Shape","D Beat","D Pulse","D Shape","A Clock","A Hz","B Clock","B Hz","C Clock","C Hz","D Clock","D Hz"};static_assert(sizeof(n)/sizeof(*n)==ParamCount);return i>=0&&i<ParamCount?n[i]:"";}
const char* paramUnit(int i){if(i>=OscARate&&i<=OscDRate&&(i-OscARate)%2==0)return "Hz";return i==Attack||i==Decay||i==Release||i==FilterAttack||i==FilterHold||i==FilterDecay||i==FilterRelease?"s":i==Brightness||i==FilterCutoff?"Hz":(i==Drift||i==OscAFine||i==OscBFine||i==OscCFine||i==OscDFine)?"ct":i==Motion?"x":i==LfoRate?"Hz":i==FilterEnvAmount?"oct":"";}
float paramPhysical(int i,float v){v=clamp(v);if(i>=OscARate&&i<=OscDRate&&(i-OscARate)%2==0)return float(lfoHz(v,0,120));if(i>=Env3A&&i<=Env4R){int k=(i-Env3A)%4;return k==0?.002f*std::pow(1000.f,v):k==2?v:.01f*std::pow(400.f,v);}if(i>=Lfo2Rate&&i<=Lfo4Depth&&(i-Lfo2Rate)%4==0)return float(lfoHz(v,0,120));if(i>=Mod1Source&&i<=Mod8Amount&&(i-Mod1Source)%3==2)return 2*v-1;if(i>=PulseWidthA&&i<=PulseWidthD)return .05f+.9f*v;if(i==AnalogDrift)return 18*v;if(i==FmIndex)return 6*v;if(i==EPDecay)return .25f*std::pow(32.f,v);if(i==ChorusRate)return .1f*std::pow(50.f,v);if(i==DelayTime)return .04f*std::pow(30.f,v);if(i==ReverbDecay)return .15f*std::pow(20.f,v);switch(i){case Attack:case FilterAttack:return .002f*std::pow(1000.f,v);case Decay:case Release:case FilterDecay:case FilterRelease:return .01f*std::pow(400.f,v);case FilterHold:return 2*v*v;case FilterCutoff:return 20.f*std::pow(1000.f,v);case FilterResonance:return .5f*std::pow(24.f,v);case FilterEnvAmount:return 8.f*(v-.5f);case Brightness:return 120.f*std::pow(180.f,v);case Texture:return v*2;case Motion:return std::pow(16.f,v-.5f);case Drift:return v*30;case LfoRate:return float(lfoHz(v,0,120));default:return v;}}
float paramNormal(int i,float x){if(i>=OscARate&&i<=OscDRate&&(i-OscARate)%2==0)return clamp(std::log(std::max(.1f,x)/.1f)/std::log(200.f));switch(i){case Attack:case FilterAttack:return clamp(std::log(std::max(.002f,x)/.002f)/std::log(1000.f));case Decay:case Release:case FilterDecay:case FilterRelease:return clamp(std::log(std::max(.01f,x)/.01f)/std::log(400.f));case FilterHold:return std::sqrt(clamp(x/2));case FilterCutoff:return clamp(std::log(std::max(20.f,x)/20.f)/std::log(1000.f));case FilterResonance:return clamp(std::log(std::max(.5f,x)/.5f)/std::log(24.f));case FilterEnvAmount:return clamp(.5f+x/8);case Brightness:return clamp(std::log(std::max(120.f,x)/120.f)/std::log(180.f));case Texture:return clamp(x/2);case Motion:return clamp(.5f+std::log(std::max(.25f,x))/std::log(16.f));case Drift:return clamp(x/30);case LfoRate:return clamp(std::log(std::max(.1f,x)/.1f)/std::log(200.f));default:return clamp(x);}}
std::array<float,ParamCount> defaults(const Patch& p){std::array<float,ParamCount> a={{.72f,paramNormal(Attack,p.attack),paramNormal(Decay,p.decay),clamp(p.sustain),paramNormal(Release,p.release),1,.5f,.5f,0,DefaultLfoRate,0,0,0,0,0,0,0,layerOctaveNormal(0),.5f,0,0,layerOctaveNormal(0),.5f,1,0,0,layerOctaveNormal(0),.5f,0,0,layerOctaveNormal(0),.5f,0,paramNormal(FilterCutoff,1200),paramNormal(FilterResonance,.7071f),.5f,paramNormal(FilterAttack,.005f),0,paramNormal(FilterDecay,.25f),.35f,paramNormal(FilterRelease,.2f),0,.5f,.5f,.5f,.5f}};a[FmIndex]=.35f;a[EPDecay]=.55f;a[EPHardness]=.4f;a[EPPickup]=.5f;for(int e=0;e<2;++e){a[extraEnv(e,0)]=.15f;a[extraEnv(e,1)]=.5f;a[extraEnv(e,2)]=.5f;a[extraEnv(e,3)]=.4f;}for(int l=0;l<3;++l){a[extraLfo(l,0)]=.5f;a[extraLfo(l,3)]=1.f;}for(int m=0;m<8;++m)a[modAmount(m)]=.5f;a[ChorusRate]=.35f;a[ChorusDepth]=.5f;a[DelayTime]=.5f;a[DelayFeedback]=.35f;a[ReverbDecay]=.5f;for(int j=0;j<4;++j){a[PulseWidthA+j]=.5f;a[oscBeat(j,0)]=3.f/7;a[oscBeat(j,1)]=0;a[oscBeat(j,2)]=0;a[oscClock(j)]=1;a[oscFreeRate(j)]=paramNormal(oscFreeRate(j),4.f);}return a;}
std::string paramDisplay(int i,float v){if(i>=OscAClock&&i<ParamCount){if((i-OscAClock)%2==0)return v>=.5f?"BPM Sync":"Free";char hz[32];std::snprintf(hz,sizeof hz,"%.2f",paramPhysical(i,v));return hz;}if(i>=OscABeat&&i<BeatParamCount){int k=(i-OscABeat)%3;if(k==0)return lfoDivision(v);if(k==2)return std::array<const char*,4>{"Sine","Tri","Pulse","Ramp"}[lfoChoice(v,4)];}char b[32];float x=paramPhysical(i,v);if(i>=PulseWidthA&&i<=PulseWidthD){std::snprintf(b,sizeof b,"%.0f%%",100*x);return b;}if(i==AnalogDrift){std::snprintf(b,sizeof b,"%.1f ct",x);return b;}if(i==SynthMode)return std::array<const char*,3>{"Analog","FM","E Piano"}[lfoChoice(v,3)];if(i>=Mod1Source&&i<=Mod8Amount){int k=(i-Mod1Source)%3;if(k==0)return sourceName(lfoChoice(v,ModSources));if(k==1)return targetName(lfoChoice(v,ModTargets));std::snprintf(b,sizeof b,"%+.0f%%",100*x);return b;}if(i>=Lfo2Rate&&i<=Lfo4Depth){int k=(i-Lfo2Rate)%4;if(k==1)return std::array<const char*,4>{"Sine","Tri","Pulse","Ramp"}[lfoChoice(v,4)];if(k==2)return v>=.5f?"BPM":"Free";if(k==0){std::snprintf(b,sizeof b,"%.2f",x);return b;}}if(i>=Env3A&&i<=Env4R&&(i-Env3A)%4!=2){std::snprintf(b,sizeof b,"%.3f",x);return b;}if(i==FmIndex||i==EPDecay||i==ChorusRate||i==DelayTime||i==ReverbDecay){std::snprintf(b,sizeof b,"%.2f",x);return b;}if(i==OscAWave||i==OscBWave||i==OscCWave||i==OscDWave)return std::array<const char*,4>{"Sine","Tri","Square","Saw"}[lfoChoice(v,4)];if(i==OscAOctave||i==OscBOctave||i==OscCOctave||i==OscDOctave){std::snprintf(b,sizeof b,"%+d",layerOctave(v));return b;}if(i==OscAFine||i==OscBFine||i==OscCFine||i==OscDFine){std::snprintf(b,sizeof b,"%+.0f",layerCents(v));return b;}if(i>=OscASemi&&i<=OscDSemi){std::snprintf(b,sizeof b,"%+d",layerSemi(v));return b;}if(i==FilterMode)return std::array<const char*,5>{"Legacy","LP12","HP12","BP12","Notch"}[lfoChoice(v,5)];if(i==FilterEnvAmount){std::snprintf(b,sizeof b,"%+.2f",x);return b;}if(i==FilterResonance){std::snprintf(b,sizeof b,"%.2f",x);return b;}if(i==LfoShape)return std::array<const char*,4>{"Sine","Tri","Pulse","Ramp"}[lfoChoice(v,4)];if(i==LfoSync)return v>=.5f?"BPM":"Free";if(i==LfoTarget)return std::array<const char*,3>{"Filter","Amp","Both"}[lfoChoice(v,3)];if(i==LfoRate){std::snprintf(b,sizeof b,"%.2f",x);return b;}if(i==Attack||i==Decay||i==Release||i==FilterAttack||i==FilterHold||i==FilterDecay||i==FilterRelease)std::snprintf(b,sizeof b,"%.3f",x);else if(i==Brightness||i==Drift||i==FilterCutoff)std::snprintf(b,sizeof b,"%.0f",x);else if(i==Motion||i==Texture)std::snprintf(b,sizeof b,"%.2f",x);else std::snprintf(b,sizeof b,"%.0f%%",100*x);return b;}

namespace {
using SineTableBasis=std::array<std::array<float,Table>,Harmonics>;
const SineTableBasis& sineBasis(){static const SineTableBasis basis=[](){SineTableBasis w{};for(int h=0;h<Harmonics;++h)for(int k=0;k<Table;++k)w[h][k]=float(std::sin(2*Pi*(h+1)*k/Table));return w;}();return basis;}
// Independent band-limited oscillator tables, initialized off the audio thread.
using LayerTables=std::array<std::array<std::array<float,Table>,Bands>,4>;
const LayerTables& layerTables(){static const LayerTables tables=[](){LayerTables w{};const auto& basis=sineBasis();for(int shape=0;shape<4;++shape)for(int b=0;b<Bands;++b){int cap=std::min(Harmonics,1<<b);for(int h=1;h<=cap;++h){double a=0;if(shape==0)a=h==1?1:0;else if(shape==1)a=h%2?8/(Pi*Pi*h*h)*(h%4==1?1:-1):0;else if(shape==2)a=h%2?4/(Pi*h):0;else a=2/(Pi*h)*(h%2?1:-1);for(int k=0;k<Table;++k)w[shape][b][k]+=float(a)*basis[h-1][k];}}return w;}();return tables;}
inline int bandFor(double f,double sr){int cap=std::max(1,int(sr*.44/f)),b=0;while(b+1<Bands&&std::min(Harmonics,1<<(b+1))<=cap&&std::min(Harmonics,1<<b)<Harmonics)++b;return b;}
inline float layerRead(const std::array<float,Table>& w,double phase){double x=phase*Table;int k=int(x)&(Table-1);return mix(w[k],w[(k+1)&(Table-1)],float(x-std::floor(x)));}
void compileFrame(Compiled& out,int f){const auto& basis=sineBasis();std::array<float,Table> w{};for(int band=0;band<Bands;++band){int cap=std::min(Harmonics,1<<band),prev=band?std::min(Harmonics,1<<(band-1)):0;for(int h=prev;h<cap;++h){float a=out.patch.frames[f].amp[h];for(int k=0;k<Table;++k)w[k]+=a*basis[h][k];}out.wave[f][band]=w;}}
}
void compilePatch(const Patch& p,Compiled& out){out.patch=p;for(int f=0;f<Frames;++f)compileFrame(out,f);}
bool editPatch(Patch& p,ModelField field,int frame,int index,float value){
    if(!std::isfinite(value)||frame< -1||frame>=Frames)return false;
    if(field==ModelField::Duration){if(index!=0)return false;p.duration=clamp(value,.045f,8.f);return true;}
    if(field==ModelField::PartialRatio){if(index<0||index>=Partials)return false;p.ratios[index]=clamp(value,0,64);return true;}
    int count=field==ModelField::Harmonic?Harmonics:field==ModelField::PartialLevel?Partials:field==ModelField::Noise?3:0;
    if(index<0||index>=count)return false;
    for(int f=0;f<Frames;++f){if(frame!=-1&&f!=frame)continue;auto& v=p.frames[f];if(field==ModelField::Harmonic)v.amp[index]=clamp(value,0,2.5f);else if(field==ModelField::PartialLevel)v.extra[index]=clamp(value,0,2.5f);else v.noise[index]=clamp(value,0,1.5f);}
    return true;
}
Engine::Engine(){(void)layerTables();for(auto& v:orbit_)v.store(0,std::memory_order_relaxed);install(factoryPatch());}
void Engine::resetPatch(){install(factoryPatch());clearReference();}
void Engine::install(const Patch& p,const std::array<float,ParamCount>* values){patches_.publish([&](Compiled& c){compilePatch(p,c);c.generation=++patchCounter_;});auto v=values?*values:defaults(p);for(int i=0;i<ParamCount;++i)set(i,v[i]);panic();}
bool Engine::editModel(ModelField field,int frame,int index,float value){
    return patches_.revise([&](Compiled& next,const Compiled& old){
        Patch p=old.patch;if(!editPatch(p,field,frame,index,value))return false;
        next=old;next.patch=std::move(p);
        if(field==ModelField::Harmonic){if(frame==-1){for(int f=0;f<Frames;++f)compileFrame(next,f);}else compileFrame(next,frame);}
        // Deliberately retain generation: editing a patch does not kill held MIDI notes.
        return true;
    });
}
Snapshot Engine::snapshot() const{Snapshot s;s.patch=patches_.inspect([](const Compiled& c){return c.patch;});for(int i=0;i<ParamCount;++i)s.params[i]=get(i);return s;}
void Engine::setReference(Audio a){hasRef_.store(!a.mono.empty());refs_.publish([&](Reference& r){r.audio=std::move(a);r.generation=++refCounter_;});}
bool Engine::uiMidi(Midi m){unsigned h=uiHead_.load(std::memory_order_relaxed),t=uiTail_.load(std::memory_order_acquire);if(h-t>=uiEvents_.size()){panic();return false;}uiEvents_[h%uiEvents_.size()]=m;uiHead_.store(h+1,std::memory_order_release);return true;}
void Engine::allOff(){for(auto& channel:buildRoots_)for(auto& root:channel)root=BuildRoot{};seenBuildConfig_=UINT32_MAX;fx_.reset();for(auto& v:voices_)v=Voice{};bend_.fill(0);sustainPedal_.fill(false);preview_=false;}
void Engine::startVoice(int n,int ch,int b,int trigger,bool literal,int rank,int count){Voice* v=nullptr;for(auto& a:voices_)if(!a.active){v=&a;break;}if(!v)v=&*std::min_element(voices_.begin(),voices_.end(),[](auto& a,auto& b){return a.serial<b.serial;});*v=Voice{};v->active=true;v->held=true;v->note=n;v->channel=ch;v->trigger=trigger;v->literal=literal;v->velocity=std::sqrt(b/127.f);v->serial=++serial_;v->rng=uint32_t(v->serial*2654435761u)|1;v->lfoSmooth=lfoWave(0,lfoChoice(get(LfoShape),4));v->lfoDepthSmooth=get(LfoDepth);v->subSmooth=get(SubLevel);v->layerSmooth={get(OscALevel),get(OscBLevel),get(OscCLevel),get(OscDLevel)};v->modelSmooth=get(ModelLevel);v->arpRank=rank;v->arpCount=count;auto perf=performanceSettings();if(!literal){v->delaySamples=performance::delay(perf,rank,n,rate());v->arpGain=(perf.arp||perf.pattern)?0:1;v->velocity*=1.f-.25f*(perf.harp/127.f)*rank/std::max(1,count-1);}}
void Engine::refreshBuild(){
    auto config=chordSettings();uint32_t packed=chord::pack(config);
    if(packed==seenBuildConfig_)return;
    seenBuildConfig_=packed;
    for(int ch=0;ch<16;++ch)for(int root=0;root<128;++root){auto& held=buildRoots_[ch][root];if(!held.velocity)continue;
        if(!chord::expands(config,root)){held=BuildRoot{};continue;}
        auto next=chord::build(config,root);
        // Release removed notes, retain common notes without restarting envelopes.
        for(auto& v:voices_)if(v.active&&v.held&&!v.literal&&v.channel==ch&&v.trigger==root&&!chord::contains(next,v.note)){
            v.held=false;v.releasing=true;v.relStart=v.env;v.relAge=0;v.filterRelStart=v.filterEnv;v.filterRelAge=0;v.modRelease=v.modEnv;
        }
        for(int j=0;j<next.count;++j)if(!chord::contains(held.notes,next.pitch[j]))startVoice(next.pitch[j],ch,held.velocity,root,false,j,next.count);
        for(auto& v:voices_)if(v.active&&v.held&&!v.literal&&v.channel==ch&&v.trigger==root)for(int j=0;j<next.count;++j)if(v.note==next.pitch[j]){v.arpRank=j;v.arpCount=next.count;}
        held.notes=next;
    }
}
void Engine::handle(Midi m){int kind=m.status&0xf0,ch=m.status&15,n=m.a&127,b=m.b&127;
    if(kind==0x90&&b){auto config=m.chordConfig==UINT32_MAX?chordSettings():chord::unpack(m.chordConfig);
        if(!m.literal&&chord::liveBuilder(config.mode)){auto live=chordSettings();if(chord::liveBuilder(live.mode))config=live;}
        auto notes=chord::map(config,n,m.literal);
        if(!m.literal&&chord::expands(config,n)){auto& root=buildRoots_[ch][n];root={b,notes};lastBuildRoot_.store(n,std::memory_order_relaxed);}if(notes.degree>=0)lastChordDegree_.store(notes.degree,std::memory_order_relaxed);for(int j=0;j<notes.count;++j)startVoice(notes.pitch[j],ch,b,n,m.literal,j,notes.count);}
    else if(kind==0x80||(kind==0x90&&!b)){if(!m.literal)buildRoots_[ch][n]=BuildRoot{};for(auto& v:voices_)if(v.active&&v.trigger==n&&v.channel==ch&&v.literal==m.literal&&v.held){v.held=false;if(!sustainPedal_[ch]){v.releasing=true;v.relStart=v.env;v.relAge=0;v.filterRelStart=v.filterEnv;v.filterRelAge=0;v.modRelease=v.modEnv;}}}
    else if(kind==0xe0)bend_[ch]=((n+(b<<7))-8192)/8192.f*2;
    else if(kind==0xb0&&n==64){bool on=b>=64;if(sustainPedal_[ch]&&!on)for(auto& v:voices_)if(v.active&&v.channel==ch&&!v.held&&!v.releasing){v.releasing=true;v.relStart=v.env;v.relAge=0;v.filterRelStart=v.filterEnv;v.filterRelAge=0;v.modRelease=v.modEnv;}sustainPedal_[ch]=on;}
    else if(kind==0xb0&&(n==120||n==123)){for(auto& root:buildRoots_[ch])root=BuildRoot{};for(auto& v:voices_)if(v.channel==ch)v=Voice{};sustainPedal_[ch]=false;}
}
void Engine::renderSpan(float* l,float* r,int n,const Compiled& c,const Reference& ref,double sr,const std::array<float,ParamCount>& p){
    if(n<=0)return;const Patch& patch=c.patch;float dt=1.f/float(sr);float attack=paramPhysical(Attack,p[Attack]),decay=paramPhysical(Decay,p[Decay]),sustain=p[Sustain],release=paramPhysical(Release,p[Release]);float motion=paramPhysical(Motion,p[Motion]),texture=paramPhysical(Texture,p[Texture]),drift=paramPhysical(Drift,p[Drift]);float filter=1-std::exp(float(-2*Pi)*std::min(paramPhysical(Brightness,p[Brightness]),float(sr*.45))*dt);float loA=1-std::exp(float(-2*Pi)*400*dt),hiA=1-std::exp(float(-2*Pi)*3500*dt);float gain=p[Gain]*.25f;
    const float smoothing=1-std::exp(-dt/.0025f);const double lfoStep=lfoHz(p[LfoRate],p[LfoSync],tempo_.load())/sr;
    const int shape=lfoChoice(p[LfoShape],4),target=lfoChoice(p[LfoTarget],3);
    const double beatStep=tempo_.load()/60./sr;const double sceneBeat=hostBeatValid_?hostBeat_:freeBeat_;const auto perf=performanceSettings();
    double divisions[4],pulseSteps[4];bool pulseSync[4];int beatShapes[4];float beatDepths[4];for(int j=0;j<4;++j){divisions[j]=beatDivision(p[oscBeat(j,0)]);pulseSync[j]=p[oscClock(j)]>=.5f;pulseSteps[j]=pulseSync[j]?beatStep/divisions[j]:lfoHz(p[oscFreeRate(j)],0,120)/sr;beatDepths[j]=p[oscBeat(j,1)];beatShapes[j]=lfoChoice(p[oscBeat(j,2)],4);}

    const int filterMode=lfoChoice(p[FilterMode],5), engineMode=lfoChoice(p[SynthMode],3);
    struct Route{int src,dst;float amount;};std::array<Route,8> routes{};int nr=0;for(int m=0;m<8;++m){int src=lfoChoice(p[modSource(m)],ModSources);float amt=2*p[modAmount(m)]-1;if(src&&std::abs(amt)>1e-6f)routes[nr++]={src,lfoChoice(p[modTarget(m)],ModTargets),amt};}
    std::array<double,3> modStep{};std::array<int,3> modShape{};for(int j=0;j<3;++j){modStep[j]=lfoHz(p[extraLfo(j,0)],p[extraLfo(j,2)],tempo_.load())/sr;modShape[j]=lfoChoice(p[extraLfo(j,1)],4);}
    float ea[2],ed[2],es[2],er[2];for(int j=0;j<2;++j){ea[j]=paramPhysical(extraEnv(j,0),p[extraEnv(j,0)]);ed[j]=paramPhysical(extraEnv(j,1),p[extraEnv(j,1)]);es[j]=p[extraEnv(j,2)];er[j]=paramPhysical(extraEnv(j,3),p[extraEnv(j,3)]);}
    const float epTau=paramPhysical(EPDecay,p[EPDecay]),fmIndex=paramPhysical(FmIndex,p[FmIndex]);
    const float filterA=paramPhysical(FilterAttack,p[FilterAttack]),filterH=paramPhysical(FilterHold,p[FilterHold]),filterD=paramPhysical(FilterDecay,p[FilterDecay]),filterS=p[FilterSustain],filterR=paramPhysical(FilterRelease,p[FilterRelease]);
    const float envAmt=paramPhysical(FilterEnvAmount,p[FilterEnvAmount]),resK=1.f/paramPhysical(FilterResonance,p[FilterResonance]);
    // Log frequency table for the topology-preserving state-variable filter.
    // The table is rate-dependent; use interpolation per sample, without tan() in voice loop.
    std::array<float,257> svTable{};const float maxCut=std::min(20000.f,float(sr*.44)),rangeOct=float(std::log2(maxCut/20.f));
    if(filterMode)for(int j=0;j<=256;++j)svTable[j]=float(std::tan(Pi*(20.*std::pow(2.,rangeOct*j/256.))/sr));
    const float cutoffOct=float(std::log2(paramPhysical(FilterCutoff,p[FilterCutoff])/20.f));

    // Map the wobble to a logarithmic cutoff range. Table interpolation keeps exponentials out of the per-voice loop.
    std::array<float,129> cutoffTable{};const bool filterMod=target!=1;
    if(filterMod&&(p[LfoDepth]>0||std::any_of(voices_.begin(),voices_.end(),[](const Voice& v){return v.active&&v.lfoDepthSmooth>1e-6f;}))){const float ceiling=std::min(paramPhysical(Brightness,p[Brightness]),float(sr*.45)),floor=std::min(45.f,ceiling);for(int j=0;j<129;++j){float hz=floor*std::pow(ceiling/floor,j/128.f);cutoffTable[j]=1-std::exp(float(-2*Pi)*hz*dt);}}
    for(auto& v:voices_){if(!v.active)continue;double f=midiHz(v.note)*std::pow(2.,bend_[v.channel]/12.);int maxH=std::max(1,int(sr*.44/f/(!v.literal&&perf.arp&&perf.octave?2.:1.)));int band=0;while(band+1<Bands&&std::min(Harmonics,1<<(band+1))<=maxH&&std::min(Harmonics,1<<band)<Harmonics)++band;
        const int levels[]={OscALevel,OscBLevel,OscCLevel,OscDLevel},waves[]={OscAWave,OscBWave,OscCWave,OscDWave},octaves[]={OscAOctave,OscBOctave,OscCOctave,OscDOctave},fines[]={OscAFine,OscBFine,OscCFine,OscDFine},semis[]={OscASemi,OscBSemi,OscCSemi,OscDSemi};
        std::array<double,LayerCount> layerStep{};std::array<const std::array<float,Table>*,LayerCount> tables{},sawTables{};
        for(int j=0;j<LayerCount;++j){double hz=f*std::pow(2.,layerOctave(p[octaves[j]])+layerSemi(p[semis[j]])/12.+layerCents(p[fines[j]])/1200.);layerStep[j]=hz/sr;if(hz<sr*.44){int b=bandFor(hz,sr);tables[j]=&layerTables()[lfoChoice(p[waves[j]],4)][b];if(lfoChoice(p[waves[j]],4)==2)sawTables[j]=&layerTables()[3][b];}}
        for(int i=0;i<n;++i){if(v.delaySamples>0){if(v.releasing){v.active=false;break;}--v.delaySamples;continue;}if(v.releasing){v.relAge+=dt;v.env=v.relStart*std::max(0.f,1-v.relAge/release);if(v.env<=1e-5f){v.active=false;break;}}else{v.env=v.age<attack?v.age/attack:mix(1,sustain,clamp((v.age-attack)/decay));}
            std::array<float,ModTargets> mod{};
            if(nr){float src[ModSources]={0,v.env,v.filterEnv,0,0,2*lfoWave(v.lfoPhase,shape)-1,0,0,0,v.velocity,clamp((v.note-60)/36.f,-1,1)};
                for(int j=0;j<2;++j){v.modEnv[j]=v.releasing?v.modRelease[j]*std::max(0.f,1-v.relAge/er[j]):filterEnvelope(v.age,ea[j],0,ed[j],es[j]);src[3+j]=v.modEnv[j];}
                for(int j=0;j<3;++j){src[6+j]=(2*lfoWave(v.modPhase[j],modShape[j])-1)*p[extraLfo(j,3)];v.modPhase[j]+=modStep[j];v.modPhase[j]-=std::floor(v.modPhase[j]);}
                for(int j=0;j<nr;++j)mod[routes[j].dst]+=src[routes[j].src]*routes[j].amount;
            }
            const double perfPos=sceneBeat+i*beatStep;const double pitchMod=(nr?std::exp2(clamp(mod[0],-2,2)*2./12.):1.)*(!v.literal?performance::pitch(perf,v.arpCount,perfPos):1.);
            float pos=std::pow(clamp(v.age*motion/std::max(.045f,patch.duration)),2.f/3.f)*(Frames-1);int a=std::min(Frames-2,int(pos));float q=pos-a;int k=int(v.phase*Table)&(Table-1),k2=(k+1)&(Table-1);float frac=float(v.phase*Table-std::floor(v.phase*Table));const auto& wa=c.wave[a][band];const auto& wb=c.wave[a+1][band];float y=mix(mix(wa[k],wa[k2],frac),mix(wb[k],wb[k2],frac),q);
            double vib=1+drift*.00057762*std::sin(2*Pi*4.7*v.age+v.note*.31);double inc=f*vib*pitchMod/sr;v.phase+=inc;v.phase-=std::floor(v.phase);
            for(int j=0;j<Partials;++j){double freq=f*patch.ratios[j]*pitchMod;if(freq<=0||freq>=sr*.44)continue;float amp=mix(patch.frames[a].extra[j],patch.frames[a+1].extra[j],q);if(amp>.00001f)y+=amp*float(std::sin(2*Pi*v.extraPhase[j]));v.extraPhase[j]+=inc*patch.ratios[j];v.extraPhase[j]-=std::floor(v.extraPhase[j]);}
            // Deterministic per-voice stochastic signal with three spectral bands.
            v.rng^=v.rng<<13;v.rng^=v.rng>>17;v.rng^=v.rng<<5;float white=float(double(v.rng)/2147483648.-1);v.noiseLow+=loA*(white-v.noiseLow);v.noiseHighLP+=hiA*(white-v.noiseHighLP);float nl=mix(patch.frames[a].noise[0],patch.frames[a+1].noise[0],q),nm=mix(patch.frames[a].noise[1],patch.frames[a+1].noise[1],q),nh=mix(patch.frames[a].noise[2],patch.frames[a+1].noise[2],q);y+=std::max(0.f,texture+mod[9])*(nl*v.noiseLow*10.f+nm*(v.noiseHighLP-v.noiseLow)*4.5f+nh*(white-v.noiseHighLP)*2.2f);
            v.modelSmooth+=smoothing*(p[ModelLevel]-v.modelSmooth);y*=v.modelSmooth;
            for(int j=0;j<LayerCount;++j)v.layerSmooth[j]+=smoothing*(clamp(p[levels[j]]+mod[3+j])-v.layerSmooth[j]);
            // Independent rhythmic amplitude modulation. Carrier pitch stays MIDI-tuned.
            // FM modulator layers use the same pulse as their index contribution.
            float layerGain[4];for(int j=0;j<4;++j){if(beatDepths[j]>0||v.beatGain[j]<.999999f){double phase=pulseSync[j]&&hostBeatValid_?(hostBeat_+i*beatStep)/divisions[j]:v.beatPhase[j];phase-=std::floor(phase);float movement=1-beatDepths[j]*(1-lfoWave(phase,beatShapes[j]));v.beatGain[j]+=smoothing*(movement-v.beatGain[j]);if(beatDepths[j]==0&&v.beatGain[j]>.999999f)v.beatGain[j]=1;}else v.beatGain[j]=1;
                v.beatPhase[j]+=pulseSteps[j];v.beatPhase[j]-=std::floor(v.beatPhase[j]);layerGain[j]=v.layerSmooth[j]*v.beatGain[j];}
            if(engineMode==0){float analog=0;for(int j=0;j<LayerCount;++j)if(tables[j]&&layerStep[j]*pitchMod<.44&&v.layerSmooth[j]>1e-6f){double ph=v.layerPhase[j]-std::floor(v.layerPhase[j]);float wave=layerRead(*tables[j],ph);float pw=clamp(paramPhysical(PulseWidthA+j,p[PulseWidthA+j])+.44f*mod[11],.05f,.95f);if(sawTables[j]&&std::abs(pw-.5f)>1e-6f){double shift=ph+pw;shift-=std::floor(shift);wave=layerRead(*sawTables[j],ph)-layerRead(*sawTables[j],shift);}if(p[AnalogDrive]>0)analog+=.85f*layerGain[j]*wave;else y+=.85f*layerGain[j]*wave;}if(p[AnalogDrive]>0){float k=1+6*p[AnalogDrive];analog=mix(analog,std::tanh(analog*k)/k,p[AnalogDrive]);}if(p[AnalogDrive]>0)y+=analog;}
            else if(engineMode==1){ // Two independent carrier/modulator pairs, B->A and D->C.
                for(int j=0;j<4;j+=2){if(!tables[j]||layerStep[j]*pitchMod>=.44||v.layerSmooth[j]<1e-6f)continue;double ix=clamp(fmIndex+6*mod[7],0,6)*layerGain[j+1];double carrier=layerStep[j]*pitchMod*sr,modulator=layerStep[j+1]*pitchMod*sr;
                    if(!tables[j+1])ix=0;else ix=std::min(ix,std::max(0.,(sr*.42-carrier)/std::max(1.,modulator)-2));
                    double phase=v.layerPhase[j]+ix*std::sin(2*Pi*v.layerPhase[j+1])/(2*Pi);y+=.85f*layerGain[j]*float(std::sin(2*Pi*phase));}
            }else{ // Velocity-sensitive damped resonators, not recorded piano samples.
                constexpr double ratios[]={1.,2.01,3.99,7.04};constexpr float weights[]={1.f,.32f,.18f,.07f};
                for(int j=0;j<4;++j){if(!tables[j]||v.layerSmooth[j]<1e-6f)continue;double phase=v.layerPhase[j];float hard=clamp(p[EPHardness]*(.4f+.6f*v.velocity));float pickup=2*p[EPPickup]-1;float z=0;
                    for(int h=0;h<4;++h){if(layerStep[j]*pitchMod*ratios[h]>=.44)continue;float damp=std::exp(-v.age*(1.f+h*2.f)/epTau);float w=weights[h]*(h?hard:1.f);z+=w*damp*float(std::sin(2*Pi*phase*ratios[h]));}
                    // Phases for noninteger modes must be continuous across fundamental cycles.
                    y+=.72f*layerGain[j]*(z+pickup*.15f*z*z*z);}
            }
            for(int j=0;j<LayerCount;++j){double wander=1.;if(engineMode==0&&p[AnalogDrift]>0){double c=paramPhysical(AnalogDrift,p[AnalogDrift])*(.7*std::sin(2*Pi*(.37+.11*j)*v.age+j*1.7+v.note*.21)+.3*std::sin(2*Pi*(.71+.08*j)*v.age+j*.9+v.serial*.13));wander=std::exp2(c/1200.);}v.layerPhase[j]+=layerStep[j]*pitchMod*wander;if(engineMode!=2)v.layerPhase[j]-=std::floor(v.layerPhase[j]);}

            float coeff=filter,ampMod=1,filterMovement=1;
            v.lfoDepthSmooth+=smoothing*(p[LfoDepth]-v.lfoDepthSmooth);v.subSmooth+=smoothing*(p[SubLevel]-v.subSmooth);
            if(v.lfoDepthSmooth>1e-6f||p[LfoDepth]>0){v.lfoSmooth+=smoothing*(lfoWave(v.lfoPhase,shape)-v.lfoSmooth);const float movement=clamp(1-v.lfoDepthSmooth*(1-v.lfoSmooth));if(filterMod){filterMovement=movement;const float x=movement*128;const int j=std::min(127,int(x));coeff=mix(cutoffTable[j],cutoffTable[j+1],x-j);}if(target!=0)ampMod=movement;}
            v.lfoPhase+=lfoStep;v.lfoPhase-=std::floor(v.lfoPhase);
            v.lp+=coeff*(y-v.lp);
            float filtered=v.lp;
            if(v.releasing){v.filterRelAge+=dt;v.filterEnv=v.filterRelStart*std::max(0.f,1-v.filterRelAge/filterR);}else v.filterEnv=filterEnvelope(v.age,filterA,filterH,filterD,filterS);
            if(filterMode){
                // Positive or negative envelope modulation in octaves, bipolar key tracking
                // around middle C, and existing BPM wobble on the new cutoff.
                float baseOct=cutoffOct+envAmt*v.filterEnv+p[FilterKeyTrack]*(v.note-60)/12.f+mod[1]*4;
                float modOct=mix(std::min(baseOct,float(std::log2(45./20.))),baseOct,filterMovement);
                float x=256*clamp(modOct/rangeOct);int ix=std::min(255,int(x));float g=mix(svTable[ix],svTable[ix+1],x-ix);
                // TPT SVF; finite even at high resonance and near Nyquist. Keep protected sub outside.
                float rk=nr?clamp(resK*std::exp2(-mod[10]*2),.08333f,2.f):resK;float a1=1/(1+g*(g+rk)),a2=g*a1,a3=g*a2;
                float v3=y-v.sv2,v1=a1*v.sv1+a2*v3,v2=v.sv2+a2*v.sv1+a3*v3;
                v.sv1=2*v1-v.sv1;v.sv2=2*v2-v.sv2;
                const float hp=y-rk*v1-v2;
                filtered=filterMode==1?v2:filterMode==2?hp:filterMode==3?v1:hp+v2;
            }else {v.sv1=0;v.sv2=0;}
            float sub=0;if(v.subSmooth>1e-6f&&f*.5<sr*.44)sub=.95f*v.subSmooth*float(std::sin(2*Pi*v.subPhase));v.subPhase+=f*.5/sr*(!v.literal?performance::pitch(perf,v.arpCount,perfPos):1.);v.subPhase-=std::floor(v.subPhase);
            float gate=v.literal?1:performance::level(perf,v.arpRank,v.arpCount,perfPos);v.arpGain+=smoothing*(gate-v.arpGain);float z=v.arpGain*(filtered*ampMod*clamp(1+mod[2],0,2)+sub)*v.env*v.velocity*gain;if(nr){float pan=clamp(mod[8],-1,1);l[i]+=z*(1-std::max(0.f,pan));r[i]+=z*(1+std::min(0.f,pan));}else{l[i]+=z;r[i]+=z;}v.age+=dt;
        }
    }
    performanceStep_.store(performance::step(perf,sceneBeat+(n-1)*beatStep)&15,std::memory_order_relaxed);if(hostBeatValid_)hostBeat_+=n*beatStep;freeBeat_=std::fmod(freeBeat_+n*beatStep,4096.);
    if(preview_&&!ref.audio.mono.empty()){const auto& x=ref.audio.mono;double step=ref.audio.rate/sr;for(int i=0;i<n;++i){size_t k=size_t(previewPos_);if(k>=x.size()){preview_=false;break;}float v=mix(x[k],x[std::min(k+1,x.size()-1)],float(previewPos_-k))*.6f;l[i]+=v;r[i]+=v;previewPos_+=step;}}
}
void Engine::Fx::process(float* l,float* r,int n,double sr,const std::array<float,ParamCount>& p){
    const float drive=p[FxDrive],cm=p[ChorusMix],dm=p[DelayMix],rm=p[ReverbMix];if(drive+cm+dm+rm<=0){reset();return;}
    const double step=paramPhysical(ChorusRate,p[ChorusRate])/sr,ds=paramPhysical(DelayTime,p[DelayTime])*sr;
    const float fb=.82f*p[DelayFeedback],dec=paramPhysical(ReverbDecay,p[ReverbDecay]);
    const float revA=std::pow(.001f,.071f/dec),revB=std::pow(.001f,.089f/dec);
    for(int i=0;i<n;++i){float a=l[i],b=r[i];if(drive>0){float k=1+12*drive;a=mix(a,std::tanh(a*k),drive);b=mix(b,std::tanh(b*k),drive);}
        float ca=tap(cl,cursor,valid,sr*(.013+.007*p[ChorusDepth]*std::sin(2*Pi*phase))),cb=tap(cr,cursor,valid,sr*(.016+.007*p[ChorusDepth]*std::sin(2*Pi*phase+Pi/2)));cl[cursor&(cl.size()-1)]=a;cr[cursor&(cr.size()-1)]=b;phase+=step;phase-=std::floor(phase);a=mix(a,ca,cm*.65f);b=mix(b,cb,cm*.65f);
        float da=tap(dl,cursor,valid,ds),db=tap(dr,cursor,valid,ds*.75);dl[cursor&Mask]=a+db*fb;dr[cursor&Mask]=b+da*fb;a+=dm*da;b+=dm*db;
        float ra=tap(rl,cursor,valid,sr*.071),rb=tap(rr,cursor,valid,sr*.089);float earlyA=tap(rl,cursor,valid,sr*.029),earlyB=tap(rr,cursor,valid,sr*.037);rl[cursor&(rl.size()-1)]=a*.5f+rb*revA;rr[cursor&(rr.size()-1)]=b*.5f+ra*revB;a+=rm*(ra*.65f+earlyA*.35f);b+=rm*(rb*.65f+earlyB*.35f);l[i]=a;r[i]=b;++cursor;valid=std::min(valid+1,Size);
    }
}
void Engine::render(float* l,float* r,int n,const Midi* events,int count,Midi* mirrored,int* mirrorCount,int mirrorCapacity){if(!l||!r||n<=0)return;std::fill(l,l+n,0);std::fill(r,r+n,0);const auto& c=patches_.pin();const auto& ref=refs_.pin();auto reset=reset_.load();if(c.generation!=seenPatch_||reset!=seenReset_){allOff();seenPatch_=c.generation;seenReset_=reset;unsigned old=uiTail_.load(),skip=discardBefore_.load();if(skip-old<=uiEvents_.size())uiTail_.store(skip,std::memory_order_release);}if(ref.generation!=seenRef_){preview_=false;seenRef_=ref.generation;}auto pr=previewReq_.load();if(pr!=seenPreview_){preview_=pr>reset&&!ref.audio.mono.empty();previewPos_=0;seenPreview_=pr;}
    refreshBuild();
    auto mirror=[&](Midi m,int at){if(mirrored&&mirrorCount&&*mirrorCount<mirrorCapacity){m.offset=at;mirrored[(*mirrorCount)++]=m;}};
    unsigned t=uiTail_.load(std::memory_order_relaxed),h=uiHead_.load(std::memory_order_acquire);while(t!=h){auto m=uiEvents_[t%uiEvents_.size()];handle(m);mirror(m,0);++t;}uiTail_.store(t,std::memory_order_release);
    std::array<float,ParamCount> p{};for(int i=0;i<ParamCount;++i)p[i]=get(i);int at=0;double sr=rate();for(int e=0;e<count;++e){int off=std::max(at,std::min(n,events[e].offset));renderSpan(l+at,r+at,off-at,c,ref,sr,p);handle(events[e]);mirror(events[e],off);at=off;}renderSpan(l+at,r+at,n-at,c,ref,sr,p);
    const float visualMotion=paramPhysical(Motion,p[Motion]);for(int i=0;i<Voices;++i){const auto& v=voices_[i];orbit_[i].store(packOrbitVoice({v.active,v.releasing,v.note,v.env,v.velocity,orbitProgress(v.age,visualMotion,c.patch.duration)}),std::memory_order_relaxed);}
    orbitReset_.store(reset,std::memory_order_release);patches_.unpin();refs_.unpin();fx_.process(l,r,n,sr,p);float peak=0;for(int i=0;i<n;++i){l[i]=std::tanh(l[i]);r[i]=std::tanh(r[i]);peak=std::max(peak,std::abs(l[i]));}meter_.store(std::max(peak,meter_.load()*.87f));int a=0;for(auto& v:voices_)if(v.active)++a;active_.store(a);}
}
