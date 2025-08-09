#include <windows.h>
#include <stdint.h>
#include <chrono>
#include <string>

#define HOTKEY VK_R
#define OSD_DURATION_MS 1800
static const uintptr_t ADDR_LOCAL_PLAYER_PTR = 0xB6F5F0;
static const uintptr_t OFFSET_PED_HEALTH = 0x540;

static bool g_freeze=false; static float g_lockedHP=0.0f;
static SHORT g_prevKey=0; static volatile bool g_running=true;

static inline uintptr_t GetLocalPlayer(){ return *(uintptr_t*)ADDR_LOCAL_PLAYER_PTR; }
static inline bool ReadPlayerHealth(float& out){ uintptr_t p=GetLocalPlayer(); if(!p) return false; out=*(float*)(p+OFFSET_PED_HEALTH); return true; }
static inline bool WritePlayerHealth(float v){ uintptr_t p=GetLocalPlayer(); if(!p) return false; float* hp=(float*)(p+OFFSET_PED_HEALTH); DWORD old; VirtualProtect(hp,4,PAGE_EXECUTE_READWRITE,&old); *hp=v; VirtualProtect(hp,4,old,&old); return true; }

DWORD WINAPI MainThread(LPVOID){
    while(g_running){
        SHORT now=GetAsyncKeyState(HOTKEY);
        bool pressed=(now & 0x8000) && !(g_prevKey & 0x8000);
        g_prevKey=now;
        if(pressed){
            g_freeze=!g_freeze;
            if(g_freeze){ float cur; if(ReadPlayerHealth(cur)) g_lockedHP=cur; }
        }
        if(g_freeze){ float cur; if(ReadPlayerHealth(cur) && cur!=g_lockedHP) WritePlayerHealth(g_lockedHP); }
        Sleep(10);
    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD r, LPVOID){
    if(r==DLL_PROCESS_ATTACH){ DisableThreadLibraryCalls(h); CreateThread(nullptr,0,MainThread,nullptr,0,nullptr); }
    if(r==DLL_PROCESS_DETACH){ g_running=false; }
    return TRUE;
}