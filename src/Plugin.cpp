#include "Plugin.h"
using namespace legacy;
namespace ajav {
namespace {
constexpr uint32_t StateMagic=0x414a4431,StateVersion=1;
template<class T> void put(std::vector<unsigned char>&b,const T&v){auto*q=reinterpret_cast<const unsigned char*>(&v);b.insert(b.end(),q,q+sizeof(T));}
template<class T> bool take(const unsigned char*&p,const unsigned char*end,T&v){if(size_t(end-p)<sizeof(T))return false;std::memcpy(&v,p,sizeof(T));p+=sizeof(T);return true;}
static Plugin* self(Effect*e){return static_cast<Plugin*>(e->object);}
static void str(void* p,const char*s,size_t n){if(!p||!n)return;auto*q=static_cast<char*>(p);size_t k=std::min(n-1,std::strlen(s));std::memcpy(q,s,k);q[k]=0;}
static void BASS_CALL set(Effect*e,I32 i,float v){self(e)->engine.params.set(i,v);}
static float BASS_CALL get(Effect*e,I32 i){return self(e)->engine.params.get(i);}
static void BASS_CALL process(Effect*e,float**,float**out,I32 n){
 auto&p=*self(e);if(!out||!out[0]||!out[1]||n<=0)return;
 for(int i=1;i<p.pendingCount;i++){auto v=p.pending[i];int j=i;while(j&&p.pending[j-1].offset>v.offset){p.pending[j]=p.pending[j-1];--j;}p.pending[j]=v;}
 int c=0;while(c<p.pendingCount&&p.pending[c].offset<n)++c;
 p.engine.render(out[0],out[1],n,p.pending.data(),c);
 int remain=p.pendingCount-c;for(int i=0;i<remain;i++){auto v=p.pending[i+c];v.offset-=n;p.pending[i]=v;}p.pendingCount=remain;
}
IP BASS_CALL dispatch(Effect*e,I32 op,I32 i,IP value,void*ptr,float opt){
 auto*p=self(e);switch(op){
 case Open:return 1;case Close:delete p;return 1;
 case SetProgram:return 1;case GetProgram:return 0;case SetProgramName:if(ptr)str(p->preset,static_cast<char*>(ptr),24);return 1;
 case GetProgramName:case GetProgramNameIndexed:str(ptr,p->preset,24);return 1;
 case GetParamName:if(i>=0&&i<ParamCount){auto n=paramName(i);str(ptr,n.c_str(),8);return 1;}return 0;
 case GetParamDisplay:if(i>=0&&i<ParamCount){char b[64]{};display(i,p->engine.params.get(i),b,sizeof(b));str(ptr,b,8);return 1;}return 0;
 case GetParamLabel:if(i>=0&&i<ParamCount){str(ptr,"",8);return 1;}return 0;
 case SetSampleRate:p->engine.prepare(opt);p->pendingCount=0;return 1;
 case SetBlockSize:return 1;case MainsChanged:if(!value){p->engine.reset();p->pendingCount=0;}return 1;
 case EditGetRect:
#if defined(_WIN32)
  if(ptr){*static_cast<Rect**>(ptr)=&p->rect;return 1;}
#endif
  return 0;
 case EditOpen:
#if defined(_WIN32)
  return openEditor(*p,ptr)?1:0;
#else
  return 0;
#endif
 case EditClose:
#if defined(_WIN32)
  closeEditor(*p);
#endif
  return 1;
 case EditIdle:
#if defined(_WIN32)
  idleEditor(*p);
#endif
  return 1;
 case GetChunk:if(!ptr||!p->saveState())return 0;*static_cast<void**>(ptr)=p->session.data();return IP(p->session.size());
 case SetChunk:return ptr&&value>0&&p->restoreState(ptr,size_t(value))?1:0;
 case ProcessEvents:if(ptr){auto*ev=static_cast<Events*>(ptr);int n=std::clamp(ev->numEvents,0,1024);
  for(int j=0;j<n&&p->pendingCount<int(p->pending.size());j++){Event*item=nullptr;std::memcpy(&item,static_cast<char*>(ptr)+offsetof(Events,events)+j*sizeof(item),sizeof(item));if(item&&item->type==1&&item->byteSize>=24){auto*m=reinterpret_cast<MidiEvent*>(item);p->pending[p->pendingCount++]={std::max(0,int(m->deltaFrames)),m->data[0],uint8_t(m->data[1]&127),uint8_t(m->data[2]&127)};}}}return 1;
 case CanBeAutomated:return i>=0&&i<ParamCount&&i!=Play;
 case GetPlugCategory:return 2;case GetEffectName:case GetProductString:str(ptr,"AjavDrummer",32);return 1;case GetVendorString:str(ptr,"Ajav",64);return 1;
 case GetVendorVersion:return 100;case GetVersion:return 2400;case GetTailSize:return int(p->engine.rate*10);
 case CanDo:if(ptr){const char*s=static_cast<const char*>(ptr);if(!std::strcmp(s,"receiveVstEvents")||!std::strcmp(s,"receiveVstMidiEvent"))return 1;if(!std::strcmp(s,"sendVstEvents")||!std::strcmp(s,"sendVstMidiEvent"))return -1;}return 0;
 default:return 0;}
}
}
Plugin::Plugin(Dispatch cb):host(cb){
 effect.magic=Magic;effect.dispatcher=dispatch;effect.process=process;effect.setParameter=set;effect.getParameter=get;effect.numPrograms=1;effect.numParams=ParamCount;effect.numInputs=0;effect.numOutputs=2;effect.flags=CanReplacing|ProgramChunks|IsSynth;
#if defined(_WIN32)
 effect.flags|=HasEditor;
#endif
 effect.object=this;effect.uniqueID=Id;effect.version=100;effect.processReplacing=process;effect.ioRatio=1;
}
Plugin::~Plugin(){
#if defined(_WIN32)
 closeEditor(*this);
#endif
}
bool Plugin::saveState(){
 try{session.clear();put(session,StateMagic);put(session,StateVersion);for(int i=0;i<ParamCount;i++){float x=i==Play?0:engine.params.get(i);put(session,x);}for(int k=0;k<Pieces;k++){uint16_t row=engine.custom[k].load();put(session,row);}session.insert(session.end(),preset,preset+24);
  for(int k=0;k<Pieces;k++){auto*s=engine.samples.get(k);uint32_t n=s?uint32_t(s->data.size()):0;put(session,n);if(!n)continue;put(session,s->rate);put(session,s->channels);uint32_t len=uint32_t(std::min<size_t>(s->name.size(),512));put(session,len);session.insert(session.end(),s->name.begin(),s->name.begin()+len);const auto*raw=reinterpret_cast<const unsigned char*>(s->data.data());session.insert(session.end(),raw,raw+size_t(n)*4);}
  return true;
 }catch(...){session.clear();return false;}
}
bool Plugin::restoreState(const void*ptr,size_t bytes){
 if(bytes>SampleBank::MaxBytes+8192)return false;
 try{const auto*p=static_cast<const unsigned char*>(ptr);const auto*end=p+bytes;uint32_t magic=0,ver=0;if(!take(p,end,magic)||!take(p,end,ver)||magic!=StateMagic||ver!=StateVersion)return false;
  std::array<float,ParamCount> values{};for(auto&x:values)if(!take(p,end,x))return false;
  std::array<uint16_t,Pieces> rows{};for(auto&x:rows)if(!take(p,end,x))return false;char pn[24];if(end-p<24)return false;std::memcpy(pn,p,24);p+=24;
  std::array<std::unique_ptr<Sample>,Pieces> loaded;size_t total=0;
  for(int k=0;k<Pieces;k++){uint32_t n=0,rate=0,ch=0,len=0;if(!take(p,end,n))return false;if(!n)continue;
   if(!take(p,end,rate)||!take(p,end,ch)||!take(p,end,len)||rate<8000||rate>192000||ch<1||ch>2||len>512||n%ch||n/ch>rate*30||size_t(end-p)<len||size_t(end-p)-len<size_t(n)*4)return false;
   total+=size_t(n)*4;if(total>SampleBank::MaxBytes)return false;
   auto s=std::make_unique<Sample>();s->rate=rate;s->channels=ch;s->name.assign(reinterpret_cast<const char*>(p),len);p+=len;s->data.resize(n);std::memcpy(s->data.data(),p,size_t(n)*4);p+=size_t(n)*4;for(auto&x:s->data)x=clip(x,-1,1);loaded[k]=std::move(s);
  }
  if(p!=end)return false;
  if(!engine.samples.replaceAll(loaded))return false;
  for(int i=0;i<ParamCount;i++)engine.params.set(i,i==Play?0:values[i]);
  for(int k=0;k<Pieces;k++)engine.custom[k].store(rows[k]);
  std::memcpy(preset,pn,24);preset[23]=0;return true;
 }catch(...){return false;}
}
}
BASS_EXPORT Effect* BASS_CALL VSTPluginMain(Dispatch host){if(!host||host(nullptr,1,0,0,nullptr,0)==0)return nullptr;try{return &((new ajav::Plugin(host))->effect);}catch(...){return nullptr;}}
