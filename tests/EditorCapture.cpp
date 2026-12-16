#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include "../src/Plugin.h"
#include "WaveIO.h"
using namespace legacy;using namespace ajav;using Entry=Effect*(BASS_CALL*)(Dispatch);
static IP BASS_CALL host(Effect*,I32 op,I32,IP,void*,float){return op==1?2400:0;}
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"Screenshot failed: %s\n",s);std::exit(1);}}
int main(int argc,char**argv){
 check(argc==3,"arguments DLL and screenshot folder");std::filesystem::path out(argv[2]);std::filesystem::create_directories(out);
 Gdiplus::GdiplusStartupInput input;ULONG_PTR token=0;check(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok,"GDI+");
 HMODULE lib=LoadLibraryW(std::filesystem::absolute(argv[1]).c_str());check(lib!=nullptr,"load native plug-in");auto ep=reinterpret_cast<Entry>(GetProcAddress(lib,"VSTPluginMain"));check(ep!=nullptr,"entry");Effect*e=ep(host);check(e!=nullptr,"create plug-in");
 HWND parent=CreateWindowExW(0,L"STATIC",L"AjavDrummer capture",WS_OVERLAPPEDWINDOW,0,0,1310,870,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);check(parent!=nullptr,"parent");
 Rect*rect=nullptr;check(e->dispatcher(e,EditGetRect,0,0,&rect,0)==1&&rect&&rect->right==1280&&rect->bottom==820,"native editor size");check(e->dispatcher(e,EditOpen,0,0,parent,0)==1,"open native editor");HWND ed=GetWindow(parent,GW_CHILD);check(ed!=nullptr,"native child");
 HDC screen=GetDC(ed),dc=CreateCompatibleDC(screen);HBITMAP bmp=CreateCompatibleBitmap(screen,1280,820);check(dc&&bmp,"screenshot bitmap");auto old=SelectObject(dc,bmp);
 CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
 auto paint=[&](){SendMessageW(ed,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);};
 auto click=[&](int x,int y){SendMessageW(ed,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));SendMessageW(ed,WM_LBUTTONUP,0,MAKELPARAM(x,y));paint();};
 auto save=[&](const wchar_t*name){paint();SelectObject(dc,old);{Gdiplus::Bitmap im(bmp,nullptr);check(im.Save((out/name).c_str(),&png,nullptr)==Gdiplus::Ok,"save screenshot");}SelectObject(dc,bmp);};
 paint();save(L"01-maple-studio.png");e->setParameter(e,Kit,.5f);save(L"02-birch-punch.png");e->setParameter(e,Kit,1);save(L"03-vintage-club.png");e->setParameter(e,Kit,0);
 click(18+310+150,81);check(GetPixel(dc,18+310+9,81)==RGB(63,46,28),"mixer active");save(L"04-mixer.png");
 click(18+620+150,81);check(GetPixel(dc,18+620+9,81)==RGB(63,46,28),"grooves active");click(169+66*3+25,270+43+17);check(e->getParameter(e,Groove)==1,"edit groove step selects custom");save(L"05-grooves.png");
 // Load a real generated WAV through the actual shell drop handler; verify blend and recall.
 click(28+137+65,770);click(18+930+150,81);std::filesystem::path file=std::filesystem::absolute(out/L"Ajav-sample-test.wav");fixture(file);auto path=file.wstring();size_t bytes=sizeof(DROPFILES)+(path.size()+2)*sizeof(wchar_t);HGLOBAL h=GlobalAlloc(GHND,bytes);check(h!=nullptr,"allocate drop");auto*d=static_cast<DROPFILES*>(GlobalLock(h));d->pFiles=sizeof(DROPFILES);d->fWide=TRUE;auto*w=reinterpret_cast<wchar_t*>(reinterpret_cast<unsigned char*>(d)+sizeof(DROPFILES));std::memcpy(w,path.c_str(),(path.size()+1)*sizeof(wchar_t));GlobalUnlock(h);SendMessageW(ed,WM_DROPFILES,reinterpret_cast<WPARAM>(h),0);paint();check(e->getParameter(e,param(Snare,SampleMix))==1,"dropped WAV imported");save(L"06-samples.png");std::filesystem::remove(file);
 SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);ReleaseDC(ed,screen);e->dispatcher(e,EditClose,0,0,nullptr,0);DestroyWindow(parent);e->dispatcher(e,Close,0,0,nullptr,0);FreeLibrary(lib);Gdiplus::GdiplusShutdown(token);std::puts("PASS: 6 native screenshots, groove edit and WAV drag/drop");
}
