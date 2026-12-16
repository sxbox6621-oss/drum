#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <shellapi.h>
#include "Plugin.h"
#include <memory>
#include <vector>
namespace ajav {
namespace {
constexpr int W=1280,H=820;
constexpr COLORREF bg=RGB(16,19,22),panel=RGB(26,31,35),edge=RGB(55,63,69),ink=RGB(244,240,229),dim=RGB(163,174,182),gold=RGB(232,174,94),blue=RGB(106,194,205),dark=RGB(10,13,16),chosen=RGB(63,46,28);
constexpr int KitMenu=1000,ArtMenu=1001,LoadSample=1002,ClearSample=1003,Audition=1004,KitNext=1005,TabBase=1100,PieceBase=1200,StepBase=1300;
Gdiplus::Color col(COLORREF c,int a=255){return Gdiplus::Color(BYTE(a),GetRValue(c),GetGValue(c),GetBValue(c));}
struct Raster{IStream*stream=nullptr;std::unique_ptr<Gdiplus::Bitmap> image;
 bool load(HMODULE m,int id){auto res=FindResourceW(m,MAKEINTRESOURCEW(id),RT_RCDATA);if(!res)return false;DWORD len=SizeofResource(m,res);auto h=LoadResource(m,res);auto bytes=LockResource(h);if(!bytes||!len)return false;auto mem=GlobalAlloc(GMEM_MOVEABLE,len);if(!mem)return false;void*d=GlobalLock(mem);if(!d){GlobalFree(mem);return false;}std::memcpy(d,bytes,len);GlobalUnlock(mem);if(FAILED(CreateStreamOnHGlobal(mem,TRUE,&stream))){GlobalFree(mem);return false;}image.reset(Gdiplus::Bitmap::FromStream(stream));return image&&image->GetLastStatus()==Gdiplus::Ok;}
 void reset(){image.reset();if(stream){stream->Release();stream=nullptr;}}~Raster(){reset();}
};
struct Editor{
 Plugin&plugin;HWND hwnd{};HDC dc{};HFONT heading{},normal{},caption{},value{},brand{};ULONG_PTR token=0;Raster art[3];bool ready=false;int page=0,selected=Kick,articulation=Center,drag=-1,oldX=0,oldY=0;float dragStart=0;std::string status;
 struct Hit{RECT r;int id;};std::vector<Hit>hits;
 explicit Editor(Plugin&p,HMODULE m):plugin(p){heading=font(24,FW_SEMIBOLD);normal=font(17,FW_MEDIUM);caption=font(13,FW_MEDIUM);value=font(23,FW_SEMIBOLD);brand=font(33,FW_BOLD);Gdiplus::GdiplusStartupInput in;if(Gdiplus::GdiplusStartup(&token,&in,nullptr)==Gdiplus::Ok){ready=true;for(int i=0;i<3;i++)ready=art[i].load(m,101+i)&&ready;}}
 ~Editor(){for(auto&i:art)i.reset();if(token)Gdiplus::GdiplusShutdown(token);DeleteObject(heading);DeleteObject(normal);DeleteObject(caption);DeleteObject(value);DeleteObject(brand);}
 static HFONT font(int size,int weight){return CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");}
 float get(int p){return plugin.engine.params.get(p);}void set(int p,float x){plugin.uiSet(p,x);InvalidateRect(hwnd,nullptr,FALSE);}
 void add(int x,int y,int w,int h,int id){hits.push_back({{x,y,x+w,y+h},id});}
 void rect(int x,int y,int w,int h,COLORREF c){RECT r{x,y,x+w,y+h};HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
 void box(int x,int y,int w,int h,COLORREF c,COLORREF outline,int rad=8){HBRUSH b=CreateSolidBrush(c);HPEN p=CreatePen(PS_SOLID,1,outline);auto ob=SelectObject(dc,b),op=SelectObject(dc,p);RoundRect(dc,x,y,x+w,y+h,rad,rad);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);}
 void line(int x1,int y1,int x2,int y2,COLORREF c,int w=1){HPEN p=CreatePen(PS_SOLID,w,c);auto old=SelectObject(dc,p);MoveToEx(dc,x1,y1,nullptr);LineTo(dc,x2,y2);SelectObject(dc,old);DeleteObject(p);}
 void gradient(int x,int y,int w,int h,COLORREF a,COLORREF b){Gdiplus::Graphics g(dc);Gdiplus::LinearGradientBrush brush(Gdiplus::Point(x,y),Gdiplus::Point(x,y+h),col(a),col(b));g.FillRectangle(&brush,x,y,w,h);}
 void text(int x,int y,int w,int h,const char*s,COLORREF c=ink,HFONT f=nullptr,UINT flags=DT_LEFT){RECT r{x,y,x+w,y+h};auto old=SelectObject(dc,f?f:normal);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);int n=MultiByteToWideChar(CP_UTF8,0,s,-1,nullptr,0);std::wstring ws(n>0?size_t(n):1,L'\0');if(n>0)MultiByteToWideChar(CP_UTF8,0,s,-1,ws.data(),n);DrawTextW(dc,ws.c_str(),-1,&r,flags|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(dc,old);}
 void button(int x,int y,int w,int h,const char*s,int id,bool on=false){box(x,y,w,h,on?chosen:panel,on?gold:edge,7);text(x+3,y,w-6,h,s,on?gold:ink,normal,DT_CENTER);add(x,y,w,h,id);}
 void knob(int x,int y,int d,float v){Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);float f=float(d),cx=x+f/2,cy=y+f/2;
  Gdiplus::Pen track(col(RGB(76,84,88)),3.f),progress(col(gold),3.5f);g.DrawArc(&track,float(x),float(y),f,f,135.f,270.f);if(v>.001f)g.DrawArc(&progress,float(x),float(y),f,f,135.f,270.f*v);
  Gdiplus::RectF r(float(x)+7,float(y)+7,f-14,f-14);Gdiplus::LinearGradientBrush metal(Gdiplus::PointF(cx,r.Y),Gdiplus::PointF(cx,r.Y+r.Height),col(RGB(113,120,123)),col(RGB(29,34,37)));g.FillEllipse(&metal,r);Gdiplus::Pen rim(col(RGB(157,166,168)),1.f);g.DrawEllipse(&rim,r);
  Gdiplus::RectF inner(r.X+3,r.Y+3,r.Width-6,r.Height-6);Gdiplus::SolidBrush face(col(RGB(36,40,43)));g.FillEllipse(&face,inner);float a=(135+270*v)*pi/180;Gdiplus::Pen marker(col(ink),2.f);g.DrawLine(&marker,cx+std::cos(a)*f*.10f,cy+std::sin(a)*f*.10f,cx+std::cos(a)*f*.30f,cy+std::sin(a)*f*.30f);
 }
 void ctl(int p,int x,int y,int w,int h,const char*label=nullptr){char v[64]{};display(p,get(p),v,sizeof(v));auto name=label?std::string(label):paramName(p);box(x,y,w,h,panel,edge,7);
  if(steps(p)>1){text(x+11,y+5,w-22,20,name.c_str(),dim,caption);box(x+11,y+27,w-22,h-34,dark,edge,4);text(x+19,y+28,w-46,h-36,v,ink,normal);text(x+w-28,y+29,16,h-38,"v",gold,caption,DT_CENTER);}
  else{int d=w<165?38:48,offset=w<165?52:68;knob(x+9,y+(h-d)/2,d,get(p));text(x+offset,y+5,w-offset-7,22,name.c_str(),dim,caption);text(x+offset,y+27,w-offset-7,h-29,v,ink,w<165?normal:value);}
  add(x,y,w,h,p);
 }
 const char* artName()const{if(selected==Snare)return articulation==Rim?"Rimshot":articulation==Side?"Side stick":"Center";if(selected==Hat)return articulation==OpenHat?"Open":articulation==Pedal?"Pedal":"Closed";if(selected==Ride)return articulation==Bell?"Bell":"Bow";return "Center";}
 int defaultArt(int k){return k==Hat?Closed:Center;}
 void audition(int k,bool preserve=false){if(k!=selected||!preserve){if(k!=selected)articulation=defaultArt(k);selected=k;}plugin.engine.auditionArt.store(articulation);plugin.engine.audition.store(k);InvalidateRect(hwnd,nullptr,FALSE);}
 void drawPhoto(int x,int y,int w,int h,bool hot){
  int k=choice(Kit,get(Kit));auto*im=art[k].image.get();{Gdiplus::Graphics g(dc);g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);g.DrawImage(im,Gdiplus::Rect(x,y,w,h));}
  if(!hot)return;static constexpr float points[3][Pieces][2]={{{.49f,.65f},{.27f,.44f},{.39f,.24f},{.55f,.24f},{.74f,.41f},{.107f,.32f},{.24f,.14f},{.685f,.15f},{.88f,.14f}},{{.49f,.68f},{.27f,.48f},{.38f,.26f},{.55f,.26f},{.73f,.43f},{.11f,.36f},{.235f,.12f},{.68f,.166f},{.89f,.175f}},{{.49f,.68f},{.265f,.46f},{.395f,.25f},{.57f,.26f},{.745f,.40f},{.11f,.35f},{.26f,.13f},{.71f,.14f},{.91f,.125f}}};
  int last=plugin.engine.lastPiece.load();for(int p=0;p<Pieces;p++){int cx=x+int(w*points[k][p][0]),cy=y+int(h*points[k][p][1]);int ww=p==Kick?140:p==Hat?110:p>=Crash?136:120,hh=p==Kick?142:p>=Hat?77:72;
   add(cx-ww/2,cy-hh/2,ww,hh,PieceBase+p);
   bool active=selected==p||last==p;int labelW=p==TomHigh||p==TomFloor||p==Crash2?100:86;int yy=cy-14;
   if(active){Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);Gdiplus::Pen pen(col(gold,220),2.5f);g.DrawEllipse(&pen,float(cx-ww/2),float(cy-hh/2),float(ww),float(hh));}
   box(cx-labelW/2,yy,labelW,28,active?chosen:dark,active?gold:RGB(116,124,125),6);text(cx-labelW/2,yy,labelW,28,pieceNames[p],active?gold:ink,caption,DT_CENTER);add(cx-labelW/2,yy,labelW,28,PieceBase+p);
  }
 }
 void sampleWave(int x,int y,int w,int h){box(x,y,w,h,dark,edge,6);const Sample*s=plugin.engine.samples.get(selected);if(!s){text(x+8,y,w-16,h,"No user sample loaded",dim,caption,DT_CENTER);return;}size_t frames=s->frames();line(x+8,y+h/2,x+w-8,y+h/2,edge);int bins=w-18;for(int i=0;i<bins;i++){size_t b=size_t(i)*frames/bins,e=std::max(b+1,size_t(i+1)*frames/bins);float lo=0,hi=0;for(size_t f=b,stride=std::max<size_t>(1,(e-b)/24);f<e&&f<frames;f+=stride){float z=s->data[f*s->channels];lo=std::min(lo,z);hi=std::max(hi,z);}line(x+9+i,y+h/2-int(hi*(h/2-6)),x+9+i,y+h/2-int(lo*(h/2-6)),blue);}}
 void inspector(int x,int y,int w,int h){
  box(x,y,w,h,panel,edge,10);text(x+15,y+8,w-30,34,pieceNames[selected],ink,heading);char note[40];std::snprintf(note,sizeof(note),"MIDI %d",gmNotes[selected]);text(x+w-110,y+12,94,25,note,dim,caption,DT_RIGHT);
  button(x+15,y+52,w-30,34,artName(),ArtMenu);button(x+15,y+95,w-30,36,"Audition selected piece",Audition);
  int cw=(w-40)/2;ctl(param(selected,Tune),x+15,y+143,cw,65,"Tune");ctl(param(selected,Decay),x+25+cw,y+143,cw,65,"Damping");
  ctl(param(selected,Attack),x+15,y+216,cw,65,"Attack");ctl(param(selected,Level),x+25+cw,y+216,cw,65,"Level");
  text(x+15,y+294,w-30,24,"USER SAMPLE",dim,caption);const Sample*s=plugin.engine.samples.get(selected);
  text(x+15,y+319,w-30,24,s?s->name.c_str():"Model only",s?blue:dim,normal);
  sampleWave(x+15,y+348,w-30,69);
  button(x+15,y+426,cw,35,"Load WAV...",LoadSample,true);button(x+25+cw,y+426,cw,35,"Clear",ClearSample);
  ctl(param(selected,SampleMix),x+15,y+470,w-30,62,"Sample / model blend");
  text(x+15,y+540,w-30,22,status.empty()?"Drop WAV onto editor to import":status.c_str(),dim,caption);
 }
 void pads(){box(18,731,1244,77,panel,edge,9);for(int p=0;p<Pieces;p++){int x=28+p*137;bool on=selected==p;box(x,742,130,54,on?chosen:dark,on?gold:edge,6);text(x+8,744,114,22,pieceNames[p],on?gold:ink,normal,DT_CENTER);char n[30];std::snprintf(n,sizeof(n),"MIDI %d%s",gmNotes[p],plugin.engine.samples.get(p)?"  / WAV":"");text(x+8,772,114,19,n,dim,caption,DT_CENTER);add(x,742,130,54,PieceBase+p);}}
 void kitView(){
  box(18,111,914,610,dark,edge,9);drawPhoto(25,116,900,600,true);
  inspector(944,111,318,610);
 }
 void mixer(){
  box(18,111,1244,610,panel,edge,9);text(32,120,500,35,"Drum mixer",ink,heading);text(820,121,422,33,"Stereo close / overhead / room",dim,caption,DT_RIGHT);
  for(int k=0;k<Pieces;k++){int x=32+k*135,w=125,y=166;box(x,y,w,439,dark,edge,7);text(x,y+8,w,30,pieceNames[k],k==selected?gold:ink,normal,DT_CENTER);
   knob(x+38,y+47,48,get(param(k,Pan)));char p[30];display(param(k,Pan),get(param(k,Pan)),p,sizeof(p));text(x,y+100,w,23,p,dim,caption,DT_CENTER);add(x+15,y+40,w-30,84,param(k,Pan));
   int fy=y+140,fh=196;rect(x+47,fy,9,fh,edge);float level=get(param(k,Level));int pos=fy+int((1-level)*(fh-12));rect(x+48,pos,7,fy+fh-pos,blue);box(x+33,pos-5,37,15,RGB(118,126,129),ink,5);add(x+21,fy,w-42,fh,param(k,Level));
   float m=clip(plugin.engine.meter[k].load()*2);rect(x+90,fy,9,fh,RGB(49,54,57));rect(x+90,fy+fh-int(m*fh),9,int(m*fh),m>.9f?gold:blue);
   char v[30];display(param(k,Level),level,v,sizeof(v));text(x,y+342,w,30,v,ink,normal,DT_CENTER);
   button(x+9,y+382,51,37,"M",param(k,Mute),get(param(k,Mute))>.5f);button(x+65,y+382,51,37,"S",param(k,Solo),get(param(k,Solo))>.5f);
  }
  ctl(Overhead,32,621,238,72);ctl(Room,280,621,238,72);ctl(Comp,528,621,238,72);ctl(Master,776,621,238,72);ctl(Human,1024,621,222,72);
 }
 void grooves(){
  box(18,111,1244,610,panel,edge,9);text(33,123,540,34,"Groove editor",ink,heading);text(700,123,541,34,"Click steps to edit  /  16 steps per bar",dim,caption,DT_RIGHT);
  ctl(Groove,33,165,292,67);ctl(Tempo,333,165,220,67);ctl(Swing,561,165,220,67);ctl(Human,789,165,220,67);button(1017,165,226,67,get(Play)>.5f?"Stop preview":"Play preview",Play,get(Play)>.5f);
  int live=plugin.engine.step.load();const char* subdivisions[]={"","e","&","a"};for(int i=0;i<16;i++){int x=169+i*66;bool on=i==live;std::string label=i%4==0?std::to_string(i/4+1):subdivisions[i%4];text(x,241,61,23,label.c_str(),on?gold:dim,caption,DT_CENTER);}
  for(int k=0;k<Pieces;k++){int y=270+k*43;uint16_t row=plugin.engine.patternRow(k);text(33,y,130,36,pieceNames[k],ink,normal);for(int s=0;s<16;s++){int x=169+s*66;bool on=(row&(1u<<s))!=0;box(x,y,61,34,on?(s==live?gold:RGB(128,90,44)):(s%4==0?RGB(41,48,51):dark),s==live?gold:edge,5);if(on)rect(x+7,y+25,47,3,s==live?dark:gold);add(x,y,61,34,StepBase+k*16+s);}}
  text(34,674,1210,26,"Internal preview uses the chosen tempo; edited steps are saved in your DAW project.",dim,caption);
 }
 void samplesPage(){
  box(18,111,914,610,panel,edge,9);text(35,120,600,34,"Sample library",ink,heading);text(35,160,875,24,"Load your own WAV per drum. The original model is still available underneath.",dim,normal);
  for(int k=0;k<Pieces;k++){int y=199+k*52;const auto*s=plugin.engine.samples.get(k);bool on=k==selected;box(35,y,879,46,on?chosen:dark,on?gold:edge,6);text(48,y,140,46,pieceNames[k],on?gold:ink,normal);text(195,y,496,46,s?s->name.c_str():"Modeled instrument",s?blue:dim,normal);char val[50];display(param(k,SampleMix),get(param(k,SampleMix)),val,sizeof(val));text(701,y,127,46,val,ink,normal,DT_RIGHT);text(837,y,66,46,s?"WAV":"MODEL",dim,caption,DT_CENTER);add(35,y,879,46,PieceBase+k);}
  inspector(944,111,318,610);
 }
 void header(){gradient(0,0,W,59,RGB(40,46,50),dark);text(22,4,265,50,"AjavDrummer",ink,brand);text(290,5,78,18,"KIT",dim,caption);button(290,23,245,29,kitNames[choice(Kit,get(Kit))],KitMenu);text(555,5,85,18,"OUTPUT",dim,caption);float m=clip(plugin.engine.peak.load()*2);for(int i=0;i<27;i++)rect(555+i*7,29,5,12,i<m*27?(i<23?blue:gold):edge);text(776,12,89,32,"MASTER",dim,caption);knob(868,6,44,get(Master));char v[32];display(Master,get(Master),v,sizeof(v));text(923,8,100,43,v,ink,value);add(865,4,160,52,Master);button(1058,10,194,39,get(Play)>.5f?"Stop groove":"Play groove",Play,get(Play)>.5f);
  const char* pages[]={"Kit","Mixer","Grooves","Samples"};for(int i=0;i<4;i++){int x=18+i*310;button(x,65,303,37,pages[i],TabBase+i,page==i);if(page==i)rect(x+4,98,295,2,gold);}
 }
 void paint(HDC target){HDC m=CreateCompatibleDC(target);HBITMAP b=CreateCompatibleBitmap(target,W,H);auto old=SelectObject(m,b);dc=m;hits.clear();rect(0,0,W,H,bg);header();switch(page){case 0:kitView();break;case 1:mixer();break;case 2:grooves();break;case 3:samplesPage();break;}pads();BitBlt(target,0,0,W,H,m,0,0,SRCCOPY);SelectObject(m,old);DeleteObject(b);DeleteDC(m);dc=nullptr;}
 void menu(int p,int x,int y){HMENU m=CreatePopupMenu();int n=steps(p);for(int i=0;i<n;i++){char b[64];display(p,float(i)/(n-1),b,sizeof(b));AppendMenuA(m,MF_STRING|(choice(p,get(p))==i?MF_CHECKED:0),i+1,b);}POINT pt{x,y};ClientToScreen(hwnd,&pt);int c=int(TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr));DestroyMenu(m);if(c){set(p,float(c-1)/(n-1));if(p==Kit)std::snprintf(plugin.preset,sizeof(plugin.preset),"%s",kitNames[c-1]);}}
 void artMenu(int x,int y){HMENU m=CreatePopupMenu();int a[3]={Center,Center,Center},n=1;const char*labels[3]={"Center","",""};if(selected==Snare){a[1]=Rim;a[2]=Side;labels[1]="Rimshot";labels[2]="Side stick";n=3;}if(selected==Hat){a[0]=Closed;a[1]=OpenHat;a[2]=Pedal;labels[0]="Closed";labels[1]="Open";labels[2]="Pedal";n=3;}if(selected==Ride){a[1]=Bell;labels[0]="Bow";labels[1]="Bell";n=2;}for(int i=0;i<n;i++)AppendMenuA(m,MF_STRING|(articulation==a[i]?MF_CHECKED:0),i+1,labels[i]);POINT pt{x,y};ClientToScreen(hwnd,&pt);int c=int(TrackPopupMenu(m,TPM_RETURNCMD,pt.x,pt.y,0,hwnd,nullptr));DestroyMenu(m);if(c){articulation=a[c-1];InvalidateRect(hwnd,nullptr,FALSE);}}
 void loadPath(const std::filesystem::path& path){std::string error;try{if(plugin.importSample(selected,path,error)){status="Sample loaded";audition(selected,true);}else status=error;}catch(...){status="Sample import failed";}InvalidateRect(hwnd,nullptr,FALSE);}
 void pickFile(){wchar_t file[32768]{};OPENFILENAMEW dlg{};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=GetAncestor(hwnd,GA_ROOT);dlg.lpstrFilter=L"Wave audio (*.wav)\0*.wav\0All files (*.*)\0*.*\0";dlg.lpstrFile=file;dlg.nMaxFile=32768;dlg.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(GetOpenFileNameW(&dlg))loadPath(file);}
 void drop(HDROP h){wchar_t name[32768]{};if(DragQueryFileW(h,0,name,32768))loadPath(name);DragFinish(h);}
 void down(int x,int y){SetFocus(hwnd);POINT pt{x,y};for(auto it=hits.rbegin();it!=hits.rend();++it){if(!PtInRect(&it->r,pt))continue;int id=it->id;
   if(id>=StepBase){int n=id-StepBase;plugin.engine.toggleStep(n/16,n%16);plugin.uiSet(Groove,1);InvalidateRect(hwnd,nullptr,FALSE);return;}
   if(id>=PieceBase){audition(id-PieceBase);return;}if(id>=TabBase){page=id-TabBase;InvalidateRect(hwnd,nullptr,FALSE);return;}
   if(id==KitMenu){menu(Kit,x,y);return;}if(id==ArtMenu){artMenu(x,y);return;}if(id==LoadSample){pickFile();return;}if(id==ClearSample){plugin.removeSample(selected);status="Sample cleared";InvalidateRect(hwnd,nullptr,FALSE);return;}if(id==Audition){audition(selected,true);return;}
   if(id>=0&&id<ParamCount){if(steps(id)>2)menu(id,x,y);else if(steps(id)==2)set(id,1-get(id));else{drag=id;oldX=x;oldY=y;dragStart=get(id);SetCapture(hwnd);}return;}
  }}
 void move(int x,int y){if(drag>=0)set(drag,dragStart+((x-oldX)+(oldY-y))/170.f);}
 void up(){drag=-1;if(GetCapture()==hwnd)ReleaseCapture();}
};
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){auto*e=reinterpret_cast<Editor*>(GetWindowLongPtrW(w,GWLP_USERDATA));if(m==WM_NCCREATE){e=static_cast<Editor*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);e->hwnd=w;SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(e));}if(!e)return DefWindowProcW(w,m,wp,lp);
 switch(m){case WM_PAINT:{PAINTSTRUCT ps;HDC h=BeginPaint(w,&ps);e->paint(h);EndPaint(w,&ps);return 0;}case WM_PRINTCLIENT:if(wp)e->paint(reinterpret_cast<HDC>(wp));return 0;case WM_ERASEBKGND:return 1;case WM_LBUTTONDOWN:e->down(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;case WM_MOUSEMOVE:if(wp&MK_LBUTTON)e->move(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;case WM_LBUTTONUP:case WM_CAPTURECHANGED:e->up();return 0;case WM_DROPFILES:e->drop(reinterpret_cast<HDROP>(wp));return 0;case WM_TIMER:InvalidateRect(w,nullptr,FALSE);return 0;case WM_DESTROY:KillTimer(w,1);DragAcceptFiles(w,FALSE);e->hwnd=nullptr;return 0;}return DefWindowProcW(w,m,wp,lp);}
}
bool openEditor(Plugin&p,void*parent){if(!parent)return false;closeEditor(p);HMODULE m=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&proc),&m);WNDCLASSW wc{};wc.hInstance=m;wc.lpfnWndProc=proc;wc.lpszClassName=L"AjavDrummerEditor1";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);auto*e=new Editor(p,m);if(!e->ready){delete e;return false;}HWND w=CreateWindowExW(0,wc.lpszClassName,L"AjavDrummer",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,0,0,W,H,static_cast<HWND>(parent),nullptr,m,e);if(!w){delete e;return false;}p.editor=e;DragAcceptFiles(w,TRUE);SetTimer(w,1,42,nullptr);return true;}
void closeEditor(Plugin&p){auto*e=static_cast<Editor*>(p.editor);if(e){if(e->hwnd)DestroyWindow(e->hwnd);delete e;p.editor=nullptr;}}
void idleEditor(Plugin&p){auto*e=static_cast<Editor*>(p.editor);if(e&&e->hwnd)InvalidateRect(e->hwnd,nullptr,FALSE);}
}
#endif
