#pragma once
// Minimal interoperable legacy plug-in ABI declarations; no SDK source is included.
#include <cstdint>
#include <cstddef>
#if defined(_WIN32)
#define BASS_CALL __cdecl
#define BASS_EXPORT extern "C" __declspec(dllexport)
#else
#define BASS_CALL
#define BASS_EXPORT extern "C" __attribute__((visibility("default")))
#endif
namespace legacy {
using I32=std::int32_t;using IP=std::intptr_t;
struct Effect;
using Dispatch=IP(BASS_CALL*)(Effect*,I32,I32,IP,void*,float);
using Process=void(BASS_CALL*)(Effect*,float**,float**,I32);
using DoubleProcess=void(BASS_CALL*)(Effect*,double**,double**,I32);
using SetParam=void(BASS_CALL*)(Effect*,I32,float);
using GetParam=float(BASS_CALL*)(Effect*,I32);
struct Effect {
 I32 magic;Dispatch dispatcher;Process process;SetParam setParameter;GetParam getParameter;
 I32 numPrograms,numParams,numInputs,numOutputs,flags;IP reserved1,reserved2;
 I32 initialDelay,realQualities,offQualities;float ioRatio;void* object;void* user;
 I32 uniqueID,version;Process processReplacing;DoubleProcess processDoubleReplacing;char future[56];
};
struct MidiEvent {I32 type,byteSize,deltaFrames,flags,noteLength,noteOffset;unsigned char data[4];char detune;unsigned char noteOffVelocity,reserved1,reserved2;};
struct Event {I32 type,byteSize,deltaFrames,flags;char data[16];};
struct Events {I32 numEvents;IP reserved;Event* events[2];};
struct Rect {std::int16_t top,left,bottom,right;};
constexpr I32 Magic=0x56737450,Id=0x416a4472;
enum Op { Open=0,Close=1,SetProgram=2,GetProgram=3,SetProgramName=4,GetProgramName=5,GetParamLabel=6,
 GetParamDisplay=7,GetParamName=8,SetSampleRate=10,SetBlockSize=11,MainsChanged=12,EditGetRect=13,EditOpen=14,EditClose=15,
 EditIdle=19,GetChunk=23,SetChunk=24,ProcessEvents=25,CanBeAutomated=26,GetProgramNameIndexed=29,
 GetPlugCategory=35,GetEffectName=45,GetVendorString=47,GetProductString=48,GetVendorVersion=49,CanDo=51,
 GetTailSize=52,GetVersion=58 };
enum Flag { HasEditor=1,CanReplacing=16,ProgramChunks=32,IsSynth=256 };
static_assert(sizeof(MidiEvent)==32);
#if INTPTR_MAX == INT64_MAX
static_assert(sizeof(Effect)==192);
#endif
}
