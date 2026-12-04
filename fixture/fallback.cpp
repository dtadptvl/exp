// Experiment only: non-consuming preemption around the frozen SendInput engine.
// Releases are delegated to its existing cleanup. No restore on user abort.
#include "config.hpp"
#include "dota_window.hpp"
#include "hook_input.hpp"
#include "input_engine.hpp"
#include "layout.hpp"
#include <windows.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace std::chrono_literals;
namespace {
constexpr UINT kDone=WM_APP+91;
constexpr ULONG_PTR kIndependent=0x4E425445u;
std::atomic<bool> abortDraw{},drawing{},done{};
std::atomic<LONGLONG> detected{},simulation{},finished{};
std::atomic<int> triggerKind{},ctrlAtTrigger{},mouseAtTrigger{},externalFlag{};
std::atomic<ULONG_PTR> triggerExtra{};
HWND target=nullptr;
DWORD owner=0;
int canvasClicks=0;
unsigned clickState=0;
LONGLONG qpc(){LARGE_INTEGER v{};QueryPerformanceCounter(&v);return v.QuadPart;}
bool state(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
bool focused(){DWORD pid=0;return GetForegroundWindow()==target&&GetWindowThreadProcessId(target,&pid)&&pid==owner;}
bool bodyReady(){return focused()&&!state(VK_CONTROL)&&!state(VK_LBUTTON)&&!state(VK_RBUTTON)&&!state(VK_SHIFT)&&!state(VK_MENU);}
void preempt(int msg, int injected, ULONG_PTR extra) {
    if(!drawing.load()||!focused()||detected.load()!=0)return;
    triggerKind=msg;ctrlAtTrigger=state(VK_CONTROL);mouseAtTrigger=state(VK_LBUTTON);externalFlag=injected;triggerExtra=extra;
    detected=qpc();abortDraw=true;
}
bool ownHookEvent(ULONG_PTR extra,bool injected) {
    // The actual x64 hook in this session delivered a zero-extended low
    // word for the frozen 64-bit tag. Only match that observed form on an
    // injected event; do not discard unrelated injected input.
    return extra==md::selfInputExtraInfo() ||
        (injected&&extra==static_cast<DWORD>(md::selfInputExtraInfo()));
}
LRESULT CALLBACK mouse(int n,WPARAM w,LPARAM l){
    if(n==HC_ACTION){const auto& e=*reinterpret_cast<const MSLLHOOKSTRUCT*>(l);
        const bool injected=(e.flags&LLMHF_INJECTED)!=0;
        if(!ownHookEvent(e.dwExtraInfo,injected))preempt(static_cast<int>(w),injected,e.dwExtraInfo);}
    return CallNextHookEx(nullptr,n,w,l);
}
LRESULT CALLBACK keyboard(int n,WPARAM w,LPARAM l){
    if(n==HC_ACTION&&(w==WM_KEYDOWN||w==WM_SYSKEYDOWN)){const auto& e=*reinterpret_cast<const KBDLLHOOKSTRUCT*>(l);
        const bool injected=(e.flags&LLKHF_INJECTED)!=0;
        if(!ownHookEvent(e.dwExtraInfo,injected))preempt(static_cast<int>(w),injected,e.dwExtraInfo);}
    return CallNextHookEx(nullptr,n,w,l);
}
LRESULT CALLBACK canvasProc(HWND w,UINT msg,WPARAM flags,LPARAM l){
    // Only flag observer, not an application or game emulator.
    if(msg==WM_LBUTTONDOWN&&GetMessageExtraInfo()==static_cast<LPARAM>(kIndependent)){
        ++canvasClicks;clickState=static_cast<unsigned>(flags);
    }
    return DefWindowProcW(w,msg,flags,l);
}
bool actor(POINT p,bool move,bool up=false){
    if(!focused())return false;
    INPUT e{};
    if(move){
        int32_t x=0,y=0;md::screenPixelToVirtualAbsolute(p.x,p.y,x,y);
        e=md::makeTaggedMouseInput(MOUSEEVENTF_MOVE|MOUSEEVENTF_ABSOLUTE|MOUSEEVENTF_VIRTUALDESK|MOUSEEVENTF_MOVE_NOCOALESCE,x,y);
    }else e=md::makeTaggedMouseInput(up?MOUSEEVENTF_LEFTUP:MOUSEEVENTF_LEFTDOWN);
    e.mi.dwExtraInfo=kIndependent;
    return SendInput(1,&e,sizeof(e))==1;
}
}
int wmain(int argc,wchar_t** argv) {
    SetProcessDPIAware();
    const bool canvas=argc==3&&std::wstring_view(argv[1])==L"--isolated-canvas";
    const bool demo=argc==9&&std::wstring_view(argv[1])==L"--confirmed-demo-motion";
    if(!canvas&&!demo){
        std::cerr<<"fallback --isolated-canvas outdir | --confirmed-demo-motion pid hwnd l t r b outdir\n";return 2;
    }
    if(!canvas)owner=std::stoul(argv[2]);
    md::ScreenRect map{};
    if(canvas){
        md::setTargetProcessNameForTest(L"fallback.exe");
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=canvasProc;wc.lpszClassName=L"MapDrawerCancelFixture";
        wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
        RegisterClassW(&wc);
        target=CreateWindowExW(WS_EX_TOPMOST,wc.lpszClassName,L"Isolated MapDrawer cancel fixture",
           WS_POPUP,100,100,830,600,nullptr,nullptr,wc.hInstance,nullptr);
        if(!target)return 3;
        owner=GetCurrentProcessId();ShowWindow(target,SW_SHOW);SetForegroundWindow(target);
        map={140,210,357,428};
    } else {
        target=reinterpret_cast<HWND>(std::stoull(argv[3]));
        map={std::stoi(argv[4]),std::stoi(argv[5]),std::stoi(argv[6]),std::stoi(argv[7])};
        const auto client=md::getWindowClientScreenRect(target);
        if(!client.isValid(400)||map.left<client.left||map.top<client.top||
            map.right>client.right||map.bottom>client.bottom)return 4;
    }
    if(!bodyReady()||!md::isDotaWindow(target))return 4;
    const std::filesystem::path dir=canvas?argv[2]:argv[8];
    std::filesystem::create_directories(dir);
    const auto trace=(dir/"engine.tsv").wstring();
    SetEnvironmentVariableW(L"MAPDRAWER_DRAW_TRACE",trace.c_str());
    const auto cfg=md::makeTimingPreset(md::TimingProfile::SamplingBalanced);
    const auto plan=md::planDrawing(L"STOP FEEDING MID",map,cfg);
    const auto hm=SetWindowsHookExW(WH_MOUSE_LL,mouse,GetModuleHandleW(nullptr),0);
    const auto hk=SetWindowsHookExW(WH_KEYBOARD_LL,keyboard,GetModuleHandleW(nullptr),0);
    if(!hm||!hk){if(hm)UnhookWindowsHookEx(hm);if(hk)UnhookWindowsHookEx(hk);return 5;}
    POINT initial{},last{};GetCursorPos(&initial);
    const POINT independent{initial.x+(initial.x<1200?45:-45),initial.y+(initial.y<700?34:-34)};
    if(!canvas && !(independent.x<map.left || independent.x>=map.right || independent.y<map.top || independent.y>=map.bottom)){
        UnhookWindowsHookEx(hm);UnhookWindowsHookEx(hk);return 6;
    }
    const auto thread=GetCurrentThreadId();
    MSG msg{};
    PeekMessageW(&msg,nullptr,WM_USER,WM_USER,PM_NOREMOVE);
    md::DrawStats stats;
    bool sent=false;
    drawing=true;
    std::thread engine([&]{
        stats=md::executeDrawingPlan(plan,cfg,abortDraw,false);
        finished=qpc();drawing=false;done=true;
    });
    std::thread input([&]{
        for(int counter=0;counter<650&&!done.load()&&focused();++counter){
            if(state(VK_CONTROL)&&state(VK_LBUTTON)) {
                // Give the engine a short interval inside the first stroke.
                std::this_thread::sleep_for(22ms);
                if(!done.load()&&focused()){
                    simulation=qpc();sent=actor(independent,!canvas);
                    if(canvas&&sent) {
                        std::this_thread::sleep_for(150ms);
                        actor(independent,false,true);
                    }
                }
                break;
            }
            std::this_thread::sleep_for(2ms);
        }
        while(!done.load())std::this_thread::sleep_for(10ms);
        PostThreadMessageW(thread,kDone,0,0);
    });
    while(GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==kDone)break;
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    engine.join();input.join();UnhookWindowsHookEx(hm);UnhookWindowsHookEx(hk);
    GetCursorPos(&last);
    LARGE_INTEGER hz{};QueryPerformanceFrequency(&hz);
    std::ofstream file(dir/"handoff.csv");
    file<<"type,qpc_hz,injected_qpc,hook_qpc,finish_qpc,msg,ctrl_at_hook,lmb_at_hook,external_injected,completed,input_error,controls_clear,canvas_clicks,canvas_flags,initial_x,initial_y,actor_x,actor_y,final_x,final_y\n";
    const bool clear=!state(VK_CONTROL)&&!state(VK_LBUTTON);
    file<<(canvas?"canvas-button":"demo-move")<<','<<hz.QuadPart<<','<<simulation<<','<<detected<<','<<finished<<','<<triggerKind<<','
        <<ctrlAtTrigger<<','<<mouseAtTrigger<<','<<externalFlag<<','<<stats.completed<<','<<stats.inputSendFailed<<','<<clear<<','
        <<canvasClicks<<','<<clickState<<','<<initial.x<<','<<initial.y<<','<<independent.x<<','<<independent.y<<','<<last.x<<','<<last.y<<'\n';
    std::cout<<"sent="<<sent<<" trigger="<<detected.load()<<" extra=0x"<<std::hex<<triggerExtra.load()<<" expected_self=0x"<<md::selfInputExtraInfo()<<std::dec<<" engine_return="<<finished.load()<<" drawn="<<stats.completed
             <<" clear="<<clear<<" canvas_clicks="<<canvasClicks<<" canvas_flags="<<clickState<<'\n';
    if(canvas)DestroyWindow(target);
    return sent&&detected!=0&&!stats.completed&&clear&&!stats.inputSendFailed?0:7;
}
