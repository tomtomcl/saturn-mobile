#import <UIKit/UIKit.h>
#import <AVFoundation/AVFoundation.h>
#import <CoreMIDI/CoreMIDI.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "../Core/studio.hpp"
#include "../Core/learn.hpp"
#include "../Core/spectral_ui.hpp"
#include "../Core/preset_browser.hpp"
#include <unordered_map>
using namespace saturn;
namespace mo=saturn::mobile;
static NSString* ns(const std::string& s){return [NSString stringWithUTF8String:s.c_str()]?:@"";}
static UIColor* col(uint32_t rgb,CGFloat alpha=1){return [UIColor colorWithRed:((rgb>>16)&255)/255. green:((rgb>>8)&255)/255. blue:(rgb&255)/255. alpha:alpha];}
static UIColor* gold(){return col(0xf6c66c);}
static UIColor* dim(){return col(0xb89cad);}
static void fill(CGRect r,uint32_t c,CGFloat radius=6){[col(c) setFill];[[UIBezierPath bezierPathWithRoundedRect:r cornerRadius:radius] fill];}
static void stroke(CGRect r,uint32_t c,CGFloat rad=6,CGFloat width=1){[col(c) setStroke];UIBezierPath* p=[UIBezierPath bezierPathWithRoundedRect:r cornerRadius:rad];p.lineWidth=width;[p stroke];}
static void label(NSString* s,CGRect r,CGFloat size,UIColor* c,bool bold=false,NSTextAlignment align=NSTextAlignmentCenter){
    NSMutableParagraphStyle* p=[NSMutableParagraphStyle new];p.alignment=align;p.lineBreakMode=NSLineBreakByTruncatingTail;
    UIFont* f=bold?[UIFont monospacedSystemFontOfSize:size weight:UIFontWeightSemibold]:[UIFont systemFontOfSize:size];
    CGFloat y=r.origin.y+(r.size.height-f.lineHeight)/2;[s drawInRect:CGRectMake(r.origin.x,y,r.size.width,f.lineHeight+2) withAttributes:@{NSFontAttributeName:f,NSForegroundColorAttributeName:c,NSParagraphStyleAttributeName:p}];
}
static void para(NSString* s,CGRect r,CGFloat size,UIColor* c,bool bold=false){
    NSMutableParagraphStyle* p=[NSMutableParagraphStyle new];p.lineBreakMode=NSLineBreakByWordWrapping;
    for(CGFloat sz=size;sz>=9;sz-=.5){UIFont* f=bold?[UIFont boldSystemFontOfSize:sz]:[UIFont systemFontOfSize:sz];NSDictionary* a=@{NSFontAttributeName:f,NSForegroundColorAttributeName:c,NSParagraphStyleAttributeName:p};
        CGRect measured=[s boundingRectWithSize:CGSizeMake(r.size.width,CGFLOAT_MAX) options:NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingUsesFontLeading attributes:a context:nil];
        if(measured.size.height<=r.size.height||sz<=9){[s drawWithRect:r options:NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingUsesFontLeading attributes:a context:nil];break;}}
}
static UIImage* asset(NSString* name){
    static NSMutableDictionary<NSString*,UIImage*>* images=[NSMutableDictionary new];
    UIImage* im=images[name];if(!im){NSString* p=[[NSBundle mainBundle] pathForResource:name ofType:@"png" inDirectory:@"Assets"];if(p)im=[UIImage imageWithContentsOfFile:p];if(im)images[name]=im;}return im;
}
static void imageAt(NSString* name,CGRect r){[asset(name) drawInRect:r];}
static void panel(CGRect r){fill(r,0x140b15,10);stroke(r,0x573449,10,1);stroke(CGRectInset(r,2,2),0x281522,8);}
static void lamp(CGPoint p,bool on){CGRect r=CGRectMake(p.x-4,p.y-4,8,8);[col(on?0xffb62c:0x56314c) setFill];[[UIBezierPath bezierPathWithOvalInRect:r] fill];if(on){[col(0xffe8a2) setFill];[[UIBezierPath bezierPathWithOvalInRect:CGRectInset(r,2,2)] fill];}}
static void keyLight(CGRect r){
    CGContextRef c=UIGraphicsGetCurrentContext();
    CGContextSaveGState(c);[[UIBezierPath bezierPathWithRoundedRect:CGRectInset(r,2,2) cornerRadius:4] addClip];
    CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();NSArray* colors=@[(__bridge id)col(0xcc63ff,.78).CGColor,(__bridge id)col(0x9d3ada,.0).CGColor];
    CGGradientRef g=CGGradientCreateWithColors(cs,(__bridge CFArrayRef)colors,nullptr);
    CGPoint p=CGPointMake(CGRectGetMidX(r),CGRectGetMaxY(r)-r.size.height*.22);
    CGContextDrawRadialGradient(c,g,p,0,p,r.size.height*.62,0);
    CGGradientRelease(g);CGColorSpaceRelease(cs);CGContextRestoreGState(c);
}
static void knobDraw(CGRect r,float v,bool fx=false,bool learned=false){
    imageAt(fx?@"engine-knob-gold":@"engine-knob",r);CGContextRef c=UIGraphicsGetCurrentContext();
    CGFloat x=CGRectGetMidX(r),y=CGRectGetMidY(r),rad=r.size.width/2,a=-2.35+4.7*clamp(v);
    CGContextSetStrokeColorWithColor(c,(fx?col(0x3a2010):gold()).CGColor);CGContextSetLineWidth(c,1.8);
    CGContextMoveToPoint(c,x+sin(a)*(rad*.50),y-cos(a)*(rad*.50));CGContextAddLineToPoint(c,x+sin(a)*(rad*.78),y-cos(a)*(rad*.78));CGContextStrokePath(c);
    if(learned){[gold() setStroke];UIBezierPath* p=[UIBezierPath bezierPathWithOvalInRect:CGRectInset(r,-1,-1)];p.lineWidth=2;[p stroke];}
}
static constexpr CGFloat W=850,H=390;
enum class Action { Page,Track,Transport,Rec,Share,Learn,Preset,Modifier,Voice,Spread,Invert,Key,Scale,Lock,Mode,Octave,ParamDial,Perf,Arp,ArpDir,ArpOct,SeqBar,Step,Bpm,Length,Quant,Clear,Mute,Solo,Level,EditPage,Model,Files,Pattern,Gate,Accent };
struct Target{CGRect rect;Action action;int a=0,b=0;};
struct Gesture {Target target{};int track=0,note=-1;float value=0;CGFloat y=0;};
@class SaturnView;
@interface SaturnController : UIViewController<UIDocumentPickerDelegate>
-(mo::Studio*)studio;
-(void)choosePreset:(int)track;
-(void)showFiles:(int)track;
-(void)share;
-(void)clearTrack:(int)track;
-(void)note:(int)n velocity:(int)v track:(int)t;
-(void)saveAndPause;
-(void)resumeAudio;
@end
@interface SaturnView : UIView
@property(nonatomic,weak) SaturnController* controller;
@property(nonatomic) int track;
-(void)releaseTouches;
@end

@implementation SaturnView {
    mo::Studio* _studio; // controller owns DSP for view lifetime
    std::vector<Target> _hits;std::unordered_map<void*,Gesture> _gestures;
    int _page,_editPage,_bar,_octave,_root,_frame,_harmonic,_partial;
    bool _learn,_allFrames;int _lessonParam,_lessonControl;CGRect _lessonRect;
    CGFloat _scale;CGPoint _offset;
    OrbitMotion _motion;
    CADisplayLink* _link;
    std::vector<std::pair<std::string,std::vector<int>>> _pages;
    std::array<bool,128> _pressed;
}
@synthesize controller=_controller;
@synthesize track=_track;
-(instancetype)initWithFrame:(CGRect)frame {
    if((self=[super initWithFrame:frame])){
        self.backgroundColor=col(0x080408);self.multipleTouchEnabled=YES;self.opaque=YES;
        _pressed.fill(false);_octave=60;_root=60;_lessonParam=-1;_lessonControl=-1;
        auto group=[&](std::string name,std::initializer_list<int> ids){_pages.push_back({name,std::vector<int>(ids)});};
        group("SOUND",{Gain,Attack,Decay,Sustain,Release,Brightness,Texture,Motion,Drift,SubLevel,ModelLevel,AnalogDrive});
        group("OSC A",{OscALevel,OscAWave,OscAOctave,OscAFine,OscASemi,PulseWidthA,OscABeat,OscADepth,OscAShape,OscAClock,OscARate,AnalogDrift});
        group("OSC B",{OscBLevel,OscBWave,OscBOctave,OscBFine,OscBSemi,PulseWidthB,OscBBeat,OscBDepth,OscBShape,OscBClock,OscBRate});
        group("OSC C",{OscCLevel,OscCWave,OscCOctave,OscCFine,OscCSemi,PulseWidthC,OscCBeat,OscCDepth,OscCShape,OscCClock,OscCRate});
        group("OSC D",{OscDLevel,OscDWave,OscDOctave,OscDFine,OscDSemi,PulseWidthD,OscDBeat,OscDDepth,OscDShape,OscDClock,OscDRate});
        group("FILTER",{FilterMode,FilterCutoff,FilterResonance,FilterEnvAmount,FilterAttack,FilterHold,FilterDecay,FilterSustain,FilterRelease,FilterKeyTrack});
        group("ENGINE",{SynthMode,FmIndex,EPDecay,EPHardness,EPPickup,Env3A,Env3D,Env3S,Env3R,Env4A,Env4D,Env4S}); group("ENV / LFO",{Env4R,LfoRate,LfoDepth,LfoShape,LfoSync,LfoTarget,Lfo2Rate,Lfo2Shape,Lfo2Sync,Lfo2Depth});
        group("LFO 3 / 4",{Lfo3Rate,Lfo3Shape,Lfo3Sync,Lfo3Depth,Lfo4Rate,Lfo4Shape,Lfo4Sync,Lfo4Depth});
        for(int half=0;half<2;++half){std::vector<int> v;for(int i=half*4;i<half*4+4;++i){v.push_back(modSource(i));v.push_back(modTarget(i));v.push_back(modAmount(i));}_pages.push_back({half?"MOD 5–8":"MOD 1–4",v});}
        group("EFFECTS",{FxDrive,ChorusMix,ChorusRate,ChorusDepth,DelayMix,DelayTime,DelayFeedback,ReverbMix,ReverbDecay});
        _pages.push_back({"SPECTRAL",{}});_pages.push_back({"PARTIALS",{}});
        _link=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];_link.preferredFramesPerSecond=30;[_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    }return self;
}
-(void)setController:(SaturnController*)controller{_controller=controller;_studio=[controller studio];}
-(void)tick:(CADisplayLink*)link{if(_studio){_motion.advance(_studio->engine(_track).orbitVoices(),_studio->engine(_track).meter(),link.duration*2);[self setNeedsDisplay];}}
-(void)dealloc{[_link invalidate];}
-(void)layoutSubviews{[super layoutSubviews];CGRect r=UIEdgeInsetsInsetRect(self.bounds,self.safeAreaInsets);_scale=std::min(r.size.width/W,r.size.height/H);if(_scale<=0)_scale=1;_offset=CGPointMake(CGRectGetMidX(r)-W*_scale/2,CGRectGetMidY(r)-H*_scale/2);[self setNeedsDisplay];}
-(void)safeAreaInsetsDidChange{[super safeAreaInsetsDidChange];[self setNeedsLayout];}
-(CGPoint)point:(UITouch*)touch{CGPoint p=[touch locationInView:self];return CGPointMake((p.x-_offset.x)/_scale,(p.y-_offset.y)/_scale);}
-(void)add:(CGRect)r action:(Action)act a:(int)a b:(int)b{_hits.push_back({r,act,a,b});}
-(void)btn:(CGRect)r text:(NSString*)title action:(Action)act a:(int)a b:(int)b selected:(bool)on {
    fill(CGRectOffset(r,0,2),0x090509,6);fill(r,on?0x55314f:0x31192d,6);stroke(r,on?0xc29350:0x663e5c,6);
    label(title,CGRectInset(r,3,0),11,on?gold():col(0xe1c6ba),true);[self add:(r.origin.y==11?CGRectInset(r,0,-4):r) action:act a:a b:b];
}
-(NSString*)name:(int)t{return ns(_studio->engine(t).snapshot().patch.name);}
-(void)knob:(CGRect)r title:(NSString*)name value:(float)v valueText:(NSString*)val action:(Action)action a:(int)a b:(int)b fx:(bool)fx{
    CGFloat side=std::min(r.size.width-7,r.size.height-28);CGRect k=CGRectMake(CGRectGetMidX(r)-side/2,r.origin.y+15,side,side);
    label(name,CGRectMake(r.origin.x,r.origin.y,r.size.width,14),10,gold(),true);
    bool selected=_learn&&CGRectEqualToRect(_lessonRect,r);knobDraw(k,v,fx,selected);
    label(val,CGRectMake(r.origin.x,r.origin.y+15+side,r.size.width,14),10,dim());[self add:r action:action a:a b:b];
}
-(void)header{
    imageAt(@"engine-wordmark",CGRectMake(20,20,102,18));
    NSArray* names=@[@"PLAY",@"SEQ",@"ENGINE"];for(int i=0;i<3;++i)[self btn:CGRectMake(133+67*i,11,63,37) text:names[i] action:Action::Page a:i b:0 selected:_page==i];
    [self btn:CGRectMake(336,11,62,37) text:_learn?@"LEARN ✓":@"LEARN" action:Action::Learn a:0 b:0 selected:_learn];
    for(int i=0;i<mo::Tracks;++i){[self btn:CGRectMake(406+i*46,11,43,37) text:[NSString stringWithFormat:@"T%d",i+1] action:Action::Track a:i b:0 selected:_track==i];lamp(CGPointMake(441+i*46,19),_studio->engine(i).meter()>.007);}
    [self btn:CGRectMake(596,11,54,37) text:_studio->playing()?@"STOP":@"PLAY ▶" action:Action::Transport a:0 b:0 selected:_studio->playing()];
    [self btn:CGRectMake(654,11,56,37) text:@"REC" action:Action::Rec a:0 b:0 selected:_studio->recording()];
    if(_studio->recording()){fill(CGRectMake(658,21,7,7),0xf14b69,4);}
    [self btn:CGRectMake(714,11,116,37) text:@"EXPORT ↑" action:Action::Share a:0 b:0 selected:false];
}
-(void)orbit:(CGRect)r{
    fill(r,0x080408,9);stroke(r,0x5b3049,9);
    CGFloat x=CGRectGetMidX(r),y=CGRectGetMidY(r)-8,rx=r.size.width*.37,ry=r.size.height*.24,angle=-.28;
    auto point=[&](double a){return CGPointMake(x+rx*cos(a)*cos(angle)-ry*sin(a)*sin(angle),y+rx*cos(a)*sin(angle)+ry*sin(a)*cos(angle));};
    for(int i=0;i<120;++i){CGPoint p=point(i*2*Pi/120.);fill(CGRectMake(p.x,p.y,2,2),i%3?0x8b3ca4:0xd77dee,0);}
    CGFloat rad=13+_motion.pulse*7;for(int dy=-20;dy<20;dy+=3)for(int dx=-20;dx<20;dx+=3)if(dx*dx+dy*dy<rad*rad)fill(CGRectMake(x+dx,y+dy,3,3),dy<0?0xffc54c:0xe38b24,0);
    auto v=_studio->engine(_track).orbitVoices();for(int i=0;i<Voices;++i)if(v[i].active){auto p=point(_motion.satellite[i]+i*.7);fill(CGRectMake(p.x-3,p.y-3,6,6),0xffbd30,1);}
    auto cfg=_studio->settings(_track);constexpr const char* noteNames[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    std::string name=noteNames[_root%12];if(chord::liveBuilder(cfg.mode)){name+=cfg.quality==1?" min":cfg.quality==2?" dim":cfg.quality==3?" sus":" maj";if(cfg.extensions&1)name+=" 6";if(cfg.extensions&2)name+=" b7";if(cfg.extensions&4)name+=" maj7";if(cfg.extensions&8)name+=" 9";}
    label(ns(name),CGRectMake(r.origin.x+3,CGRectGetMaxY(r)-25,r.size.width-6,22),17,gold(),true);
}
-(bool)help:(CGRect)r {
    if(!_learn||(_lessonParam<0&&_lessonControl<0))return false;
    auto lesson=_lessonParam>=0?learn::param(_lessonParam):learn::control(learn::Control(_lessonControl));
    if(_lessonControl==learn::Welcome)lesson={"EXPLORE","Learn by doing","Touch a knob or pad to reveal its purpose. All controls stay playable.","Hold a note, then turn a knob. Tap LEARN to close."};
    fill(r,0x100811,8);stroke(r,0x886345,8);
    label(ns(lesson.title),CGRectMake(r.origin.x+7,r.origin.y+4,r.size.width-14,19),14,gold(),true,NSTextAlignmentLeft);
    para(ns(lesson.explanation),CGRectMake(r.origin.x+9,r.origin.y+27,r.size.width-18,r.size.height*.39),12,col(0xf3e5e3));
    para([@"TRY: " stringByAppendingString:ns(lesson.experiment)],CGRectMake(r.origin.x+9,r.origin.y+r.size.height*.60,r.size.width-18,r.size.height*.36),11,gold(),true);return true;
}
-(void)playSurface {
    auto cfg=_studio->settings(_track);auto& e=_studio->engine(_track);auto perf=e.performanceSettings();
    panel(CGRectMake(17,55,260,206));panel(CGRectMake(285,55,256,206));panel(CGRectMake(549,55,283,206));
    label(@"CHORD MODIFIERS",CGRectMake(28,58,235,15),10,gold(),true);
    NSArray* labels=@[@"DIM",@"MIN",@"MAJ",@"SUS",@"6",@"b7",@"MAJ7",@"9"];constexpr int order[]={2,1,0,3};
    for(int j=0;j<8;++j){CGFloat x=27+(j%4)*60,y=77+(j/4)*62;bool on=j<4?(cfg.quality==order[j]&&chord::liveBuilder(cfg.mode)):(cfg.extensions&(1<<(j-4)));
        CGRect pad=CGRectMake(x,y,52,45);fill(CGRectOffset(pad,0,3),0x080409,10);fill(pad,0x412039,10);stroke(pad,on?0x986647:0x744367,10);
        CGPoint cx=CGPointMake(CGRectGetMidX(pad),CGRectGetMidY(pad));CGFloat sz=38;CGContextRef c=UIGraphicsGetCurrentContext();CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();NSArray* colors=@[(__bridge id)col(0x180b1b).CGColor,(__bridge id)col(0x57304a).CGColor];CGGradientRef grad=CGGradientCreateWithColors(cs,(__bridge CFArrayRef)colors,nullptr);
        CGContextSaveGState(c);CGContextAddEllipseInRect(c,CGRectMake(cx.x-sz/2,cx.y-sz/2,sz,sz));CGContextClip(c);CGContextDrawRadialGradient(c,grad,CGPointMake(cx.x,cx.y-7),2,cx,sz*.60,kCGGradientDrawsAfterEndLocation);CGContextRestoreGState(c);CGGradientRelease(grad);CGColorSpaceRelease(cs);
        label(labels[j],CGRectMake(x,y+45,43,15),10,gold(),true);lamp(CGPointMake(x+47,y+52),on);
        [self add:CGRectMake(x,y,52,60) action:Action::Modifier a:j b:0];
    }
    for(int j=0;j<3;++j){CGFloat x=26+80*j;CGRect r=CGRectMake(x,209,76,44);knobDraw(CGRectMake(x+20,206,36,36),j==0?cfg.voicing/2.f:j==1?cfg.spread/2.f:cfg.inversion/5.f);
        label(j==0?@"VOICING":j==1?@"SPREAD":@"INVERT",CGRectMake(x,242,76,13),9,gold(),true);
        [self add:r action:j==0?Action::Voice:j==1?Action::Spread:Action::Invert a:0 b:0];}
    [self btn:CGRectMake(295,63,236,39) text:[self name:_track] action:Action::Preset a:_track b:0 selected:false];
    CGRect glass=CGRectMake(295,108,236,104);if(![self help:glass])[self orbit:glass];
    constexpr const char* notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    constexpr const char* scale[]={"MAJ","MIN","DOR","MIX","HMIN","LYD","PHR","MMIN"};
    [self btn:CGRectMake(295,217,48,35) text:ns(notes[cfg.key]) action:Action::Key a:0 b:0 selected:false];
    [self btn:CGRectMake(347,217,55,35) text:ns(scale[cfg.scale]) action:Action::Scale a:0 b:0 selected:false];
    [self btn:CGRectMake(406,217,51,35) text:@"LOCK" action:Action::Lock a:0 b:0 selected:cfg.keyLock];
    [self btn:CGRectMake(461,217,70,35) text:ns(chord::modeNames[cfg.mode]) action:Action::Mode a:0 b:0 selected:cfg.mode!=0];
    label(@"PERFORMANCE / FX",CGRectMake(559,58,260,14),10,gold(),true);
    NSArray* fxs=@[@"CHORUS",@"DELAY",@"REVERB"];int ids[]={ChorusMix,DelayMix,ReverbMix};for(int j=0;j<3;++j){float v=e.get(ids[j]);[self knob:CGRectMake(557+91*j,74,89,71) title:fxs[j] value:v valueText:[NSString stringWithFormat:@"%d%%",int(v*100)] action:Action::ParamDial a:ids[j] b:0 fx:true];}
    NSArray* ps=@[@"STRUM",@"SLOP",@"HARP"];int pv[]={perf.strum,perf.slop,perf.harp};for(int j=0;j<3;++j)[self knob:CGRectMake(557+91*j,145,89,65) title:ps[j] value:pv[j]/127.f valueText:[NSString stringWithFormat:@"%d",pv[j]] action:Action::Perf a:j b:0 fx:false];
    [self btn:CGRectMake(559,216,87,36) text:perf.arp?(perf.fast?@"ARP 1/16":@"ARP 1/8"):@"ARP OFF" action:Action::Arp a:0 b:0 selected:perf.arp];
    [self btn:CGRectMake(650,216,85,36) text:perf.down?@"DOWN":@"UP" action:Action::ArpDir a:0 b:0 selected:perf.down];
    [self btn:CGRectMake(739,216,84,36) text:perf.octave?@"2 OCT":@"1 OCT" action:Action::ArpOct a:0 b:0 selected:perf.octave];
}
-(void)seqSurface {
    panel(CGRectMake(17,55,815,206));int bars=_studio->bars();_bar=std::min(_bar,bars-1);
    [self btn:CGRectMake(24,61,38,31) text:@"−" action:Action::Bpm a:-5 b:0 selected:false];label([NSString stringWithFormat:@"%d BPM",_studio->bpm()],CGRectMake(63,61,77,31),12,gold(),true);
    [self btn:CGRectMake(140,61,38,31) text:@"+" action:Action::Bpm a:5 b:0 selected:false];
    [self btn:CGRectMake(186,61,76,31) text:[NSString stringWithFormat:@"%d BAR%@",bars,bars>1?@"S":@""] action:Action::Length a:0 b:0 selected:false];
    [self btn:CGRectMake(269,61,88,31) text:_studio->quantized()?@"Q 1/16 ✓":@"Q OFF" action:Action::Quant a:0 b:0 selected:_studio->quantized()];
    for(int j=0;j<bars;++j)[self btn:CGRectMake(365+51*j,61,47,31) text:[NSString stringWithFormat:@"BAR %d",j+1] action:Action::SeqBar a:j b:0 selected:_bar==j];
    label([NSString stringWithFormat:@"STEP ROOT %d",_root],CGRectMake(572,61,138,31),11,dim(),true);
    [self btn:CGRectMake(719,61,105,31) text:@"CLEAR TRACK" action:Action::Clear a:_track b:0 selected:false];
    int playStep=_studio->position()/mo::Step;const CGFloat gx=180,sw=40;
    for(int t=0;t<mo::Tracks;++t){
        CGFloat y=97+t*39;auto mask=_studio->steps(t);fill(CGRectMake(24,y,800,35),t==_track?0x302034:0x1b101c,5);
        label([NSString stringWithFormat:@"%d %@",t+1,[self name:t]],CGRectMake(29,y,86,35),10,gold(),true,NSTextAlignmentLeft);
        [self add:CGRectMake(24,y,89,35) action:Action::Track a:t b:0];
        [self btn:CGRectMake(116,y+3,29,28) text:@"M" action:Action::Mute a:t b:0 selected:_studio->muted(t)];
        [self btn:CGRectMake(148,y+3,29,28) text:@"S" action:Action::Solo a:t b:0 selected:_studio->solo(t)];
        for(int step=0;step<16;++step){int absolute=_bar*16+step;bool on=mask&(uint64_t(1)<<absolute);CGRect r=CGRectMake(gx+sw*step,y+4,sw-3,27);
            fill(r,on?0x8850a0:(step%4==0?0x492b47:0x302031),5);stroke(r,on?0xca8de9:0x59405a,5);if(_studio->playing()&&playStep==absolute)stroke(CGRectInset(r,1,1),0xffcb70,4,2);
            label([NSString stringWithFormat:@"%d",step+1],r,10,on?col(0xffeaff):dim(),true);[self add:r action:Action::Step a:t b:absolute];}
    }
}
-(float)modelValue:(int)id{
    auto p=_studio->engine(_track).snapshot().patch;
    if(id==0)return float(_frame)/15;if(id==1)return float(_harmonic)/47;if(id==7)return _allFrames?1:0;if(id==8)return float(_partial)/5;
    ModelField f=id==2?ModelField::Harmonic:id>=3&&id<=5?ModelField::Noise:id==6?ModelField::Duration:id==9?ModelField::PartialRatio:ModelField::PartialLevel;
    int index=id==2?_harmonic:id>=3&&id<=5?id-3:id>=9?_partial:0;return spectralui::normalized(f,spectralui::actual(p,f,_frame,index));
}
-(void)editSurface {
    panel(CGRectMake(17,55,214,206));panel(CGRectMake(238,55,594,206));
    [self btn:CGRectMake(26,63,196,35) text:[self name:_track] action:Action::Preset a:_track b:0 selected:false];
    [self btn:CGRectMake(26,103,94,34) text:@"FILES" action:Action::Files a:_track b:0 selected:false];
    [self btn:CGRectMake(125,103,97,34) text:[NSString stringWithFormat:@"VOL %d%%",int(_studio->level(_track)*100)] action:Action::Level a:_track b:0 selected:false];
    CGRect glass=CGRectMake(26,142,196,111);if(![self help:glass])[self orbit:glass];
    [self btn:CGRectMake(247,61,43,31) text:@"‹" action:Action::EditPage a:-1 b:0 selected:false];[self btn:CGRectMake(779,61,44,31) text:@"›" action:Action::EditPage a:1 b:0 selected:false];
    label([NSString stringWithFormat:@"%@  %d/%lu",ns(_pages[_editPage].first),_editPage+1,(unsigned long)_pages.size()],CGRectMake(293,61,480,31),12,gold(),true);
    auto& e=_studio->engine(_track);const auto& ids=_pages[_editPage].second;
    if(!ids.empty())for(int j=0;j<int(ids.size());++j){int i=ids[j];CGRect r=CGRectMake(246+96*(j%6),93+81*(j/6),94,80);std::string v=paramDisplay(i,e.get(i));[self knob:r title:ns(paramName(i)) value:e.get(i) valueText:ns(v) action:Action::ParamDial a:i b:0 fx:false];}
    else {
        NSArray* labels=@[@"FRAME",@"HARMONIC",@"LEVEL",@"LOW NOISE",@"MID NOISE",@"HIGH NOISE",@"EVOLUTION",@"ALL FRAMES",@"PARTIAL",@"RATIO",@"LEVEL"];
        int first=_editPage==int(_pages.size())-2?0:8,last=first==0?8:11;
        for(int i=first;i<last;++i){int j=i-first;float v=[self modelValue:i];NSString* val=i==0?[NSString stringWithFormat:@"%d/16",_frame+1]:i==1?[NSString stringWithFormat:@"%d/48",_harmonic+1]:i==7?(_allFrames?@"ALL":@"ONE"):i==8?[NSString stringWithFormat:@"%d/6",_partial+1]:[NSString stringWithFormat:@"%.2f",v];
            [self knob:CGRectMake(246+96*(j%6),93+81*(j/6),94,80) title:labels[i] value:v valueText:val action:Action::Model a:i b:0 fx:false];}
        if(first==8)para(@"Extra oscillators: choose one of six partials, then adjust frequency ratio and amplitude. Frame and all-frame settings carry over.",CGRectMake(255,178,554,68),13,dim());
    }
}
-(void)keyboard{
    CGRect kr=CGRectMake(22,272,806,100);fill(kr,0x090409,8);stroke(kr,0x633a5b,8);
    constexpr int white[]={0,2,4,5,7,9,11};CGFloat w=kr.size.width/14;std::array<bool,128> active{};
    for(const auto& v:_studio->engine(_track).orbitVoices())if(v.active&&!v.releasing)active[v.note]=true;
    for(int j=0;j<14;++j){int n=_octave+white[j%7]+12*(j/7);CGRect r=CGRectMake(kr.origin.x+j*w+1,kr.origin.y+1,w-2,kr.size.height-2);imageAt(@"key-purple",r);
        if(active[n]||_pressed[n])keyLight(r);
        constexpr const char* nm[]={"C","D","E","F","G","A","B"};label([NSString stringWithFormat:@"%s%d",nm[j%7],n/12-1],CGRectMake(r.origin.x,CGRectGetMaxY(r)-20,r.size.width,18),10,col(0xf5d9f1),true);
        [self add:r action:Action::Octave a:n b:1];
    }
    for(int j=0;j<14;++j){int p=j%7;if(p==2||p==6)continue;int n=_octave+white[p]+1+12*(j/7);CGRect r=CGRectMake(kr.origin.x+(j+1)*w-w*.30,kr.origin.y+1,w*.60,kr.size.height*.63);imageAt(@"key-black",r);if(active[n]||_pressed[n])keyLight(r);[self add:r action:Action::Octave a:n b:1];}
    label(@"− OCT",CGRectMake(25,373,62,14),9,dim(),true);[self add:CGRectMake(20,367,75,23) action:Action::Octave a:-12 b:0];
    label(@"+ OCT",CGRectMake(754,373,72,14),9,dim(),true);[self add:CGRectMake(752,367,78,23) action:Action::Octave a:12 b:0];
    label(_studio->full()?@"CLIP FULL":@"SATURN MOBILE",CGRectMake(110,373,630,14),9,dim(),true);
}
-(void)drawRect:(CGRect)rect {
    (void)rect;if(!_studio)return;_hits.clear();
    CGContextRef c=UIGraphicsGetCurrentContext();CGContextSaveGState(c);CGContextTranslateCTM(c,_offset.x,_offset.y);CGContextScaleCTM(c,_scale,_scale);
    imageAt(@"engine-shell",CGRectMake(0,0,W,H));[self header];
    if(_page==0)[self playSurface];else if(_page==1)[self seqSurface];else [self editSurface];[self keyboard];
    CGContextRestoreGState(c);
}
-(Target)hit:(CGPoint)p found:(bool*)found {for(auto it=_hits.rbegin();it!=_hits.rend();++it)if(CGRectContainsPoint(it->rect,p)){*found=true;return *it;}*found=false;return {};}
-(void)lessonFor:(Target)h {
    if(!_learn)return;_lessonRect=h.rect;_lessonParam=-1;_lessonControl=-1;
    if(h.action==Action::ParamDial)_lessonParam=h.a;else if(h.action==Action::Modifier)_lessonControl=learn::Dim+h.a;else if(h.action==Action::Voice)_lessonControl=learn::Voicing;else if(h.action==Action::Spread)_lessonControl=learn::Spread;else if(h.action==Action::Perf)_lessonControl=learn::Strum+h.a;else if(h.action==Action::Key)_lessonControl=learn::Key;else if(h.action==Action::Scale)_lessonControl=learn::Scale;else if(h.action==Action::Lock)_lessonControl=learn::Lock;else if(h.action==Action::Arp)_lessonControl=learn::ArpRate;else if(h.action==Action::ArpDir)_lessonControl=learn::ArpDirection;else if(h.action==Action::ArpOct)_lessonControl=learn::ArpOctave;else if(h.action==Action::Model){constexpr int c[]={learn::Frame,learn::Harmonic,learn::HarmonicLevel,learn::LowNoise,learn::MidNoise,learn::HighNoise,learn::Evolution,learn::AllFrames,learn::Ratio,learn::Ratio,learn::PartialLevel};_lessonControl=c[h.a];}
}
-(void)changeModel:(int)id value:(float)v {
    v=clamp(v);if(id==0){_frame=spectralui::selection(v,Frames);return;}if(id==1){_harmonic=spectralui::selection(v,Harmonics);return;}if(id==7){_allFrames=v>=.5;return;}if(id==8){_partial=spectralui::selection(v,Partials);return;}
    ModelField f=id==2?ModelField::Harmonic:id>=3&&id<=5?ModelField::Noise:id==6?ModelField::Duration:id==9?ModelField::PartialRatio:ModelField::PartialLevel;
    int index=id==2?_harmonic:id>=3&&id<=5?id-3:id>=9?_partial:0;_studio->engine(_track).editModel(f,_allFrames?-1:_frame,index,spectralui::fromNorm(f,v));
}
-(void)trigger:(Target)h gesture:(Gesture&)g {
    auto cfg=_studio->settings(_track);auto& e=_studio->engine(_track);auto perf=e.performanceSettings();[self lessonFor:h];
    switch(h.action){
        case Action::Page:_page=h.a;_lessonParam=_lessonControl=-1;break;
        case Action::Track:if(_track!=h.a){[self releaseTouches];_track=h.a;_lessonParam=_lessonControl=-1;}break;
        case Action::Transport:_studio->send({mo::Play});break;case Action::Rec:_studio->send({mo::Record});break;
        case Action::Share:[_controller share];break;case Action::Learn:_learn=!_learn;_lessonParam=-1;_lessonControl=_learn?learn::Welcome:-1;break;
        case Action::Preset:[_controller choosePreset:h.a];break;case Action::Files:[_controller showFiles:h.a];break;
        case Action::Modifier:if(!chord::liveBuilder(cfg.mode))cfg.mode=5;_studio->changeHarmony(_track,chord::modifier(cfg,h.a));break;
        case Action::Voice:_studio->changeHarmony(_track,chord::modifier(cfg,11));break;case Action::Spread:_studio->changeHarmony(_track,chord::modifier(cfg,12));break;
        case Action::Invert:_studio->changeHarmony(_track,chord::modifier(cfg,9));break;
        case Action::Key:cfg.key=(cfg.key+1)%12;_studio->changeHarmony(_track,cfg);break;
        case Action::Scale:cfg.scale=(cfg.scale+1)%8;_studio->changeHarmony(_track,cfg);break;
        case Action::Lock:_studio->changeHarmony(_track,chord::modifier(cfg,10));break;
        case Action::Mode:cfg.mode=cfg.mode==5?0:cfg.mode==0?7:5;_studio->changeHarmony(_track,cfg);break;
        case Action::Octave:if(h.b){g.note=h.a;_pressed[h.a]=true;_root=h.a;[_controller note:h.a velocity:100 track:g.track];}else{_octave=chord::limit(_octave+h.a,24,96);}break;
        case Action::ParamDial:g.value=e.get(h.a);break;
        case Action::Perf:g.value=(h.a==0?perf.strum:h.a==1?perf.slop:perf.harp)/127.f;break;
        case Action::Arp:if(!perf.arp){perf.arp=true;perf.fast=false;}else if(!perf.fast)perf.fast=true;else perf.arp=false;e.setPerformanceSettings(perf);break;
        case Action::ArpDir:perf.down=!perf.down;e.setPerformanceSettings(perf);break;case Action::ArpOct:perf.octave=!perf.octave;e.setPerformanceSettings(perf);break;
        case Action::SeqBar:_bar=h.a;break;case Action::Step:_studio->send({mo::StepToggle,h.a,h.b,_root});break;
        case Action::Bpm:_studio->send({mo::Tempo,0,_studio->bpm()+h.a});break;case Action::Length:_studio->send({mo::Bars,0,_studio->bars()==4?1:_studio->bars()*2});break;case Action::Quant:_studio->send({mo::Quantize});break;
        case Action::Clear:[_controller clearTrack:h.a];break;case Action::Mute:_studio->send({mo::Mute,h.a});break;case Action::Solo:_studio->send({mo::Solo,h.a});break;
        case Action::Level:g.value=_studio->level(h.a);break;
        case Action::EditPage:_editPage=chord::wrap(_editPage+h.a,int(_pages.size()));_lessonParam=_lessonControl=-1;break;
        case Action::Model:g.value=[self modelValue:h.a];break;
        default:break;
    }
}
-(void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{
    (void)event;if(!_studio)return;for(UITouch* touch in touches){CGPoint p=[self point:touch];bool found;Target h=[self hit:p found:&found];if(!found)continue;Gesture g;g.target=h;g.track=_track;g.y=p.y;[self trigger:h gesture:g];_gestures[(__bridge void*)touch]=g;}[self setNeedsDisplay];
}
-(void)move:(UITouch*)touch end:(bool)end{
    auto it=_gestures.find((__bridge void*)touch);if(it==_gestures.end())return;auto& g=it->second;auto h=g.target;CGPoint p=[self point:touch];
    if(h.action==Action::Octave&&h.b){bool found;auto t=[self hit:p found:&found];int n=found&&t.action==Action::Octave&&t.b?t.a:-1;
        if(end)n=-1;
        if(n!=g.note){if(g.note>=0){_pressed[g.note]=false;[_controller note:g.note velocity:0 track:g.track];}g.note=n;if(n>=0){_pressed[n]=true;_root=n;[_controller note:n velocity:100 track:g.track];}}}
    else if(h.action==Action::ParamDial||h.action==Action::Perf||h.action==Action::Level||h.action==Action::Model){
        float v=clamp(g.value+(g.y-p.y)/103.f);auto& e=_studio->engine(g.track);
        if(h.action==Action::ParamDial){if(!end||fabs(p.y-g.y)>1)e.set(h.a,v);}
        else if(h.action==Action::Perf){auto s=e.performanceSettings();int k=int(v*127);if(h.a==0)s.strum=k;else if(h.a==1)s.slop=k;else s.harp=k;e.setPerformanceSettings(s);}
        else if(h.action==Action::Level)_studio->setLevel(h.a,v);
        else if(end){if(h.a==7&&fabs(p.y-g.y)<3)v=1-g.value;[self changeModel:h.a value:v];}
    }
    if(end)_gestures.erase(it);
}
-(void)touchesMoved:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{(void)event;for(UITouch* t in touches)[self move:t end:false];[self setNeedsDisplay];}
-(void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{(void)event;for(UITouch* t in touches)[self move:t end:true];[self setNeedsDisplay];}
-(void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event{(void)event;for(UITouch* t in touches)[self move:t end:true];[self setNeedsDisplay];}
-(void)releaseTouches{for(auto& [k,g]:_gestures)if(g.note>=0)[_controller note:g.note velocity:0 track:g.track];_gestures.clear();_pressed.fill(false);}
@end

@interface PresetList : UITableViewController<UISearchResultsUpdating>
@property(nonatomic,copy) NSArray<NSString*>* labels;
@property(nonatomic,copy) NSArray<NSString*>* paths;
@property(nonatomic,copy) void(^picked)(NSString*);
@end
@implementation PresetList {
    NSArray<NSNumber*>* _visible;
    UISearchController* _search;
}
-(void)viewDidLoad{
    [super viewDidLoad];self.title=@"Saturn sounds";self.tableView.backgroundColor=col(0x190e1b);self.tableView.separatorColor=col(0x57344d);
    self.navigationController.navigationBar.standardAppearance.backgroundColor=col(0x261327);
    self.navigationItem.leftBarButtonItem=[[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemCancel target:self action:@selector(close)];
    _search=[[UISearchController alloc] initWithSearchResultsController:nil];_search.searchResultsUpdater=self;_search.obscuresBackgroundDuringPresentation=NO;_search.searchBar.placeholder=@"Find a patch";self.navigationItem.searchController=_search;self.navigationItem.hidesSearchBarWhenScrolling=NO;self.definesPresentationContext=YES;[self updateSearchResultsForSearchController:_search];
}
-(void)close{[self dismissViewControllerAnimated:YES completion:nil];}
-(void)updateSearchResultsForSearchController:(UISearchController*)searchController{
    NSString* query=searchController.searchBar.text?:@"";NSMutableArray* rows=[NSMutableArray array];for(NSUInteger i=0;i<self.labels.count;++i)if(!query.length||[self.labels[i] localizedCaseInsensitiveContainsString:query])[rows addObject:@(i)];_visible=rows;[self.tableView reloadData];
}
-(NSInteger)tableView:(UITableView*)tableView numberOfRowsInSection:(NSInteger)section{(void)tableView;(void)section;return _visible.count;}
-(UITableViewCell*)tableView:(UITableView*)tableView cellForRowAtIndexPath:(NSIndexPath*)indexPath{
    UITableViewCell* c=[tableView dequeueReusableCellWithIdentifier:@"preset"];if(!c)c=[[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:@"preset"];
    c.backgroundColor=col(0x27162a);c.textLabel.textColor=gold();c.textLabel.text=self.labels[_visible[indexPath.row].unsignedIntegerValue];return c;
}
-(void)tableView:(UITableView*)tableView didSelectRowAtIndexPath:(NSIndexPath*)indexPath{(void)tableView;NSString* path=self.paths[_visible[indexPath.row].unsignedIntegerValue];auto callback=self.picked;[self dismissViewControllerAnimated:YES completion:^{if(callback)callback(path);}];}
@end

@implementation SaturnController {
    std::unique_ptr<mo::Studio> _studio;
    SaturnView* _surface;
    AVAudioEngine* _audio;
    AVAudioSourceNode* _source;
    MIDIClientRef _client;
    MIDIPortRef _port;
    NSMutableSet<NSNumber*>* _connected;
    std::array<std::array<int,128>,mo::Tracks> _held;
    std::array<std::array<int,128>,16> _midiTrack;
    int _importTrack;
    bool _paused,_exporting,_handlingRoute;
}
-(mo::Studio*)studio{return _studio.get();}
-(NSURL*)documents{return [[[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask] firstObject];}
-(NSURL*)currentJam{return [[self documents] URLByAppendingPathComponent:@"Last Jam.saturnjam"];}
-(void)notice:(NSString*)title text:(NSString*)body{
    if(self.presentedViewController){NSLog(@"%@: %@",title,body);return;}
    UIAlertController* a=[UIAlertController alertControllerWithTitle:title message:body preferredStyle:UIAlertControllerStyleAlert];[a addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];[self presentViewController:a animated:YES completion:nil];
}
-(void)viewDidLoad{
    [super viewDidLoad];self.view.backgroundColor=col(0x080408);self.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
    _studio=std::make_unique<mo::Studio>();for(auto& track:_held)track.fill(0);for(auto& channel:_midiTrack)channel.fill(-1);
    // Reuse the exact desktop sound files. Four independent synths, no generated replacement sounds.
    NSURL* dir=[[NSBundle mainBundle].resourceURL URLByAppendingPathComponent:@"Presets" isDirectory:YES];
    auto presets=scanPresets({},std::filesystem::path(dir.fileSystemRepresentation));
    std::array<std::string,4> initial={"Prism Poly","Molten Bass","Bedroom Poly","Glass Bass"};
    for(int i=0;i<mo::Tracks;++i){for(auto& p:presets)if(p.name==initial[i]){NSData* d=[NSData dataWithContentsOfFile:ns(p.path.string())];Snapshot s;std::string err;if(d&&decode(d.bytes,d.length,s,err))_studio->loadSound(i,s);break;}
        if(i==1||i==3){auto h=_studio->settings(i);h.mode=0;_studio->changeHarmony(i,h);}}
    _studio->quiesce();
    NSData* stored=[NSData dataWithContentsOfURL:[self currentJam]];if(stored){mo::Session s;std::string err;if(mo::loadSession(stored.bytes,stored.length,s,err))_studio->restore(s);}
    _surface=[[SaturnView alloc] initWithFrame:self.view.bounds];_surface.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;_surface.controller=self;[self.view addSubview:_surface];
    [self setupMIDI];[self resumeAudio];
    NSNotificationCenter* nc=NSNotificationCenter.defaultCenter;
    [nc addObserver:self selector:@selector(interrupted:) name:AVAudioSessionInterruptionNotification object:nil];
    [nc addObserver:self selector:@selector(routeChanged:) name:AVAudioSessionRouteChangeNotification object:nil];
}
-(BOOL)prefersStatusBarHidden{return YES;}
-(UIRectEdge)preferredScreenEdgesDeferringSystemGestures{return UIRectEdgeBottom;}
-(BOOL)prefersHomeIndicatorAutoHidden{return YES;}
-(UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskLandscape;}
-(void)stopAudio{
    _paused=true;if(_audio){[_audio stop];_audio=nil;_source=nil;}[_surface releaseTouches];for(auto& a:_held)a.fill(0);for(auto& a:_midiTrack)a.fill(-1);if(_studio)_studio->quiesce();
}
-(void)resumeAudio{
    if(!_studio||_audio.running)return;_paused=false;
    NSError* err=nil;AVAudioSession* session=AVAudioSession.sharedInstance;
    if(![session setCategory:AVAudioSessionCategoryPlayback mode:AVAudioSessionModeDefault options:0 error:&err]||![session setPreferredSampleRate:48000 error:&err]||![session setPreferredIOBufferDuration:0.005333 error:&err]||![session setActive:YES error:&err]){
        [self notice:@"Audio could not start" text:err.localizedDescription?:@"Check the current audio route."];_paused=true;return;
    }
    double rate=session.sampleRate>0?session.sampleRate:48000;_studio->setRate(rate);
    AVAudioFormat* format=[[AVAudioFormat alloc] initStandardFormatWithSampleRate:rate channels:2];mo::Studio* raw=_studio.get();
    _audio=[AVAudioEngine new];_source=[[AVAudioSourceNode alloc] initWithFormat:format renderBlock:^OSStatus(BOOL* silence,const AudioTimeStamp* timestamp,AVAudioFrameCount frames,AudioBufferList* output){
        (void)timestamp;
        if(output->mNumberBuffers<2||!output->mBuffers[0].mData||!output->mBuffers[1].mData){for(UInt32 i=0;i<output->mNumberBuffers;++i)if(output->mBuffers[i].mData)memset(output->mBuffers[i].mData,0,output->mBuffers[i].mDataByteSize);if(silence)*silence=YES;return noErr;}
        raw->render((float*)output->mBuffers[0].mData,(float*)output->mBuffers[1].mData,(int)frames);if(silence)*silence=NO;return noErr;
    }];
    [_audio attachNode:_source];[_audio connect:_source to:_audio.mainMixerNode format:format];[_audio prepare];
    if(![_audio startAndReturnError:&err]){_audio=nil;_source=nil;_paused=true;[self notice:@"Audio failed" text:err.localizedDescription?:@"Try a different audio route."];}
}
-(void)interrupted:(NSNotification*)n{
    NSNumber* type=n.userInfo[AVAudioSessionInterruptionTypeKey];if(type.unsignedIntegerValue==AVAudioSessionInterruptionTypeBegan){[self saveAndPause];}
    else if(UIApplication.sharedApplication.applicationState==UIApplicationStateActive)[self resumeAudio];
}
-(void)routeChanged:(NSNotification*)n{
    if(_paused||_handlingRoute||!_audio)return;
    NSNumber* reason=n.userInfo[AVAudioSessionRouteChangeReasonKey];if(reason.unsignedIntegerValue==AVAudioSessionRouteChangeReasonCategoryChange)return;
    _handlingRoute=true;dispatch_async(dispatch_get_main_queue(),^{[self stopAudio];if(UIApplication.sharedApplication.applicationState==UIApplicationStateActive)[self resumeAudio];self->_handlingRoute=false;});
}
-(void)saveAndPause{
    if(!_studio)return;[self stopAudio];auto b=mo::saveSession(_studio->snapshot());NSData* data=[NSData dataWithBytes:b.data() length:b.size()];
    [data writeToURL:[self currentJam] options:NSDataWritingAtomic error:nullptr];[AVAudioSession.sharedInstance setActive:NO error:nullptr];
}
-(void)note:(int)n velocity:(int)v track:(int)t{
    if(!_studio||_paused||n<0||n>127||t<0||t>=mo::Tracks)return;int& count=_held[t][n];
    if(v){if(count++==0)_studio->send({mo::On,t,n,v});}else if(count&&--count==0)_studio->send({mo::Off,t,n});
}
-(void)setupMIDI{
    _connected=[NSMutableSet new];__weak SaturnController* weakSelf=self;
    OSStatus status=MIDIClientCreateWithBlock(CFSTR("Saturn Mobile"),&_client,^(const MIDINotification* message){(void)message;dispatch_async(dispatch_get_main_queue(),^{[weakSelf connectSources];});});
    if(status!=noErr)return;
    status=MIDIInputPortCreateWithBlock(_client,CFSTR("Saturn input"),&_port,^(const MIDIPacketList* list,void* connection){(void)connection;
        const MIDIPacket* packet=&list->packet[0];for(UInt32 p=0;p<list->numPackets;++p){uint8_t running=0;int count=0;uint8_t args[2]={};for(UInt16 j=0;j<packet->length;++j){uint8_t data=packet->data[j];if(data>=0xf8)continue;if(data&0x80){running=data<0xf0?data:0;count=0;continue;}if(!running)continue;
            uint8_t type=running&0xf0;int needed=(type==0xc0||type==0xd0)?1:2;args[count++]=data;if(count==needed){count=0;if(type==0x80||type==0x90){int ch=running&15,n=args[0],vel=type==0x80?0:args[1];dispatch_async(dispatch_get_main_queue(),^{[weakSelf midiNote:n velocity:vel channel:ch];});}}}packet=MIDIPacketNext(packet);}
    });if(status==noErr)[self connectSources];
}
-(void)connectSources{
    if(!_port)return;NSMutableSet* present=[NSMutableSet new];
    for(ItemCount i=0;i<MIDIGetNumberOfSources();++i){MIDIEndpointRef e=MIDIGetSource(i);NSNumber* idn=@(e);[present addObject:idn];if(![_connected containsObject:idn]&&MIDIPortConnectSource(_port,e,nullptr)==noErr)[_connected addObject:idn];}
    // A removed device may not send releases.
    bool removed=false;for(NSNumber* e in [_connected copy])if(![present containsObject:e]){MIDIPortDisconnectSource(_port,e.unsignedIntValue);[_connected removeObject:e];removed=true;}
    if(removed)for(int ch=0;ch<16;++ch)for(int n=0;n<128;++n)if(_midiTrack[ch][n]>=0){[self note:n velocity:0 track:_midiTrack[ch][n]];_midiTrack[ch][n]=-1;}
}
-(void)midiNote:(int)n velocity:(int)v channel:(int)ch{
    if(_paused||n<0||n>127||ch<0||ch>=16)return;int& old=_midiTrack[ch][n];if(v){if(old>=0)[self note:n velocity:0 track:old];old=_surface.track;[self note:n velocity:v track:old];}else if(old>=0){[self note:n velocity:0 track:old];old=-1;}
}
-(void)loadSoundData:(NSData*)d track:(int)track{
    Snapshot s;std::string err;if(!d||!decode(d.bytes,d.length,s,err)){[self notice:@"Cannot open sound" text:ns(err)];return;}
    [self stopAudio];_studio->loadSound(track,s);[self resumeAudio];[_surface setNeedsDisplay];
}
-(void)choosePreset:(int)track{
    NSURL* bundle=[[NSBundle mainBundle].resourceURL URLByAppendingPathComponent:@"Presets" isDirectory:YES];NSURL* user=[[self documents] URLByAppendingPathComponent:@"Presets" isDirectory:YES];
    auto entries=scanPresets(user.fileSystemRepresentation,bundle.fileSystemRepresentation);
    NSMutableArray* names=[NSMutableArray new];NSMutableArray* files=[NSMutableArray new];
    for(auto& p:entries){[names addObject:[NSString stringWithFormat:@"%@  /  %@",ns(p.bank),ns(p.name)]];[files addObject:ns(p.path.string())];}
    if(!names.count){[self notice:@"No sounds" text:@"The bundled preset folder could not be read."];return;}
    PresetList* picker=[PresetList new];picker.labels=names;picker.paths=files;__weak SaturnController* weakSelf=self;
    picker.picked=^(NSString* p){[weakSelf loadSoundData:[NSData dataWithContentsOfFile:p] track:track];};
    UINavigationController* nav=[[UINavigationController alloc] initWithRootViewController:picker];nav.modalPresentationStyle=UIModalPresentationFormSheet;[self presentViewController:nav animated:YES completion:nil];
}
-(void)showFiles:(int)track{
    _importTrack=track;UIDocumentPickerViewController* picker=[[UIDocumentPickerViewController alloc] initForOpeningContentTypes:@[[UTType typeWithIdentifier:@"public.data"]] asCopy:YES];picker.delegate=self;picker.allowsMultipleSelection=NO;[self presentViewController:picker animated:YES completion:nil];
}
-(void)documentPicker:(UIDocumentPickerViewController*)controller didPickDocumentsAtURLs:(NSArray<NSURL*>*)urls{
    (void)controller;NSURL* url=urls.firstObject;if(!url)return;BOOL access=[url startAccessingSecurityScopedResource];NSString* ext=url.pathExtension.lowercaseString;
    NSData* data=nil;if([ext isEqualToString:@"saturn"]||[ext isEqualToString:@"saturnjam"]){NSNumber* size=nil;[url getResourceValue:&size forKey:NSURLFileSizeKey error:nullptr];if(size.unsignedLongLongValue<=140000)data=[NSData dataWithContentsOfURL:url];}
    if(access)[url stopAccessingSecurityScopedResource];
    if([ext isEqualToString:@"saturnjam"]){mo::Session s;std::string err;if(!data||!mo::loadSession(data.bytes,data.length,s,err)){[self notice:@"Cannot open jam" text:ns(err)];return;}[self stopAudio];_studio->restore(s);[self resumeAudio];}
    else if([ext isEqualToString:@"saturn"])[self loadSoundData:data track:_importTrack];
    else [self notice:@"Choose a Saturn file" text:@"This build opens .saturn patches and .saturnjam projects. Sample reconstruction on iOS is planned separately."];
}
-(void)clearTrack:(int)track{
    UIAlertController* a=[UIAlertController alertControllerWithTitle:@"Clear this track?" message:@"This removes its recorded notes, but keeps its sound." preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Cancel" style:UIAlertActionStyleCancel handler:nil]];[a addAction:[UIAlertAction actionWithTitle:@"Clear" style:UIAlertActionStyleDestructive handler:^(UIAlertAction* action){(void)action;self->_studio->send({mo::Clear,track});}]];[self presentViewController:a animated:YES completion:nil];
}
-(void)share{
    if(_exporting)return;
    UIAlertController* a=[UIAlertController alertControllerWithTitle:@"Export to Mac" message:@"Includes your saved multitrack jam, separate MIDI files and Saturn presets. WAV stems are rendered from the final track sounds." preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Cancel" style:UIAlertActionStyleCancel handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"MIDI + presets" style:UIAlertActionStyleDefault handler:^(UIAlertAction* action){(void)action;[self exportWithStems:NO];}]];
    [a addAction:[UIAlertAction actionWithTitle:@"Include WAV stems" style:UIAlertActionStyleDefault handler:^(UIAlertAction* action){(void)action;[self exportWithStems:YES];}]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)exportWithStems:(BOOL)stems{
    if(_exporting)return;_exporting=true;[self saveAndPause];auto session=std::make_shared<mo::Session>(_studio->snapshot());
    NSURL* base=[[[self documents] URLByAppendingPathComponent:@"Exports" isDirectory:YES] URLByAppendingPathComponent:NSUUID.UUID.UUIDString isDirectory:YES];
    NSURL* folder=[base URLByAppendingPathComponent:@"Files" isDirectory:YES];NSURL* archive=[base URLByAppendingPathComponent:@"Saturn-Jam.zip"];
    [self resumeAudio];__weak SaturnController* weakSelf=self;
    UIAlertController* progress=[UIAlertController alertControllerWithTitle:@"Preparing jam" message:@"Rendering export files…" preferredStyle:UIAlertControllerStyleAlert];[self presentViewController:progress animated:YES completion:nil];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        NSString* error=nil;@autoreleasepool{try{mo::exportFolder(*session,folder.fileSystemRepresentation,stems);mo::packageFolder(folder.fileSystemRepresentation,archive.fileSystemRepresentation);std::filesystem::remove_all(folder.fileSystemRepresentation);}catch(const std::exception& e){error=ns(e.what());}}
        dispatch_async(dispatch_get_main_queue(),^{SaturnController* owner=weakSelf;if(!owner)return;owner->_exporting=false;
            [progress dismissViewControllerAnimated:YES completion:^{if(error){[owner notice:@"Export failed" text:error];return;}if(![[NSFileManager defaultManager] fileExistsAtPath:archive.path]){[owner notice:@"Export failed" text:@"No archive was created."];return;}
                UIActivityViewController* share=[[UIActivityViewController alloc] initWithActivityItems:@[archive] applicationActivities:nil];share.popoverPresentationController.sourceView=owner.view;share.popoverPresentationController.sourceRect=CGRectMake(CGRectGetMidX(owner.view.bounds),40,1,1);[owner presentViewController:share animated:YES completion:nil];}];
        });
    });
}
-(void)dealloc{[NSNotificationCenter.defaultCenter removeObserver:self];if(_port)MIDIPortDispose(_port);if(_client)MIDIClientDispose(_client);[_audio stop];}
@end

@interface SaturnScene : UIResponder<UIWindowSceneDelegate>
@property(nonatomic,strong) UIWindow* window;
@end
@implementation SaturnScene
-(void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options{
    (void)session;(void)options;if(![scene isKindOfClass:UIWindowScene.class])return;
    self.window=[[UIWindow alloc] initWithWindowScene:(UIWindowScene*)scene];self.window.rootViewController=[SaturnController new];[self.window makeKeyAndVisible];
}
-(void)sceneDidEnterBackground:(UIScene*)scene{(void)scene;[(SaturnController*)self.window.rootViewController saveAndPause];}
-(void)sceneWillEnterForeground:(UIScene*)scene{(void)scene;[(SaturnController*)self.window.rootViewController resumeAudio];}
-(void)sceneDidDisconnect:(UIScene*)scene{(void)scene;[(SaturnController*)self.window.rootViewController saveAndPause];}
@end
@interface SaturnApp : UIResponder<UIApplicationDelegate>
@end
@implementation SaturnApp
-(BOOL)application:(UIApplication*)app didFinishLaunchingWithOptions:(NSDictionary*)options{(void)app;(void)options;return YES;}
@end
int main(int argc,char** argv){@autoreleasepool{return UIApplicationMain(argc,argv,nil,NSStringFromClass(SaturnApp.class));}}
