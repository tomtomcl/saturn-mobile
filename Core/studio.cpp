#include "studio.hpp"
#include <sstream>
namespace saturn::mobile {
namespace {
void le(std::vector<uint8_t>& v,uint32_t n,int bytes=4){for(int i=0;i<bytes;++i)v.push_back(uint8_t(n>>(8*i)));}
void be(std::vector<uint8_t>& v,uint32_t n,int bytes){for(int i=bytes-1;i>=0;--i)v.push_back(uint8_t(n>>(8*i)));}
void vlq(std::vector<uint8_t>& b,uint32_t n){uint8_t tmp[5];int i=0;tmp[i++]=n&127;while((n>>=7))tmp[i++]=(n&127)|128;while(i)b.push_back(tmp[--i]);}
void tag(std::vector<uint8_t>& v,const char* n,int count){v.insert(v.end(),n,n+count);}
void write(const std::filesystem::path& path,const std::vector<uint8_t>& b){std::ofstream f(path,std::ios::binary);f.write((const char*)b.data(),b.size());if(!f)throw std::runtime_error("Cannot write "+path.filename().string());}
struct Reader {const uint8_t* p;size_t n,pos=0;uint32_t get(int bytes=4){if(size_t(bytes)>n-pos)throw std::runtime_error("Truncated jam");uint32_t x=0;for(int i=0;i<bytes;++i)x|=uint32_t(p[pos++])<<(i*8);return x;}};
struct Event {int tick,pitch,velocity;};
std::vector<Event> pitches(const Clip& clip,int length){
    std::vector<Event> raw;for(int j=0;j<clip.size;++j){auto n=clip.notes[j];raw.push_back({n.start,n.pitch,n.velocity});raw.push_back({std::min(length,int(n.start+n.duration)),n.pitch,0});}
    std::stable_sort(raw.begin(),raw.end(),[](auto a,auto b){if(a.tick!=b.tick)return a.tick<b.tick;return (a.velocity==0)>(b.velocity==0);});
    // Match playback: overlapping same-pitch pitches remain held until the last off.
    std::array<int,128> ref{};std::vector<Event> out;
    for(auto e:raw){if(e.velocity){if(ref[e.pitch]++==0)out.push_back(e);}else if(ref[e.pitch]&&--ref[e.pitch]==0)out.push_back(e);}return out;
}
void trackChunk(std::vector<uint8_t>& out,const std::vector<uint8_t>& t){tag(out,"MTrk",4);be(out,uint32_t(t.size()),4);out.insert(out.end(),t.begin(),t.end());}
void timedEnd(std::vector<uint8_t>& t,int ticks){vlq(t,ticks);t.insert(t.end(),{0xff,0x2f,0});}
void tempoEvent(std::vector<uint8_t>& t,double bpm){t.insert(t.end(),{0,0xff,0x51,3});be(t,uint32_t(std::lround(60000000./bpm)),3);}
void trackName(std::vector<uint8_t>& t,const std::string& name){t.insert(t.end(),{0,0xff,0x03});vlq(t,uint32_t(name.size()));t.insert(t.end(),name.begin(),name.end());}
struct Stereo {std::vector<float> l,r;};
std::vector<uint8_t> wav(const Stereo& a,int rate){
    std::vector<uint8_t> v;size_t n=a.l.size();v.reserve(44+4*n);tag(v,"RIFF",4);le(v,uint32_t(36+n*4));tag(v,"WAVEfmt ",8);le(v,16);le(v,1,2);le(v,2,2);le(v,rate);le(v,rate*4);le(v,4,2);le(v,16,2);tag(v,"data",4);le(v,uint32_t(n*4));
    for(size_t i=0;i<n;++i){le(v,uint16_t(int16_t(std::lround(clamp(a.l[i],-1,1)*32767))),2);le(v,uint16_t(int16_t(std::lround(clamp(a.r[i],-1,1)*32767))),2);}return v;
}
Stereo bounce(const TrackData& t,int loopTicks,double bpm,int rate,int samples){
    Stereo a;a.l.resize(samples);a.r.resize(samples);
    auto engine=std::make_unique<Engine>();engine->setRate(rate);engine->setTempo(bpm);engine->install(t.sound.patch,&t.sound.params);
    auto events=pitches(t.clip,loopTicks);double samplesPerTick=rate*60./(PPQ*bpm);int next=0;std::array<Midi,MaxNotes*2> block{};
    for(int at=0;at<samples;at+=Block){int n=std::min(Block,samples-at),count=0;
        while(next<int(events.size())){auto e=events[next];int p=int(std::llround(e.tick*samplesPerTick));if(p>=at+n)break;
            block[count++]={std::max(0,p-at),uint8_t(e.velocity?0x90:0x80),uint8_t(e.pitch),uint8_t(e.velocity),true};++next;}
        engine->setHostBeat(at/(samplesPerTick*PPQ),true);engine->render(a.l.data()+at,a.r.data()+at,n,block.data(),count);
    }for(int i=0;i<samples;++i){a.l[i]*=t.level*.5f;a.r[i]*=t.level*.5f;}return a;
}
}
std::vector<uint8_t> saveSession(const Session& s){
    std::vector<uint8_t> v;tag(v,"SATJAM01",8);le(v,uint32_t(std::lround(s.bpm)));le(v,s.bars);le(v,s.quantize);
    for(const auto& t:s.tracks){auto sound=encode(t.sound);le(v,sound.size());v.insert(v.end(),sound.begin(),sound.end());le(v,uint32_t(std::lround(t.level*10000)));le(v,t.muted);le(v,t.solo);le(v,t.clip.size);
        for(int j=0;j<t.clip.size;++j){auto n=t.clip.notes[j];le(v,n.start,2);le(v,n.duration,2);le(v,n.pitch,1);le(v,n.velocity,1);}}
    return v;
}
bool loadSession(const void* data,size_t size,Session& out,std::string& error){
    try{if(!data||size<20||size>140000||std::memcmp(data,"SATJAM01",8))throw std::runtime_error("Not a Saturn mobile jam");Reader r{(const uint8_t*)data,size,8};Session s;
        s.bpm=r.get();s.bars=int(r.get());int q=int(r.get());if(s.bpm<40||s.bpm>240||(s.bars!=1&&s.bars!=2&&s.bars!=4)||q>1||q<0)throw std::runtime_error("Invalid transport");s.quantize=q;
        int loop=s.bars*4*PPQ;for(auto& t:s.tracks){auto len=r.get();if(len>16384||len>r.n-r.pos)throw std::runtime_error("Invalid sound");
            if(!decode(r.p+r.pos,len,t.sound,error))throw std::runtime_error(error);r.pos+=len;
            auto level=r.get(),mute=r.get(),solo=r.get(),count=r.get();if(level>10000||mute>1||solo>1||count>MaxNotes)throw std::runtime_error("Invalid track");
            t.level=level/10000.f;t.muted=mute;t.solo=solo;t.clip.size=int(count);
            for(int j=0;j<t.clip.size;++j){Note n;n.start=uint16_t(r.get(2));n.duration=uint16_t(r.get(2));n.pitch=uint8_t(r.get(1));n.velocity=uint8_t(r.get(1));if(n.start>=loop||!n.duration||n.duration>=loop||n.pitch>127||!n.velocity||n.velocity>127)throw std::runtime_error("Invalid note");t.clip.notes[j]=n;}
        }if(r.pos!=r.n)throw std::runtime_error("Unexpected jam data");out=std::move(s);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
std::vector<uint8_t> midiFile(const Session& s,int index){
    if(index< -1||index>=Tracks)throw std::runtime_error("Invalid track index");const int len=s.bars*4*PPQ;
    std::vector<uint8_t> out;tag(out,"MThd",4);be(out,6,4);be(out,index<0?1:0,2);be(out,index<0?Tracks+1:1,2);be(out,PPQ,2);
    if(index<0){std::vector<uint8_t> t;tempoEvent(t,s.bpm);timedEnd(t,len);trackChunk(out,t);}
    for(int i=0;i<Tracks;++i){if(index>=0&&i!=index)continue;auto& d=s.tracks[i];std::vector<uint8_t> t;
        if(index>=0)tempoEvent(t,s.bpm);trackName(t,d.sound.patch.name);int previous=0;
        for(auto e:pitches(d.clip,len)){vlq(t,e.tick-previous);t.push_back(uint8_t((e.velocity?0x90:0x80)|(index<0?i:0)));t.push_back(e.pitch);t.push_back(e.velocity);previous=e.tick;}
        timedEnd(t,len-previous);trackChunk(out,t);
    }return out;
}
void exportFolder(const Session& s,const std::filesystem::path& path,bool stems){
    std::filesystem::create_directories(path);write(path/"Saturn-Jam.saturnjam",saveSession(s));write(path/"All-Tracks.mid",midiFile(s));
    int length=s.bars*4*PPQ,rate=44100,samples=int(std::ceil(length*rate*60./(s.bpm*PPQ)))+rate*2;
    Stereo mix; if(stems){mix.l.resize(samples);mix.r.resize(samples);}
    bool solo=false;for(auto& t:s.tracks)solo|=t.solo;
    for(int i=0;i<Tracks;++i){const auto& t=s.tracks[i];auto prefix="Track-"+std::to_string(i+1);
        write(path/(prefix+".mid"),midiFile(s,i));auto p=t.sound;p.performance=UINT32_MAX;p.scene=0;p.bassEnabled=false;p.bassState.clear();write(path/(prefix+".saturn"),encode(p));
        if(stems){auto a=bounce(t,length,s.bpm,rate,samples);write(path/(prefix+".wav"),wav(a,rate));
            if(!t.muted&&(!solo||t.solo))for(int j=0;j<samples;++j){mix.l[j]+=a.l[j];mix.r[j]+=a.r[j];}}}
    if(stems){for(int i=0;i<samples;++i){mix.l[i]=std::tanh(mix.l[i]);mix.r[i]=std::tanh(mix.r[i]);}write(path/"Mix.wav",wav(mix,rate));}
}
void packageFolder(const std::filesystem::path& source,const std::filesystem::path& destination){
    // ZIP Store is lossless and uses zero platform-specific dependencies.
    struct Entry{std::string name;uint32_t crc,length,offset;};
    std::vector<Entry> entries;std::vector<uint8_t> zip;
    auto crc32=[](const std::vector<uint8_t>& data){uint32_t c=0xffffffffu;for(auto n:data){c^=n;for(int i=0;i<8;++i)c=(c>>1)^(0xedb88320u&uint32_t(-int(c&1)));}return ~c;};
    for(const auto& f:std::filesystem::directory_iterator(source)){
        if(!f.is_regular_file())continue;
        auto file=f.path();auto size=std::filesystem::file_size(file);if(size>50000000)throw std::runtime_error("Export exceeds supported archive size");
        std::ifstream in(file,std::ios::binary);std::vector<uint8_t> data(size);if(size&&!in.read((char*)data.data(),size))throw std::runtime_error("Cannot read export");
        Entry e{file.filename().string(),crc32(data),uint32_t(size),uint32_t(zip.size())};
        le(zip,0x04034b50);le(zip,20,2);le(zip,0,2);le(zip,0,2);le(zip,0,2);le(zip,0x21,2);le(zip,e.crc);le(zip,e.length);le(zip,e.length);le(zip,e.name.size(),2);le(zip,0,2);
        zip.insert(zip.end(),e.name.begin(),e.name.end());zip.insert(zip.end(),data.begin(),data.end());entries.push_back(e);
    }
    uint32_t directory=uint32_t(zip.size());
    for(const auto& e:entries){le(zip,0x02014b50);le(zip,20,2);le(zip,20,2);le(zip,0,2);le(zip,0,2);le(zip,0,2);le(zip,0x21,2);le(zip,e.crc);le(zip,e.length);le(zip,e.length);le(zip,e.name.size(),2);le(zip,0,2);le(zip,0,2);le(zip,0,2);le(zip,0,2);le(zip,0);le(zip,e.offset);zip.insert(zip.end(),e.name.begin(),e.name.end());}
    uint32_t size=uint32_t(zip.size())-directory;
    le(zip,0x06054b50);le(zip,0,2);le(zip,0,2);le(zip,entries.size(),2);le(zip,entries.size(),2);le(zip,size);le(zip,directory);le(zip,0,2);write(destination,zip);
}

}
