#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include <string>
#include <mutex>
#include <fstream>
#include <filesystem>
#include <limits>

namespace ajav {
constexpr float pi=3.14159265358979323846f;
inline float clip(float x,float lo=0,float hi=1){return std::isfinite(x)?std::clamp(x,lo,hi):lo;}
inline float lerp(float a,float b,float f){return a+(b-a)*f;}
enum Piece {Kick,Snare,TomHigh,TomMid,TomFloor,Hat,Crash,Ride,Crash2,Pieces};
inline constexpr const char* pieceNames[]={"Kick","Snare","High tom","Mid tom","Floor tom","Hi-hat","Crash L","Ride","Crash R"};
enum Global {Kit,Human,Overhead,Room,Comp,Master,Groove,Tempo,Swing,Play,Globals};
enum Control {Level,Pan,Tune,Decay,Attack,SampleMix,Mute,Solo,Controls};
constexpr int ParamCount=Globals+Pieces*Controls;
inline int param(int piece,int ctl){return Globals+piece*Controls+ctl;}
inline constexpr const char* controlNames[]={"Level","Pan","Tune","Damping","Attack","Sample blend","Mute","Solo"};
inline constexpr const char* globalNames[]={"Kit","Variation","Overhead","Room","Bus comp","Output","Groove","Tempo","Swing","Preview"};
inline constexpr float globalDefaults[]={0,.36f,.35f,.21f,.16f,.72f,0,.375f,.04f,0};
inline constexpr float pans[]={.5f,.43f,.41f,.53f,.67f,.29f,.18f,.78f,.87f};
inline constexpr float levels[]={.79f,.74f,.64f,.64f,.69f,.54f,.52f,.52f,.50f};
inline constexpr const char* kitNames[]={"Maple Studio","Birch Punch","Vintage Club"};
inline constexpr const char* grooveNames[]={"Studio Rock","Pocket Funk","Shuffle","Heavy Rock","Indie Pop","Half-time","Jazz Ride","Tom Fill","Custom"};
inline constexpr int gmNotes[]={36,38,50,47,43,42,49,51,57};
inline int steps(int p){if(p==Kit)return 3;if(p==Groove)return 9;if(p==Play)return 2;if(p>=Globals&&((p-Globals)%Controls==Mute||(p-Globals)%Controls==Solo))return 2;return 0;}
inline int choice(int p,float x){return int(std::lround(clip(x)*float(std::max(0,steps(p)-1))));}
inline float defaultValue(int p){if(p<Globals)return globalDefaults[p];int k=(p-Globals)/Controls,c=(p-Globals)%Controls;switch(c){case Level:return levels[k];case Pan:return pans[k];case Tune:return .5f;case Decay:return .35f;case Attack:return .55f;default:return 0;}}
inline std::string paramName(int p){if(p<Globals)return globalNames[p];return std::string(pieceNames[(p-Globals)/Controls])+" "+controlNames[(p-Globals)%Controls];}
inline void display(int p,float x,char* b,size_t n){
 if(p==Kit){std::snprintf(b,n,"%s",kitNames[choice(p,x)]);return;}
 if(p==Groove){std::snprintf(b,n,"%s",grooveNames[choice(p,x)]);return;}
 if(p==Tempo){std::snprintf(b,n,"%.0f BPM",60+160*x);return;}
 if(p==Master){std::snprintf(b,n,"%+.1f dB",48*x-36);return;}
 if(p==Play||steps(p)==2){std::snprintf(b,n,"%s",x>.5f?"On":"Off");return;}
 if(p>=Globals){int c=(p-Globals)%Controls;
  if(c==Level){std::snprintf(b,n,"%+.1f dB",36*x-27);return;}
  if(c==Tune){std::snprintf(b,n,"%+.1f st",(x-.5f)*24);return;}
  if(c==Pan){int a=int(std::round((x-.5f)*200));if(a==0)std::snprintf(b,n,"Center");else std::snprintf(b,n,"%d %s",std::abs(a),a<0?"L":"R");return;}
 }
 std::snprintf(b,n,"%.0f%%",100*x);
}
struct Parameters{
 std::array<std::atomic<float>,ParamCount> v{};
 Parameters(){for(int i=0;i<ParamCount;i++)v[i].store(defaultValue(i));}
 float get(int p)const{return p>=0&&p<ParamCount?v[p].load(std::memory_order_relaxed):0;}
 void set(int p,float x){if(p<0||p>=ParamCount)return;int s=steps(p);x=clip(x);if(s>1)x=std::round(x*(s-1))/(s-1);v[p].store(x,std::memory_order_relaxed);}
 std::array<float,ParamCount> snap()const{std::array<float,ParamCount> p{};for(int i=0;i<ParamCount;i++)p[i]=get(i);return p;}
};
struct Sample {
 uint32_t rate=44100,channels=1;std::string name;std::vector<float> data;
 size_t frames()const{return channels?data.size()/channels:0;}
};
inline uint16_t u16(const unsigned char*p){return uint16_t(p[0])|uint16_t(p[1])<<8;}
inline uint32_t u32(const unsigned char*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
inline std::unique_ptr<Sample> readWave(const std::filesystem::path& path,std::string& error){
 std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in){error="Cannot open WAV file";return {};}
 auto len=in.tellg();if(len<44||len>std::streamoff(64*1024*1024)){error="WAV must be between 44 bytes and 64 MB";return {};}
 std::vector<unsigned char> raw(static_cast<size_t>(len));in.seekg(0);if(!in.read(reinterpret_cast<char*>(raw.data()),len)){error="Cannot read WAV file";return {};}
 if(std::memcmp(raw.data(),"RIFF",4)||std::memcmp(raw.data()+8,"WAVE",4)){error="Only little-endian RIFF/WAVE is supported";return {};}
 uint16_t format=0,channels=0,bits=0,align=0;uint32_t rate=0;const unsigned char* data=nullptr;size_t bytes=0;
 for(size_t at=12;at+8<=raw.size();){uint32_t sz=u32(raw.data()+at+4);size_t off=at+8;if(sz>raw.size()-off){error="Invalid WAV chunk length";return {};}
  if(!std::memcmp(raw.data()+at,"fmt ",4)&&sz>=16){auto*q=raw.data()+off;format=u16(q);channels=u16(q+2);rate=u32(q+4);align=u16(q+12);bits=u16(q+14);if(format==0xfffe&&sz>=40)format=u16(q+24);}
  if(!std::memcmp(raw.data()+at,"data",4)){data=raw.data()+off;bytes=sz;}
  at=off+sz+(sz&1);
 }
 if(!data||!rate||rate<8000||rate>192000||channels<1||channels>2||!align||align!=channels*(bits/8)||!((format==1&&(bits==16||bits==24||bits==32))||(format==3&&bits==32))){error="Use mono/stereo PCM 16/24/32-bit or 32-bit float WAV, 8-192 kHz";return {};}
 size_t frames=bytes/align;if(frames<2||frames>size_t(rate)*30){error="Sample length must be 0-30 seconds";return {};}
 auto s=std::make_unique<Sample>();s->rate=rate;s->channels=channels;s->name=path.filename().u8string();s->data.resize(frames*channels);int stride=bits/8;
 for(size_t i=0;i<s->data.size();++i){auto*q=data+i*stride;float x=0;if(format==3){uint32_t value=u32(q);std::memcpy(&x,&value,4);}else if(bits==16)x=float(int16_t(u16(q)))/32768.f;else if(bits==24){int32_t a=int32_t(q[0])|int32_t(q[1])<<8|int32_t(q[2])<<16;if(a&0x800000)a|=int32_t(0xff000000);x=a/8388608.f;}else x=float(int32_t(u32(q)))/2147483648.f;s->data[i]=clip(x,-1,1);}
 return s;
}
class SampleBank {
 std::array<std::atomic<const Sample*>,Pieces> slots{};std::vector<std::unique_ptr<Sample>> retained;std::mutex guard;size_t retainedBytes=0;
public:
 static constexpr size_t MaxBytes=128*1024*1024;
 SampleBank(){for(auto& s:slots)s.store(nullptr);}
 const Sample* get(int k)const{return k>=0&&k<Pieces?slots[k].load(std::memory_order_acquire):nullptr;}
 bool install(int k,std::unique_ptr<Sample> s,std::string& error){
  if(k<0||k>=Pieces||!s||s->channels<1||s->channels>2||s->data.empty()){error="Invalid sample";return false;}
  std::lock_guard<std::mutex> lock(guard);size_t n=s->data.size()*4;if(n>MaxBytes-retainedBytes){error="Sample memory limit reached for this instance";return false;}
  auto ptr=s.get();retained.push_back(std::move(s));retainedBytes+=n;slots[k].store(ptr,std::memory_order_release);return true;
 }
 bool replaceAll(std::array<std::unique_ptr<Sample>,Pieces>& batch){
  std::lock_guard<std::mutex> lock(guard);size_t bytes=0,n=0;for(auto& s:batch)if(s){bytes+=s->data.size()*4;++n;}if(bytes>MaxBytes-retainedBytes)return false;
  retained.reserve(retained.size()+n);for(int k=0;k<Pieces;k++){const Sample*ptr=batch[k].get();if(ptr)retained.push_back(std::move(batch[k]));slots[k].store(ptr,std::memory_order_release);}retainedBytes+=bytes;return true;
 }
 void clear(int k){if(k>=0&&k<Pieces)slots[k].store(nullptr,std::memory_order_release);}
 bool load(int k,const std::filesystem::path& p,std::string& error){auto s=readWave(p,error);return s&&install(k,std::move(s),error);}
};
struct KitSpec{float kick,snare,high,mid,floor,bright,sustain,space;};
inline constexpr KitSpec kits[]={{54,188,157,118,82,.93f,1.0f,.8f},{61,205,169,128,87,1.17f,.84f,.64f},{48,171,140,106,76,.84f,1.15f,1.12f}};
inline constexpr uint16_t patterns[8][Pieces]={
 {0x1111,0x1010,0,0,0,0x5555,0x0001,0,0},
 {0x8189,0x1410,0,0,0,0x7777,0x0001,0,0},
 {0x0441,0x1010,0,0,0,0x5555,0,0x1111,0},
 {0x55d5,0x1010,0,0x4000,0x8000,0x5555,0x0101,0,0x1000},
 {0x1109,0x1010,0,0,0,0x5555,0,0x1111,0x0001},
 {0x0109,0x0100,0,0,0,0x5555,1,0,0},
 {0x1111,0x1008,0,0,0,0x1010,0,0x5555,0},
 {0x0101,0x1010,0x0300,0x0c00,0xf000,0x0055,0x0001,0,0x8000}
};
struct Midi{int offset;uint8_t st,a,b;};
enum Art {Center,Rim,Side,Closed,OpenHat,Pedal,Bell};
constexpr int ModeCount=24,VoiceCount=48;
struct Mode{float re=1,im=0,amp=0,decay=1,cr=1,ci=0,ratio=1;};
struct Voice{
 std::array<Mode,ModeCount> modes{};bool on=false,choked=false;int piece=0,art=0,age=0,life=0,update=0;
 float pitch=60,velocity=1,noise=0,noise2=0,noiseDecay=.99f,noise2Decay=.99f,lo=0,band=0,lpCoeff=.1f,hpCoeff=.02f,transient=0,transDecay=.99f,drop=0,amp=1,blend=0,samplePos=0,sampleStep=1;
 const Sample* sample=nullptr;
};
class Engine{
public:
 Parameters params;SampleBank samples;
 std::array<std::atomic<float>,Pieces> meter{};
 std::array<std::atomic<uint16_t>,Pieces> custom;
 std::atomic<float> peak{0};std::atomic<int> lastPiece{-1},step{-1},audition{-1},auditionVelocity{106},auditionArt{Center};
 float rate=48000;
 Engine(){for(int i=0;i<Pieces;i++)custom[i].store(patterns[0][i]);reset();}
 void prepare(float sr){rate=clip(sr,8000,192000);reset();}
 void reset(){for(auto&v:voices)v={};for(auto&m:meter)m.store(0);delayL.fill(0);delayR.fill(0);write=0;peak=0;lastPiece=-1;step=-1;nextStep=0;countdown=0;compEnvelope=0;pedal=0;audition=-1;}
 void trigger(int piece,int vel,int art=Center){if(piece>=0&&piece<Pieces&&vel>0)strike(piece,vel,art);}
 void midi(uint8_t st,uint8_t a,uint8_t b){
  if((st&240)==0xb0){if(a==4){pedal=b/127.f;if(pedal>.85f)chokeHat();}if(a==120||a==123){for(auto&v:voices)v.on=false;}return;}
  if((st&240)!=0x90||!b)return;
  int p=-1,art=Center;
  switch(a){case 35:case 36:p=Kick;break;case 37:p=Snare;art=Side;break;case 38:p=Snare;break;case 40:p=Snare;art=Rim;break;
   case 48:case 50:p=TomHigh;break;case 45:case 47:p=TomMid;break;case 41:case 43:p=TomFloor;break;
   case 42:p=Hat;art=Closed;break;case 44:p=Hat;art=Pedal;break;case 46:p=Hat;art=pedal>.85f?Closed:OpenHat;break;
   case 49:case 55:p=Crash;break;case 57:case 52:p=Crash2;break;case 51:case 59:p=Ride;break;case 53:p=Ride;art=Bell;break;}
  if(p>=0)strike(p,b,art);
 }
 uint16_t patternRow(int p)const{int g=choice(Groove,params.get(Groove));return g==8?custom[p].load():patterns[g][p];}
 void toggleStep(int p,int s){if(p<0||p>=Pieces||s<0||s>15)return;int g=choice(Groove,params.get(Groove));if(g!=8){for(int k=0;k<Pieces;k++)custom[k].store(patterns[g][k]);params.set(Groove,1);}custom[p].fetch_xor(uint16_t(1u<<s));}
 void render(float*L,float*R,int n,const Midi*events=nullptr,int count=0){
  if(!L||!R||n<=0)return;
  auto p=params.snap();float lev[Pieces],panL[Pieces],panR[Pieces],maxP[Pieces]{};bool anySolo=false;
  for(int k=0;k<Pieces;k++)anySolo|=p[param(k,Solo)]>.5f;
  for(int k=0;k<Pieces;k++){bool audible=p[param(k,Mute)]<.5f&&(!anySolo||p[param(k,Solo)]>.5f);lev[k]=audible?std::pow(10.f,(p[param(k,Level)]*36-27)/20):0;float angle=p[param(k,Pan)]*pi*.5f;panL[k]=std::cos(angle);panR[k]=std::sin(angle);}
  float master=std::pow(10.f,(p[Master]*48-36)/20),maxPeak=0,room=p[Room]*kits[choice(Kit,p[Kit])].space,over=p[Overhead];
  int ev=0,preview=audition.exchange(-1);if(preview>=0)strike(preview,auditionVelocity.load(),auditionArt.load());
  if(p[Play]<.5f){nextStep=0;countdown=0;step=-1;}
  const int tapA=int(rate*.023f),tapB=int(rate*.041f),tapC=int(rate*.067f),tapD=int(rate*.093f);
  for(int i=0;i<n;i++){
   while(ev<count&&events[ev].offset<=i){midi(events[ev].st,events[ev].a,events[ev].b);++ev;}
   if(p[Play]>=.5f&&countdown--<=0){int s=nextStep++&15;step.store(s);int g=choice(Groove,p[Groove]);for(int k=0;k<Pieces;k++){uint16_t row=g==8?custom[k].load():patterns[g][k];if(row&(1u<<s)){int vel=(s%4==0?111:91)+(k==Hat?-8:0)+int(rnd()*p[Human]*12);int art=k==Hat?((s==14&&g!=6)?OpenHat:Closed):Center;strike(k,std::clamp(vel,1,127),art);}}float swing=p[Swing]*.46f;countdown=std::max(1,int(rate*60/(60+160*p[Tempo])/4*(s%2==0?1+swing:1-swing)));}
   float dryL=0,dryR=0,ohL=0,ohR=0;
   for(auto&v:voices)if(v.on){
    if(v.update--<=0){v.update=15;float f=v.pitch*(1+v.drop*std::exp(-v.age/(rate*.018f)));for(auto&m:v.modes){float w=2*pi*f*m.ratio/rate;m.cr=std::cos(w);m.ci=std::sin(w);}}
    float body=0;if(v.blend<.999f){
     for(auto&m:v.modes){if(std::abs(m.amp)<1e-7f)continue;float re=m.re*m.cr-m.im*m.ci,im=m.re*m.ci+m.im*m.cr;m.re=re;m.im=im;body+=im*m.amp;m.amp*=m.decay;}
     float nse=rnd();v.lo+=v.hpCoeff*(nse-v.lo);float hp=nse-v.lo;v.band+=v.lpCoeff*(hp-v.band);
     body+=v.band*v.noise+hp*v.noise2+hp*v.transient;v.noise*=v.noiseDecay;v.noise2*=v.noise2Decay;v.transient*=v.transDecay;
    }
    float sl=0,sr=0;if(v.sample&&v.samplePos<float(v.sample->frames()-1)){size_t f=size_t(v.samplePos);float t=v.samplePos-f;auto&d=v.sample->data;int c=v.sample->channels;sl=lerp(d[f*c],d[(f+1)*c],t);sr=c==2?lerp(d[f*c+1],d[(f+1)*c+1],t):sl;v.samplePos+=v.sampleStep;}
    if(v.choked)v.amp*=std::exp(-1/(rate*.009f));
    float gain=v.velocity*v.amp*lev[v.piece];float a=lerp(body,sl,v.blend)*gain,b=lerp(body,sr,v.blend)*gain;float al=a*panL[v.piece],ar=b*panR[v.piece];
    dryL+=al;dryR+=ar;ohL+=al*.62f+ar*.12f;ohR+=ar*.62f+al*.12f;maxP[v.piece]=std::max(maxP[v.piece],std::max(std::abs(al),std::abs(ar)));
    if(++v.age>=v.life||v.amp<.0002f)v.on=false;
   }
   float rL=(delayL[(write+DelaySize-tapA)%DelaySize]+delayR[(write+DelaySize-tapC)%DelaySize])*.5f;
   float rR=(delayR[(write+DelaySize-tapB)%DelaySize]+delayL[(write+DelaySize-tapD)%DelaySize])*.5f;
   delayL[write]=dryL*.45f+rR*.45f;delayR[write]=dryR*.45f+rL*.45f;write=(write+1)%DelaySize;
   float a=(dryL+ohL*over+rL*room)*.72f,b=(dryR+ohR*over+rR*room)*.72f;
   float env=std::max(std::abs(a),std::abs(b));compEnvelope+=(env-compEnvelope)*(env>compEnvelope?.025f:.0009f);float c=1/(1+p[Comp]*4*std::max(0.f,compEnvelope-.08f));
   L[i]=std::tanh(a*master*c);R[i]=std::tanh(b*master*c);maxPeak=std::max(maxPeak,std::max(std::abs(L[i]),std::abs(R[i])));
  }
  for(int k=0;k<Pieces;k++)meter[k].store(std::max(maxP[k],meter[k].load()*.84f));
  peak.store(std::max(maxPeak,peak.load()*.86f));
 }
private:
 static constexpr int DelaySize=32768;std::array<float,DelaySize> delayL{},delayR{};int write=0,nextStep=0,countdown=0;float compEnvelope=0,pedal=0;uint32_t randState=0x9171fa23;
 std::array<Voice,VoiceCount> voices{};
 float rnd(){randState^=randState<<13;randState^=randState>>17;randState^=randState<<5;return float(randState>>8)/8388608.f-1;}
 void chokeHat(){for(auto&v:voices)if(v.on&&v.piece==Hat)v.choked=true;}
 void strike(int k,int vel,int art){
  auto p=params.snap();const auto& kit=kits[choice(Kit,p[Kit])];if(k==Hat&&art!=OpenHat)chokeHat();Voice* v=nullptr;for(auto&x:voices)if(!x.on){v=&x;break;}if(!v){v=&voices[0];for(auto&x:voices)if(x.age>v->age)v=&x;}
  *v={};v->on=true;v->piece=k;v->art=art;float h=p[Human],attack=p[param(k,Attack)],damp=p[param(k,Decay)],tune=(p[param(k,Tune)]-.5f)*24;v->velocity=std::pow(clip((vel+rnd()*h*5)/127.f,.01f,1),1.45f);float tf=std::pow(2.f,(tune+rnd()*h*.13f)/12.f);
  float freq=k==Kick?kit.kick:k==Snare?kit.snare:k==TomHigh?kit.high:k==TomMid?kit.mid:k==TomFloor?kit.floor:340.f;
  bool metal=k>=Hat;float tau=0,noise=0,metalNoise=0,hp=600,lp=9000,drop=0,trans=0;
  if(k==Kick){tau=.24f;drop=.68f;noise=.17f;metalNoise=.05f;hp=500;lp=3300;trans=.14f;}
  else if(k==Snare){tau=art==Side?.05f:art==Rim?.18f:.14f;freq*=art==Side?2.8f:art==Rim?1.13f:1;noise=art==Side?.06f:.58f;metalNoise=art==Side?.025f:.33f;hp=1100;lp=9400;trans=art==Rim?.25f:.16f;drop=.12f;}
  else if(k<=TomFloor){tau=k==TomFloor?.47f:k==TomMid?.38f:.31f;noise=.09f;metalNoise=.025f;hp=750;lp=5200;trans=.13f;drop=.23f;}
  else if(k==Hat){tau=art==OpenHat?.68f:art==Pedal?.075f:.105f;freq=art==Pedal?455.f:510.f;noise=.34f;metalNoise=.30f;hp=4300;lp=15000;trans=.16f;}
  else if(k==Ride){tau=art==Bell?1.35f:1.08f;freq=art==Bell?810.f:420.f;noise=art==Bell?.06f:.17f;metalNoise=.13f;hp=3200;lp=14500;trans=.17f;}
  else{tau=k==Crash?1.45f:1.18f;freq=k==Crash?370.f:470.f;noise=.29f;metalNoise=.26f;hp=2700;lp=15500;trans=.20f;}
  tau*=kit.sustain*(1.22f-.78f*damp)*(.89f+.20f*v->velocity);v->pitch=freq*tf;v->drop=drop;v->noise=noise*(.7f+attack*.5f)*kit.bright;v->noise2=metalNoise*kit.bright;v->transient=trans*(.55f+attack);v->noiseDecay=std::exp(-1/(rate*std::max(.012f,tau*.51f)));v->noise2Decay=std::exp(-1/(rate*std::max(.009f,tau*.32f)));v->transDecay=std::exp(-1/(rate*(k==Kick?.009f:.013f)));v->hpCoeff=1-std::exp(-2*pi*hp/rate);v->lpCoeff=1-std::exp(-2*pi*std::min(lp*kit.bright,rate*.42f)/rate);
  constexpr float membrane[]={1,1.593f,2.135f,2.296f,2.653f,2.918f,3.155f,3.501f,3.598f,3.792f,4.06f,4.24f};
  for(int j=0;j<ModeCount;j++){auto&m=v->modes[j];float n=float(j+1);m.ratio=metal?(1.f+n*.79f+n*n*.037f+rnd()*.075f):j<12?membrane[j]:4.35f+(j-12)*.31f+rnd()*.035f;
   if(k==Kick&&j==0)m.amp=.86f;else if(k==Kick)m.amp=.28f/std::pow(n,1.8f);else if(k<=TomFloor)m.amp=(j==0?.47f:.32f/std::pow(n,1.24f));else m.amp=(art==Bell?.22f:.13f)/std::pow(n,.31f);
   if(metal&&m.ratio*v->pitch>rate*.45f)m.amp=0;else if(!metal&&m.ratio*v->pitch>rate*.46f)m.amp=0;
   m.amp*=(.57f+attack*.64f)*kit.bright;if(j%2)m.amp=-m.amp;float decay=tau/(1+(.16f+(1-attack)*.08f)*j);if(metal)decay=tau/(1+j*.06f);m.decay=std::exp(-1/(rate*std::max(.008f,decay)));float phase=rnd()*.25f*h;m.re=std::cos(phase);m.im=std::sin(phase);
  }
  v->sample=samples.get(k);v->blend=v->sample?p[param(k,SampleMix)]:0;v->life=int(rate*std::min(9.f,tau*9+.10f));
  if(v->sample){v->sampleStep=v->sample->rate/rate*tf;v->life=std::max(v->life,int(std::min(double(rate)*40,double(v->sample->frames())/v->sampleStep+1)));}
  lastPiece.store(k);
 }
};
}
