// Isolated private Demo Hero study. No attachment to the game process,
// raw-input fabrication, input suppression, elevated or background dispatch.
#include "config.hpp"
#include "dota_window.hpp"
#include "emoji.hpp"
#include "input_engine.hpp"
#include "layout.hpp"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <thread>
#include <vector>

namespace fs=std::filesystem;
using namespace std::chrono_literals;
using md::ScreenRect;
using md::Vec2;
LONG64 tick(){LARGE_INTEGER v{};QueryPerformanceCounter(&v);return v.QuadPart;}
bool down(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
bool same(ScreenRect a,ScreenRect b){return a.left==b.left&&a.right==b.right&&a.top==b.top&&a.bottom==b.bottom;}
bool includes(ScreenRect r,POINT p){return p.x>=r.left&&p.x<r.right&&p.y>=r.top&&p.y<r.bottom;}
bool idle(){return !down(VK_CONTROL)&&!down(VK_SHIFT)&&!down(VK_MENU)&&!down(VK_LBUTTON)&&!down(VK_RBUTTON);}
bool belongs(HWND h,DWORD pid){DWORD actual=0; return IsWindow(h)&&GetWindowThreadProcessId(h,&actual)&&actual==pid;}
bool active(HWND h,DWORD pid,ScreenRect r){return GetForegroundWindow()==h&&belongs(h,pid)&&same(md::getWindowClientScreenRect(h),r);}

struct Frame {
    LONG64 start{},end{};
    POINT pointer{};
    bool ctrl{},left{},right{},focus{};
    std::vector<unsigned char> pixels;
};
struct Capture {
    HDC screen{}, mem{};
    HBITMAP dib{};
    HGDIOBJ old{};
    void* bits{};
    ScreenRect area;
    int width{},height{};
    explicit Capture(ScreenRect r,int factor=1):area(r),width(r.width()/factor),height(r.height()/factor){
        screen=GetDC(nullptr);if(!screen)return;
        mem=CreateCompatibleDC(screen);if(!mem)return;
        BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=width;
        bi.bmiHeader.biHeight=-height;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
        dib=CreateDIBSection(screen,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
        if(dib)old=SelectObject(mem,dib);
    }
    ~Capture(){if(old&&old!=HGDI_ERROR)SelectObject(mem,old);if(dib)DeleteObject(dib);if(mem)DeleteDC(mem);if(screen)ReleaseDC(nullptr,screen);}
    Frame capture(HWND h) {
        Frame f;f.start=tick();GetCursorPos(&f.pointer);f.ctrl=down(VK_CONTROL);f.left=down(VK_LBUTTON);f.right=down(VK_RBUTTON);
        f.focus=GetForegroundWindow()==h;
        if(f.focus&&old&&old!=HGDI_ERROR&&StretchBlt(mem,0,0,width,height,screen,area.left,area.top,area.width(),area.height(),SRCCOPY)&&GdiFlush()){
            f.end=tick();const auto* p=static_cast<unsigned char*>(bits);
            f.pixels.assign(p,p+static_cast<size_t>(width)*height*4);
        }else f.end=tick();
        return f;
    }
};
struct Row {LONG64 begin{},end{};UINT msg{};WPARAM flags{};POINT target{},cursor{};bool ok{},ctrl{},left{};DWORD err{};};
struct Sender {
    HWND h{};DWORD pid{};ScreenRect client{}; bool synchronous{},stream{},concurrent{};
    std::vector<Row> rows;
    bool event(UINT msg,WPARAM flags,POINT p,bool checkFocus=true) {
        if(!belongs(h,pid) || (checkFocus && !active(h,pid,client)))return false;
        const bool keyboard=msg==WM_KEYDOWN || msg==WM_KEYUP;
        POINT loc=p;
        if(!keyboard) {
            if(!includes(client,p)||!ScreenToClient(h,&loc))return false;
        }
        LPARAM packed=MAKELPARAM(static_cast<WORD>(loc.x),static_cast<WORD>(loc.y));
        if(keyboard) {
            const auto sc=MapVirtualKeyW(static_cast<UINT>(flags),MAPVK_VK_TO_VSC);
            packed=static_cast<LPARAM>(1u | ((sc&255u)<<16u) | ((msg==WM_KEYUP)?0xC0000000u:0u));
        }
        Row r;r.begin=tick();r.msg=msg;r.flags=flags;r.target=p;
        GetCursorPos(&r.cursor);r.ctrl=down(VK_CONTROL);r.left=down(VK_LBUTTON);
        SetLastError(0);
        if(stream) {
            INPUT in{};
            if(msg==WM_MOUSEMOVE) {
                int32_t x=0,y=0;md::screenPixelToVirtualAbsolute(p.x,p.y,x,y);
                in=md::makeTaggedMouseInput(MOUSEEVENTF_MOVE|MOUSEEVENTF_ABSOLUTE|MOUSEEVENTF_VIRTUALDESK|MOUSEEVENTF_MOVE_NOCOALESCE,x,y);
            } else if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP)
                in=md::makeTaggedMouseInput(msg==WM_LBUTTONDOWN?MOUSEEVENTF_LEFTDOWN:MOUSEEVENTF_LEFTUP);
            else return false;
            r.ok=SendInput(1,&in,sizeof(in))==1;
        } else if(synchronous) {
            DWORD_PTR result=0;
            r.ok=SendMessageTimeoutW(h,msg,flags,packed,SMTO_BLOCK|SMTO_ABORTIFHUNG|SMTO_ERRORONEXIT,100,&result)!=0;
        } else r.ok=PostMessageW(h,msg,flags,packed)!=FALSE;
        r.err=r.ok?0:GetLastError();r.end=tick();rows.push_back(r);
        return r.ok;
    }
};
md::DrawingPlan shape(std::wstring_view id, ScreenRect r, const md::TimingConfig& cfg) {
    if(id==L"go")return md::planDrawing(L"GO",r,cfg);
    if(id==L"buy")return md::planDrawing(L"BUY BKB",r,cfg);
    if(id==L"do")return md::planDrawing(L"DO U GET IT?",r,cfg);
    if(id==L"long")return md::planDrawing(L"STOP FEEDING MID",r,cfg);
    if(id==L"heart")return md::planEmoji(md::emojiIndex("love"),r);
    if(id==L"like")return md::planEmoji(md::emojiIndex("like"),r);
    if(id==L"haha")return md::planEmoji(md::emojiIndex("haha"),r);
    std::vector<md::Stroke> s;
    if(id==L"line")s={{{.26,.40},{.76,.40}}};
    if(id==L"vertical")s={{{.55,.24},{.55,.73}}};
    if(id==L"zigzag")s={{{.26,.29},{.69,.29},{.35,.51},{.71,.51},{.33,.69}}};
    if(id==L"rectangle")s={{{.30,.25},{.71,.25},{.71,.65},{.30,.65},{.30,.25}}};
    if(id==L"two")s={{{.25,.31},{.65,.31}},{{.34,.53},{.74,.62}}};
    md::DrawingPlan p;p.targetRect=r;
    p.glyphHeightPx=r.height()*.48;p.glyphWidthScalePx=r.width()*.45;
    for(auto& st:s){
        for(auto& v:st){v.x=r.left+v.x*r.width();v.y=r.top+v.y*r.height();}
        for(size_t i=1;i<st.size();++i)p.totalInkPx+=std::hypot(st[i].x-st[i-1].x,st[i].y-st[i-1].y);
        if(!p.strokes.empty())p.totalTravelPx+=std::hypot(st.front().x-p.strokes.back().back().x,st.front().y-p.strokes.back().back().y);
        p.strokes.push_back(std::move(st));
    }
    return p;
}
// Pacing is relative to the previous dispatch, not catch-up scheduling.
bool waitActive(Sender& s,double ms) {
    auto end=std::chrono::steady_clock::now()+std::chrono::duration<double,std::milli>(ms);
    while(std::chrono::steady_clock::now()<end){
        if(!active(s.h,s.pid,s.client)||(!s.concurrent&&!idle()))return false;
        std::this_thread::sleep_for(1ms);
    }
    return active(s.h,s.pid,s.client)&&(s.concurrent||idle());
}
bool addressedDraw(Sender& s, const md::DrawingPlan& p, const md::TimingConfig& cfg, bool sendKey, POINT orig) {
    const auto events=md::collectScheduledEventsForTest(p,cfg,orig,false);
    bool ctrl=false,left=false,positioned=false,ok=true;
    POINT next{};double time=0;
    for(const auto& e:events){
        if(!waitActive(s,e.timestampMs-time)){ok=false;break;}
        time=e.timestampMs;
        if(e.input.type==INPUT_KEYBOARD){
            const bool isDown=(e.input.ki.dwFlags&KEYEVENTF_KEYUP)==0;
            if(isDown!=ctrl){
                ctrl=isDown;
                if(sendKey)ok=s.event(ctrl?WM_KEYDOWN:WM_KEYUP,VK_CONTROL,next);
            }
        }else{
            const auto f=e.input.mi.dwFlags;
            if(f&MOUSEEVENTF_MOVE){
                next={e.px,e.py};positioned=true;
                ok=s.event(WM_MOUSEMOVE,(ctrl?MK_CONTROL:0)|(left?MK_LBUTTON:0),next);
            }else if(positioned && (f&MOUSEEVENTF_LEFTDOWN)){
                left=true;ok=s.event(WM_LBUTTONDOWN,(ctrl?MK_CONTROL:0)|MK_LBUTTON,next);
            }else if(positioned && left && (f&MOUSEEVENTF_LEFTUP)){
                ok=s.event(WM_LBUTTONUP,ctrl?MK_CONTROL:0,next);
                if(ok)left=false;
            }
        }
        if(!ok)break;
    }
    if(left)ok=s.event(WM_LBUTTONUP,ctrl?MK_CONTROL:0,next,false)&&ok;
    if(ctrl && sendKey)ok=s.event(WM_KEYUP,VK_CONTROL,next,false)&&ok;
    return ok;
}
int wmain(int argc,wchar_t** argv) {
    SetProcessDPIAware();
    if((argc!=12&&argc!=13) || std::wstring_view(argv[1])!=L"--confirmed-demo"){
        std::cerr<<"nbprobe --confirmed-demo pid hwnd transport trial left top right bottom output screen-mode [arm]\n";return 2;
    }
    const DWORD pid=std::stoul(argv[2]);const auto hwnd=reinterpret_cast<HWND>(std::stoull(argv[3]));
    const auto client=md::getWindowClientScreenRect(hwnd);
    const std::wstring_view mode=argv[4],trial=argv[5];
    const ScreenRect map{std::stoi(argv[6]),std::stoi(argv[7]),std::stoi(argv[8]),std::stoi(argv[9])};
    const bool arm=argc==13&&std::wstring_view(argv[12])==L"arm"&&mode==L"post-key-concurrent";
    if(argc==13&&!arm)return 2;
    if(arm){
        // Wait only for a clean confirmed target. Never activate a window or
        // emit trial input during this wait.
        int clean=0;
        for(int poll=0;poll<1900&&clean<42;++poll){
            POINT pt{};
            clean=(active(hwnd,pid,client)&&idle()&&GetCursorPos(&pt)&&!includes(map,pt))?clean+1:0;
            std::this_thread::sleep_for(30ms);
        }
        if(clean<42){std::cerr<<"Timed out waiting for clean Demo foreground. No input sent.\n";return 3;}
    }
    if(!active(hwnd,pid,client)||!md::isDotaWindow(hwnd)||!client.isValid(500)||!map.isValid(80)||
       !includes(client,{map.left,map.top})||!includes(client,{map.right-1,map.bottom-1})||!idle()){
        std::cerr<<"Private demo target or free controls not verified; no dispatch\n";return 3;
    }
    const bool concurrent=mode==L"post-key-concurrent";
    if(mode!=L"post"&&mode!=L"post-key"&&mode!=L"send"&&mode!=L"send-key"&&mode!=L"baseline"&&!concurrent)return 4;
    const bool hud=trial==L"click"||trial==L"hover";
    const bool baseline=mode==L"baseline";
    const auto cfg=md::makeTimingPreset(md::TimingProfile::SamplingBalanced);
    const auto p=shape(trial,map,cfg);
    if(!hud&&p.strokes.empty())return 5;
    POINT orig{};if(!GetCursorPos(&orig)||includes(map,orig)){
        std::cerr<<"Keep the physical pointer outside the minimap before running\n";return 6;
    }
    const fs::path out=argv[10];
    fs::create_directories(out);
    if(fs::exists(out/"meta.csv"))return 7;
    const auto scaled=[&](double v){return static_cast<int>(std::lround(v*client.height()/1080.));};
    const ScreenRect tile=hud?ScreenRect{client.left,client.top,client.left+scaled(700),client.top+scaled(218)}:map;
    const POINT gear{client.left+scaled(77),client.top+scaled(28)};
    LARGE_INTEGER frequency{};QueryPerformanceFrequency(&frequency);
    Sender sender;sender.h=hwnd;sender.pid=pid;sender.client=client;sender.synchronous=mode==L"send"||mode==L"send-key";sender.stream=baseline;
    sender.concurrent=concurrent;
    std::vector<Frame> frames;
    std::vector<Frame> world;
    std::atomic<bool> stop{},ready{},abort{};
    std::thread observer([&]{
        Capture capt(tile);
        Capture proof(client,3);
        frames.push_back(capt.capture(hwnd));abort=frames.front().pixels.empty();ready=true;
        while(!stop.load()){
            std::this_thread::sleep_for(75ms);
            if(!active(hwnd,pid,client)){abort=true;break;}
            auto f=capt.capture(hwnd);
            if(!f.pixels.empty())frames.push_back(std::move(f));
            if(concurrent){
                auto w=proof.capture(hwnd);
                if(!w.pixels.empty())world.push_back(std::move(w));
            }
        }
    });
    while(!ready.load())std::this_thread::sleep_for(1ms);
    std::this_thread::sleep_for(210ms);
    const auto begin=tick();
    std::thread cue;
    if(arm && !abort.load())cue=std::thread([]{
        std::this_thread::sleep_for(210ms);Beep(660,160);std::this_thread::sleep_for(95ms);Beep(880,160);
    });
    md::DrawStats stats;
    bool ok=!abort.load();
    int schedule=0;
    if(ok&&hud){
        ok=sender.event(WM_MOUSEMOVE,0,gear);
        std::this_thread::sleep_for(180ms);
        if(ok&&trial==L"click"){
            ok=sender.event(WM_LBUTTONDOWN,MK_LBUTTON,gear);
            std::this_thread::sleep_for(105ms);
            ok=sender.event(WM_LBUTTONUP,0,gear,false)&&ok;
        }
    }else if(ok){
        schedule=static_cast<int>(md::estimateExecution(p,cfg).durationMs);
        if(baseline){
            const auto path=(out/"engine.tsv").wstring();
            SetEnvironmentVariableW(L"MAPDRAWER_DRAW_TRACE",path.c_str());
            stats=md::executeDrawingPlan(p,cfg,abort);
            ok=stats.completed;
        }else ok=addressedDraw(sender,p,cfg,mode==L"post-key"||mode==L"send-key"||concurrent,orig);
    }
    const auto end=tick();
    if(cue.joinable())cue.join();
    std::this_thread::sleep_for(hud?950ms:420ms);
    if(hud&&baseline&&active(hwnd,pid,client))ok=sender.event(WM_MOUSEMOVE,0,orig)&&ok;
    stop=true;observer.join();
    POINT final{};GetCursorPos(&final);
    std::ofstream positions(out/"frames.csv");positions<<"frame,begin,end,cursor_x,cursor_y,ctrl,left,right,foreground\n";
    std::ofstream data(out/"frames.bgra",std::ios::binary);
    for(size_t i=0;i<frames.size();++i){
        const auto& f=frames[i];if(f.pixels.empty())continue;
        positions<<i<<','<<f.start<<','<<f.end<<','<<f.pointer.x<<','<<f.pointer.y<<','<<f.ctrl<<','<<f.left<<','<<f.right<<','<<f.focus<<'\n';
        data.write(reinterpret_cast<const char*>(f.pixels.data()),static_cast<std::streamsize>(f.pixels.size()));
    }
    if(concurrent){
        std::ofstream timeline(out/"world.csv");timeline<<"index,begin,end,x,y,ctrl,left,right\n";
        std::ofstream pixels(out/"world.bgra",std::ios::binary);
        for(size_t i=0;i<world.size();++i){
            const auto& f=world[i];timeline<<i<<','<<f.start<<','<<f.end<<','<<f.pointer.x<<','<<f.pointer.y<<','
                <<f.ctrl<<','<<f.left<<','<<f.right<<'\n';
            pixels.write(reinterpret_cast<const char*>(f.pixels.data()),static_cast<std::streamsize>(f.pixels.size()));
        }
        std::ofstream sizes(out/"world-size.txt");sizes<<client.width()/3<<','<<client.height()/3<<'\n';
    }
    std::ofstream meta(out/"meta.csv");
    meta<<"width,height,left,top,hz,begin,end,scheduled_ms,completed,abort,events,strokes,orig_x,orig_y,final_x,final_y,final_ctrl,final_left,final_right\n";
    meta<<tile.width()<<','<<tile.height()<<','<<tile.left<<','<<tile.top<<','<<frequency.QuadPart<<','<<begin<<','<<end<<','<<schedule<<','<<ok<<','
        <<abort<<','<<(hud||!baseline?sender.rows.size():stats.inputEventsSent)<<','<<p.strokes.size()<<','
        <<orig.x<<','<<orig.y<<','<<final.x<<','<<final.y<<','<<down(VK_CONTROL)<<','<<down(VK_LBUTTON)<<','<<down(VK_RBUTTON)<<'\n';
    std::ofstream log(out/"messages.csv");log<<"begin,end,msg,flags,screen_x,screen_y,cursor_x,cursor_y,ctrl,left,ok,error\n";
    for(const auto& q:sender.rows)
        log<<q.begin<<','<<q.end<<','<<q.msg<<','<<q.flags<<','<<q.target.x<<','<<q.target.y<<','
           <<q.cursor.x<<','<<q.cursor.y<<','<<q.ctrl<<','<<q.left<<','<<q.ok<<','<<q.err<<'\n';
    std::ofstream plan(out/"plan.csv");plan<<"stroke,vertex,x,y\n"<<std::setprecision(10);
    for(size_t i=0;i<p.strokes.size();++i)
        for(size_t j=0;j<p.strokes[i].size();++j)plan<<i<<','<<j<<','<<p.strokes[i][j].x<<','<<p.strokes[i][j].y<<'\n';
    std::wofstream machine(out/"mode.txt");machine<<argv[11]<<L"\n"<<mode<<L"\n"<<trial<<L"\n";
    machine<<client.left<<L','<<client.top<<L','<<client.right<<L','<<client.bottom<<L"\n";
    std::cout<<"dispatch_ok="<<ok<<" abort="<<abort<<" captures="<<frames.size()
             <<" elapsed_ms="<<(end-begin)*1000.0/frequency.QuadPart<<" final_ctrl,left,right="
             <<down(VK_CONTROL)<<','<<down(VK_LBUTTON)<<','<<down(VK_RBUTTON)<<'\n';
    return ok&&!abort.load()&&frames.size()>=3?0:8;
}
