// Win64 native host. All animation, motion, and hit testing live in pet.c.
// The small Win64 ABI surface below also permits builds on a Mac without an SDK.
#include "pet.h"
#include "quick.h"
typedef void *H;
typedef unsigned int U;
typedef unsigned short W;
typedef unsigned long long WP;
typedef long long LP;
typedef const W *Text;
typedef struct { int x,y; } Point;
typedef struct { U size,flags; H window; U hoverTime; } MouseTrack;
typedef struct { int l,t,r,b; } Rect;
typedef struct { U size; Rect screen,work; U flags; } Monitor;
typedef struct { H window; U message; WP w; LP l; U time; Point pos; U reserved; } Msg;
typedef struct {
    U style; LP (*proc)(H,U,WP,LP); int classExtra,windowExtra;
    H module,icon,cursor,background; Text menu,name;
} WindowClass;
typedef struct {
    U size; int width,height; W planes,depth; U compression,bytes;
    int xppm,yppm; U used,important;
} Bitmap;
typedef struct {
    U size; H window; U id,flags,message; H icon; W tip[128];
    U state,mask; W info[256]; U timeout; W title[64]; U infoFlags,guid[4]; H balloonIcon;
} Tray;
_Static_assert(sizeof(WindowClass)==72 && sizeof(Msg)==48 && sizeof(Bitmap)==40 &&
               sizeof(Tray)==976 && sizeof(Monitor)==40, "Win64 ABI required");

// winres.py turns these same declarations into import libraries.
#define API(dll,type,name,...) __declspec(dllimport) type name(__VA_ARGS__)
API(kernel32,H,GetModuleHandleW,Text);
API(kernel32,H,CreateMutexW,H,int,Text);
API(kernel32,U,GetLastError,void);
API(kernel32,void,ExitProcess,U);
API(kernel32,int,QueryPerformanceCounter,LP*);
API(kernel32,int,QueryPerformanceFrequency,LP*);
API(user32,W,RegisterClassW,const WindowClass*);
API(user32,U,RegisterWindowMessageW,Text);
API(user32,H,CreateWindowExW,U,Text,Text,U,int,int,int,int,H,H,H,H);
API(user32,LP,DefWindowProcW,H,U,WP,LP);
API(user32,int,ShowWindow,H,int);
API(user32,int,DestroyWindow,H);
API(user32,int,SetWindowPos,H,H,int,int,int,int,U);
API(user32,int,UpdateLayeredWindow,H,H,Point*,Point*,H,Point*,U,const unsigned char*,U);
API(user32,int,GetMessageW,Msg*,H,U,U);
API(user32,int,TranslateMessage,const Msg*);
API(user32,LP,DispatchMessageW,const Msg*);
API(user32,int,PostMessageW,H,U,WP,LP);
API(user32,void,PostQuitMessage,int);
API(user32,WP,SetTimer,H,WP,U,H);
API(user32,int,KillTimer,H,WP);
API(user32,H,LoadCursorW,H,Text);
API(user32,H,LoadIconW,H,Text);
API(user32,int,GetCursorPos,Point*);
API(user32,short,GetAsyncKeyState,int);
API(user32,short,GetKeyState,int);
API(user32,int,GetSystemMetrics,int);
API(user32,H,SetCapture,H);
API(user32,H,SetFocus,H);
API(user32,int,TrackMouseEvent,MouseTrack*);
API(user32,int,ReleaseCapture,void);
API(user32,H,MonitorFromPoint,Point,U);
API(user32,int,GetMonitorInfoW,H,Monitor*);
API(user32,H,GetForegroundWindow,void);
API(user32,int,SetForegroundWindow,H);
API(user32,H,GetShellWindow,void);
API(user32,int,EnumWindows,int (*)(H,LP),LP);
API(user32,int,GetWindowLongW,H,int);
API(user32,int,GetClassNameW,H,W*,int);
API(user32,int,GetWindowRect,H,Rect*);
API(user32,int,IsWindowVisible,H);
API(user32,int,IsIconic,H);
API(user32,H,CreatePopupMenu,void);
API(user32,int,AppendMenuW,H,U,WP,Text);
API(user32,int,TrackPopupMenuEx,H,U,int,int,H,H);
API(user32,int,DestroyMenu,H);
API(user32,int,MessageBoxW,H,Text,Text,U);
API(shell32,int,Shell_NotifyIconW,U,Tray*);
API(shcore,int,GetDpiForMonitor,H,int,U*,U*);
API(dwmapi,int,DwmGetWindowAttribute,H,U,H,U);
API(gdi32,H,CreateCompatibleDC,H);
API(gdi32,H,CreateDIBSection,H,Bitmap*,U,void**,H,U);
API(gdi32,H,SelectObject,H,H);
API(gdi32,int,DeleteObject,H);
API(gdi32,int,DeleteDC,H);

int _fltused;
void *memcpy(void *d,const void *s,WP n) {
    unsigned char *a=d; const unsigned char *b=s;
    for (WP i=0;i<n;i++) a[i]=b[i];
    return d;
}
void *memset(void *d,int c,WP n) {
    unsigned char *a=d;
    for (WP i=0;i<n;i++) a[i]=(unsigned char)c;
    return d;
}
void *memmove(void *d,const void *s,WP n) {
    unsigned char *a=d; const unsigned char *b=s;
    if ((WP)a<(WP)b) return memcpy(d,s,n);
    while (n) { --n; a[n]=b[n]; }
    return d;
}
int memcmp(const void *d,const void *s,WP n) {
    const unsigned char *a=d,*b=s;
    for (WP i=0;i<n;i++) if (a[i]!=b[i]) return (int)a[i]-b[i];
    return 0;
}

static const Text labels[]={0,
#include "menu.inc"
};
extern const unsigned char atlas_start[],atlas_end[];
static H window,dc,surface,original;
static void *bits;
static Point cursor,origin;
static int size,pressed,busy,armed,showing;
static Point rightStart;
static Frame lastFrame;
static double ratio=1;
static Quick bar;
static H strip,prior;
static H barDC,barBmp,barOrig;
static void *barBits;
static Tray tray;
static U taskbar;
static LP frequency;
static double previous,refresh;
enum { TRAY_EVENT=0x8001, TICK=1 };
static double seconds(void) {
    LP t=0; QueryPerformanceCounter(&t);
    return (double)t / (double)frequency;
}
static RectD bounds(Rect r) { return (RectD){r.l,r.t,r.r,r.b}; }

enum { MAX_WINDOWS=24 };
typedef struct { Rect work; H shell; int n; Ledge items[MAX_WINDOWS]; } Windows;
static int sameClass(Text a,Text b) {
    while (*a && *a==*b) { ++a; ++b; }
    return *a==*b;
}
static int collectWindow(H h,LP param) {
    Windows *list=(Windows*)param;
    if (h==window || h==list->shell || !IsWindowVisible(h) || IsIconic(h)) return 1;
    // Exclude floating tools and nonactivating overlays, including our tray UI.
    if (GetWindowLongW(h,-20)&0x08000080) return 1;
    // Class identifiers distinguish the desktop backing windows from real,
    // full-screen application windows. Never inspect titles or window content.
    W cls[64];
    if (GetClassNameW(h,cls,64) &&
        (sameClass(cls,L"WorkerW") || sameClass(cls,L"Progman") ||
         sameClass(cls,L"Shell_TrayWnd") || sameClass(cls,L"Shell_SecondaryTrayWnd") ||
         sameClass(cls,L"#32768"))) return 1;
    U cloaked=0;
    if (!DwmGetWindowAttribute(h,14,&cloaked,sizeof(cloaked)) && cloaked) return 1;
    Rect r;
    if (DwmGetWindowAttribute(h,9,&r,sizeof(r)) && !GetWindowRect(h,&r)) return 1;
    Rect a=list->work;
    if ((LP)r.r-r.l<128 || (LP)r.b-r.t<96 || r.l>=a.r || r.r<=a.l ||
        r.t>=a.b || r.b<=a.t) return 1;
    // Retain the original edges even when the window is snapped or maximized.
    list->items[list->n++]=(Ledge){bounds(r),(WP)h};
    return list->n<MAX_WINDOWS;
}
static int updateSpace(int initial) {
    Point p=cursor;
    if (size && !pressed) p=(Point){origin.x+size/2,origin.y+size/2};
    H monitor=MonitorFromPoint(p,2); // nearest connected monitor
    Monitor info={.size=sizeof(Monitor)};
    if (!monitor || !GetMonitorInfoW(monitor,&info)) return 0;
    U dx=96,dy=96;
    if (GetDpiForMonitor(monitor,0,&dx,&dy)!=0 || dx<48 || dx>960) dx=96;
    if (initial && !start_pet(atlas_start,(WP)atlas_end-(WP)atlas_start,bounds(info.work),dx/96.0)) return 0;
    ratio=dx/96.0;
    Windows list={.work=info.work,.shell=GetShellWindow()};
    EnumWindows(collectWindow,(LP)&list);
    surfaces(list.items,list.n);
    RectD edge=list.n?list.items[0].box:(RectD){0};
    environment(bounds(info.work),edge,dx/96.0);
    refresh=seconds();
    return 1;
}

static int present(Frame f) {
    if (f.size<=0 || f.size>8192 || (!f.pixels && (f.dirty || size!=f.size))) return 0;
    if (f.size!=size) {
        Bitmap desc={.size=sizeof(Bitmap),.width=f.size,.height=-f.size,.planes=1,.depth=32};
        H next=CreateDIBSection(dc,&desc,0,&bits,0,0);
        if (!next) return 0;
        H old=SelectObject(dc,next);
        if (!old) { DeleteObject(next); return 0; }
        if (surface) DeleteObject(surface); else original=old;
        surface=next;
        size=f.size; f.dirty=1;
    }
    Point pos={f.x,f.y};
    if (f.dirty) {
        Point dim={size,size},zero={0};
        const unsigned char blend[]={0,0,255,1}; // AC_SRC_OVER, AC_SRC_ALPHA
        memcpy(bits,f.pixels,(WP)size*size*4);
        if (!UpdateLayeredWindow(window,0,&pos,&dim,dc,&zero,0,blend,2)) return 0;
    } else if (origin.x!=pos.x || origin.y!=pos.y) {
        if (!SetWindowPos(window,0,f.x,f.y,0,0,0x15)) return 0; // NOSIZE | NOZORDER | NOACTIVATE
    }
    lastFrame=f; lastFrame.pixels=bits;origin=pos;
    return 1;
}
static void releasePet(void) {
    if (!pressed) return;
    // Sample the release monitor and its lastFrame geometry before up() picks a
    // landing spot. This also covers a fast drag between two timer ticks.
    move_pet(cursor.x,cursor.y);
    updateSpace(0);
    pressed=0; ReleaseCapture(); up(cursor.x,cursor.y);
}
static int draw(void) {
    if (busy) return 1;
    double now=seconds();
    GetCursorPos(&cursor);
    if (pressed) {
        if (GetAsyncKeyState(GetSystemMetrics(23)?2:1)&0x8000) move_pet(cursor.x,cursor.y);
        else releasePet();
    }
    if (now-refresh>=(pressed || on_ledge()?0.045:0.345) && !updateSpace(0)) refresh=now;
    double delta=now-previous;
    previous=now;
    Frame frame=tick(delta>0.5?0.5:delta,cursor.x,cursor.y);
    if (!present(frame)) return 0;
    int delay=frame.delay;
    if (pressed && delay>16) delay=16;
    int due=(pressed || on_ledge()?50:350)-(int)((now>refresh?now-refresh:0)*1000);
    if (delay>due) delay=due;
    if (delay>300) delay=300;
    return SetTimer(window,TICK,delay<10?10:(U)delay,0)!=0;
}
static H makeMenu(const int *ids) {
    H menu=CreatePopupMenu();
    if(!menu)return 0;
    for(int i=0;i<menuCountQ(ids);i++){
        int id=ids[i];
        if(id==EXTRAS||id==SETTINGS){
            H sub=makeMenu(id==EXTRAS?playIDs:settingsIDs);
            if(!sub||!AppendMenuW(menu,0x10,(WP)sub,id==EXTRAS?L"更多动作":L"位置与大小")){
                if(sub)DestroyMenu(sub);
                DestroyMenu(menu);return 0;
            }
        }else if(!AppendMenuW(menu,id?(checked(id)?8:0):0x800,id,labels[id])){
            DestroyMenu(menu);return 0;
        }
    }
    return menu;
}
static void resumePet(int action){
    if (action==EXIT_APP) {DestroyWindow(window);return;}
    if (action==PERCH) updateSpace(0);
    if (action>=PET&&action<=CHASE)command(action);
    previous=seconds();
    if (!draw())DestroyWindow(window);
}
static void showMenu(void) {
    if (busy||pressed) return;
    armed=0;busy=1;KillTimer(window,TICK);GetCursorPos(&cursor);
    updateSpace(0);
    H menu=makeMenu(trayIDs);
    int action=0;
    if(menu){
        H previousWindow=GetForegroundWindow();
        SetForegroundWindow(window);
        Point p=cursor;
        action=TrackPopupMenuEx(menu,0x102,p.x,p.y,window,0);
        DestroyMenu(menu); PostMessageW(window,0,0,0);
        if (previousWindow && previousWindow!=window && GetForegroundWindow()==window &&
            IsWindowVisible(previousWindow) && !IsIconic(previousWindow)) SetForegroundWindow(previousWindow);
    }
    busy=0;resumePet(action);
}
static void dropBuffer(void){
    if(barBmp){SelectObject(barDC,barOrig);DeleteObject(barBmp);barBmp=0;}
    if(barDC){DeleteDC(barDC);barDC=0;}
    barBits=0;
}
static int paintBar(void){
    if(!showing||!barBits)return 0;
    paintQ(&bar,barBits,bar.w,bar.h);
    Point at={bar.x,bar.y},dim={bar.w,bar.h},zero={0};
    const unsigned char blend[]={0,0,255,1};
    return UpdateLayeredWindow(strip,0,&at,&dim,barDC,&zero,0,blend,2);
}
static int captured,watchLeave;
static void hideBar(int action){
    if(!showing)return;
    if(action==MORE){
        if(captured){captured=0;ReleaseCapture();}
        toggleQ(&bar);
        if(paintBar())return;
        action=0;
    }
    showing=watchLeave=0;
    if(captured){captured=0;ReleaseCapture();}
    int restore=GetForegroundWindow()==strip;
    ShowWindow(strip,0);dropBuffer();
    if(restore&&prior&&prior!=strip&&IsWindowVisible(prior)&&!IsIconic(prior))SetForegroundWindow(prior);
    busy=0;
    resumePet(action);
}
static LP barProc(H h,U msg,WP w,LP l){
    if(!showing)return DefWindowProcW(h,msg,w,l);
    int x=(short)l,y=(short)(l>>16);
    switch(msg){
    case 0x10:case 0x1f:case 0x204:case 0x7e:case 0x2e0:hideBar(0);return 0;
    case 6:if(!(w&65535)){prior=0;hideBar(0);}return 0;
    case 0x215:if(captured){captured=0;hideBar(0);}return 0;
    case 0x201:
        pressQ(&bar,x,y);captured=1;SetCapture(h);paintBar();return 0;
    case 0x200:
        if(!watchLeave){MouseTrack tr={sizeof tr,2,h,0};watchLeave=TrackMouseEvent(&tr);}
        if(moveQ(&bar,x,y))paintBar();
        return 0;
    case 0x2a3:
        watchLeave=0;
        if(moveQ(&bar,-1,-1))paintBar();
        return 0;
    case 0x202:if(captured)hideBar(releaseQ(&bar,x,y));return 0;
    case 0x100:
        if(w==27)hideBar(0);
        else if(w==13||w==32){
            if(bar.hot>=0&&!(l&(1LL<<30))){
                int id=activateQ(&bar);
                if(id)hideBar(id);
                else if(!paintBar())hideBar(0);
            }
        }else if(w==9){
            keyQ(&bar,GetKeyState(16)<0?-1:1);
            if(!paintBar())hideBar(0);
        }else if(w>=37&&w<=40){
            arrowQ(&bar,(w==39)-(w==37),(w==40)-(w==38));
            if(!paintBar())hideBar(0);
        }else if(bar.confirm){
            int x=w=='X'&&!(l&(1LL<<30))&&GetKeyState(17)>=0&&GetKeyState(18)>=0;
            if(confirmQ(&bar,x))hideBar(EXIT_APP);
            else if(!paintBar())hideBar(0);
        }
        return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}
static void openBar(void){
    if(busy||pressed||!size)return;
    Monitor m={.size=sizeof m};
    H mon=MonitorFromPoint((Point){origin.x+size/2,origin.y+size/2},2);
    if(!mon||!GetMonitorInfoW(mon,&m)||!placeQuick(&bar,bounds(m.work),catBox(lastFrame),ratio)){
        showMenu();return;
    }
    if(!strip){
        H mod=GetModuleHandleW(0);
        WindowClass cls={.proc=barProc,.module=mod,.cursor=LoadCursorW(0,(Text)32512),.name=L"Bala.Quick"};
        RegisterClassW(&cls);
        strip=CreateWindowExW(0x00080088,cls.name,L"吧啦 · 快捷动作",0x80000000,bar.x,bar.y,bar.w,bar.h,window,0,mod,0);
    }
    if(!strip){showMenu();return;}
    Bitmap desc={.size=sizeof(Bitmap),.width=bar.w,.height=-bar.fullH,.planes=1,.depth=32};
    barDC=CreateCompatibleDC(dc);
    if(barDC)barBmp=CreateDIBSection(barDC,&desc,0,&barBits,0,0);
    if(!barBmp){dropBuffer();showMenu();return;}
    barOrig=SelectObject(barDC,barBmp);
    if(!barOrig){dropBuffer();showMenu();return;}
    prior=GetForegroundWindow();busy=showing=1;KillTimer(window,TICK);
    if(!paintBar()){hideBar(0);showMenu();return;}
    ShowWindow(strip,5);
    if(showing){SetForegroundWindow(strip);SetFocus(strip);}
    if(showing&&GetForegroundWindow()!=strip){hideBar(0);showMenu();}
}
static LP callback(H h,U msg,WP w,LP l) {
    if (msg==taskbar && taskbar && tray.window) {
        Shell_NotifyIconW(0,&tray);
        return 0;
    }
    switch (msg) {
    case 0x84: // WM_NCHITTEST
        if (size && !pressed && !hit((short)l-origin.x,(short)(l>>16)-origin.y)) return -1;
        return 1;
    case 0x21: return 3; // WM_MOUSEACTIVATE: MA_NOACTIVATE
    case 0x201:
        armed=0;if(showing){hideBar(0);return 0;}if(busy)return 0;
        GetCursorPos(&cursor);
        pressed=1; refresh=-1; SetCapture(h); down(cursor.x,cursor.y);
        if (!draw()) DestroyWindow(h);
        return 0;
    case 0x200:
        if(armed&&GetCursorPos(&cursor)&&!rightClickQ(cursor.x,cursor.y,rightStart.x,rightStart.y,ratio))armed=0;
        if (pressed && GetCursorPos(&cursor)) move_pet(cursor.x,cursor.y);
        return 0;
    case 0x202: case 0x215: // up, capture stolen
        if (pressed) {
            GetCursorPos(&cursor); releasePet();
            if (!draw()) DestroyWindow(h);
        }
        return 0;
    case 0x204:
        armed=0;if(showing){hideBar(0);return 0;}
        if(!pressed&&!busy&&GetCursorPos(&rightStart))armed=1;
        return 0;
    case 0x205:{
        int ok=armed;armed=0;
        if(ok&&GetCursorPos(&cursor)&&rightClickQ(cursor.x,cursor.y,rightStart.x,rightStart.y,ratio))openBar();
        return 0;
    }
    case TRAY_EVENT:
        if(showing)hideBar(0);
        if (l==0x205) showMenu();
        else if (l==0x202) {
            command(HOME);
            if (!draw()) DestroyWindow(h);
        }
        return 0;
    case 0x2e0: case 0x7e: case 0x1a: if(showing)hideBar(0);refresh=-1; return 0; // DPI, display, work area
    case 0x113:
        if (w==TICK && !draw()) DestroyWindow(h);
        return 0;
    case 2: // WM_DESTROY
        showing=0;dropBuffer();
        KillTimer(h,TICK);
        if (tray.window) Shell_NotifyIconW(2,&tray);
        if (surface) { SelectObject(dc,original); DeleteObject(surface); }
        if (dc) DeleteDC(dc);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}

static int run(void) {
    H mutex=CreateMutexW(0,0,L"Local\\Bala.DesktopPet.Instance");
    if (mutex && GetLastError()==183) return 0;
    if (!QueryPerformanceFrequency(&frequency) || !frequency) return 1;
    H module=GetModuleHandleW(0);
    H icon=LoadIconW(module,(Text)1);
    if (!icon) icon=LoadIconW(0,(Text)32512);
    WindowClass cls={.proc=callback,.module=module,.icon=icon,
        .cursor=LoadCursorW(0,(Text)32649),.name=L"Bala.DesktopPet.Window"};
    if (!RegisterClassW(&cls)) return 1;
    // WS_EX_TOPMOST | TOOLWINDOW | LAYERED | NOACTIVATE, WS_POPUP
    window=CreateWindowExW(0x08080088,cls.name,L"吧啦",0x80000000,0,0,1,1,0,0,module,0);
    dc=CreateCompatibleDC(0);
    if (!window || !dc) return 1;
    GetCursorPos(&cursor);
    if (!updateSpace(1)) return 1;
    previous=seconds();
    if (!draw()) return 1;
    ShowWindow(window,4);
    taskbar=RegisterWindowMessageW(L"TaskbarCreated");
    tray=(Tray){.size=sizeof(Tray),.window=window,.id=1,.flags=7,.message=TRAY_EVENT,
                .icon=icon,.tip=L"吧啦 · 右键打开菜单"};
    Shell_NotifyIconW(0,&tray);
    Msg m;
    int result;
    while ((result=GetMessageW(&m,0,0,0))>0) {
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    return result<0;
}
void WinMainCRTStartup(void) {
    int code=run();
    if (code) MessageBoxW(0,L"无法启动吧啦。请检查程序是否完整，再重新打开。",L"吧啦",0x10);
    ExitProcess(code);
}
