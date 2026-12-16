#pragma once
#include "DrumEngine.h"
#include "LegacyABI.h"
namespace ajav {
struct Plugin{
 legacy::Effect effect{};legacy::Dispatch host=nullptr;Engine engine;
 std::array<Midi,1024> pending{};int pendingCount=0;
 legacy::Rect rect{0,0,820,1280};void* editor=nullptr;char preset[24]="Maple Studio";
 std::vector<unsigned char> session;
 explicit Plugin(legacy::Dispatch);~Plugin();
 void uiSet(int p,float v){engine.params.set(p,v);if(host){host(&effect,43,p,0,nullptr,0);host(&effect,0,p,0,nullptr,engine.params.get(p));host(&effect,44,p,0,nullptr,0);}}
 bool importSample(int p,const std::filesystem::path&path,std::string&error){if(!engine.samples.load(p,path,error))return false;uiSet(param(p,SampleMix),1);return true;}
 void removeSample(int p){engine.samples.clear(p);uiSet(param(p,SampleMix),0);}
 bool saveState();bool restoreState(const void*,size_t);
};
#if defined(_WIN32)
bool openEditor(Plugin&,void*);void closeEditor(Plugin&);void idleEditor(Plugin&);
#endif
}
