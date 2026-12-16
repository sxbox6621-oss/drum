#include "../src/Plugin.h"
#include "WaveIO.h"
#include <cstdlib>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
using namespace legacy;using namespace ajav;using Entry=Effect*(BASS_CALL*)(Dispatch);
static IP BASS_CALL host(Effect*,I32 op,I32,IP,void*,float){return op==1?2400:0;}
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"FAIL: %s\n",s);std::exit(1);}}
static float rms(const std::vector<float>&v){double s=0;for(float x:v){check(std::isfinite(x)&&std::abs(x)<=1,"finite bounded audio");s+=x*x;}return float(std::sqrt(s/v.size()));}
static void send(Effect*e,int offset,int note,int vel){MidiEvent m{};m.type=1;m.byteSize=sizeof(m);m.deltaFrames=offset;m.data[0]=0x99;m.data[1]=note;m.data[2]=vel;Events ev{};ev.numEvents=1;ev.events[0]=reinterpret_cast<Event*>(&m);check(e->dispatcher(e,ProcessEvents,0,0,&ev,0)==1,"MIDI accepted");}
int main(int argc,char**argv){check(argc==2,"plugin path");
#if defined(_WIN32)
 HMODULE module=LoadLibraryA(argv[1]);check(module!=nullptr,"load DLL");auto entry=reinterpret_cast<Entry>(GetProcAddress(module,"VSTPluginMain"));
#else
 void* module=dlopen(argv[1],RTLD_NOW);check(module!=nullptr,"load SO");auto entry=reinterpret_cast<Entry>(dlsym(module,"VSTPluginMain"));
#endif
 check(entry!=nullptr,"entry");Effect*e=entry(host);check(e&&e->magic==Magic&&e->numParams==ParamCount&&e->numOutputs==2,"ABI parameters");e->dispatcher(e,Open,0,0,nullptr,0);e->dispatcher(e,SetSampleRate,0,0,nullptr,48000);
 std::vector<float>L(1024),R(1024);float*out[]={L.data(),R.data()};auto block=[&](){e->processReplacing(e,nullptr,out,int(L.size()));return rms(L);};
 check(block()<1e-8f,"silence");send(e,257,36,110);check(block()>.001f,"kick sounds");for(int i=0;i<257;i++)check(std::abs(L[i])<1e-8f,"MIDI delta-frame timing");
 for(int sr:{44100,48000,96000,192000})for(int k=0;k<3;k++){e->dispatcher(e,SetSampleRate,0,0,nullptr,float(sr));e->setParameter(e,Kit,k/2.f);for(int note:{36,38,37,40,50,47,43,42,44,46,49,51,53,57}){e->dispatcher(e,MainsChanged,0,0,nullptr,0);send(e,0,note,110);float a=block()+block();check(a>.0003f,"all kits and articulations produce audio");}}
 e->dispatcher(e,SetSampleRate,0,0,nullptr,48000);e->setParameter(e,Play,1);check(block()>.001f,"groove preview");e->setParameter(e,Play,0);
 // Exercise a real WAV reader, sample blending and portable state chunks.
 auto path=std::filesystem::current_path()/"ajavdrummer-smoke.wav";fixture(path);
 auto* internal=static_cast<Plugin*>(e->object);std::string err;check(internal->engine.samples.load(Snare,path,err),"import PCM WAV");e->setParameter(e,param(Snare,SampleMix),1);e->setParameter(e,param(Snare,Tune),.5f);
 e->dispatcher(e,MainsChanged,0,0,nullptr,0);send(e,0,38,127);check(block()>.005f,"imported sample audible");
 internal->engine.toggleStep(Snare,3);e->setParameter(e,Tempo,.6f);void*ptr=nullptr;IP bytes=e->dispatcher(e,GetChunk,0,0,&ptr,0);check(bytes>20000&&ptr,"sample data serialized");std::vector<unsigned char> chunk(static_cast<size_t>(bytes));std::memcpy(chunk.data(),ptr,chunk.size());std::filesystem::remove(path);
 Effect* restored=entry(host);check(restored->dispatcher(restored,SetChunk,0,bytes,chunk.data(),0)==1,"embedded sample state restored");check(std::abs(restored->getParameter(restored,Tempo)-.6f)<.001f&&restored->getParameter(restored,param(Snare,SampleMix))==1,"restored params");auto*ri=static_cast<Plugin*>(restored->object);check(ri->engine.samples.get(Snare)!=nullptr&&ri->engine.samples.get(Snare)->frames()==9600,"sample survives missing original file");
 restored->dispatcher(restored,Close,0,0,nullptr,0);
#if defined(_WIN32)
 HWND parent=CreateWindowExA(0,"STATIC","host",WS_OVERLAPPEDWINDOW,0,0,1310,870,nullptr,nullptr,GetModuleHandleA(nullptr),nullptr);check(parent!=nullptr,"host window");Rect*r=nullptr;check(e->dispatcher(e,EditGetRect,0,0,&r,0)==1&&r->right==1280&&r->bottom==820,"editor dimensions");check(e->dispatcher(e,EditOpen,0,0,parent,0)==1,"editor launches with embedded kits");e->dispatcher(e,EditClose,0,0,nullptr,0);DestroyWindow(parent);
#endif
 e->dispatcher(e,Close,0,0,nullptr,0);
#if defined(_WIN32)
 FreeLibrary(module);
#else
 dlclose(module);
#endif
 std::puts("PASS: VST ABI, MIDI timing, 3 kits x 14 note articulations x 4 sample rates, groove preview, WAV import and embedded sample/session recall");
}
