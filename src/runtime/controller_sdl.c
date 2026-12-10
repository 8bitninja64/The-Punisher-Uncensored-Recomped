/* Windows controller adapter. SDL 2 public ABI, dynamically loaded locally.
 * API definitions: SDL release-2.32.10/include/SDL_gamecontroller.h and
 * SDL_joystick.h (zlib). No SDL events or window ownership on the game thread.
 * A single worker owns initialization, event pumping, hotplug and rumble.
 * Game polls copy a small locked snapshot; no driver calls on its hot path.
 */
#include "controller_sdl.h"
#include "pad_menu_filter.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef struct SDL_GameController SDL_GameController;
typedef struct SDL_Joystick SDL_Joystick;
typedef struct { unsigned char major, minor, patch; } SDL_version;
/* SDL uses cdecl even on 32-bit Windows. All integers below mirror SDL's ABI. */
#define API(ret, name, args) static ret (__cdecl *p_##name) args
API(int, SDL_InitSubSystem, (uint32_t));
API(void, SDL_QuitSubSystem, (uint32_t));
API(void, SDL_GetVersion, (SDL_version *));
API(const char *, SDL_GetError, (void));
API(int, SDL_SetHint, (const char *, const char *));
API(void, SDL_PumpEvents, (void));
API(int, SDL_GameControllerEventState, (int));
API(int, SDL_JoystickEventState, (int));
API(void, SDL_GameControllerUpdate, (void));
API(int, SDL_NumJoysticks, (void));
API(int32_t, SDL_JoystickGetDeviceInstanceID, (int));
API(int, SDL_IsGameController, (int));
API(int, SDL_GameControllerAddMapping, (const char *));
API(SDL_GameController *, SDL_GameControllerOpen, (int));
API(void, SDL_GameControllerClose, (SDL_GameController *));
API(int, SDL_GameControllerGetAttached, (SDL_GameController *));
API(const char *, SDL_GameControllerName, (SDL_GameController *));
API(int16_t, SDL_GameControllerGetAxis, (SDL_GameController *, int));
API(uint8_t, SDL_GameControllerGetButton, (SDL_GameController *, int));
API(int, SDL_GameControllerHasRumble, (SDL_GameController *));
API(int, SDL_GameControllerRumble, (SDL_GameController *, uint16_t, uint16_t, uint32_t));

typedef struct {
    XINPUT_STATE state;
    BOOL connected, rumble_supported, rumble_pending;
    XINPUT_VIBRATION rumble;
} Slot;
static Slot slots[4];
static SRWLOCK lock = SRWLOCK_INIT;
static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static HANDLE worker, stop_event, ready_event;
static HMODULE library;
static LONG available;
static wchar_t directory[32768];

static int load_sdl(void)
{
    wchar_t path[32768];
    DWORD n = GetEnvironmentVariableW(L"PUNISHER_CONTROLLER_DIR", directory, 32768);
    if (n >= 32768) return 0;
    if (!n) {
        n = GetModuleFileNameW(NULL, directory, 32768);
        if (!n || n >= 32768) return 0;
        wchar_t *end = wcsrchr(directory, L'\\');
        if (!end) return 0;
        *end = 0;
    }
    /* Reject relative search paths. DLL dependencies may only come from this
     * directory or System32, never a process working-directory search. */
    if (!(directory[1] == L':' || (directory[0] == L'\\' && directory[1] == L'\\'))) return 0;
    if (_snwprintf_s(path, 32768, _TRUNCATE, L"%ls\\SDL2.dll", directory) < 0) return 0;
    library = LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library) { fprintf(stderr,"[CONTROLLER] SDL unavailable (%lu); native XInput retained\n",GetLastError()); return 0; }
#define LOAD(name) do { *(FARPROC *)&p_##name = GetProcAddress(library, #name); if (!p_##name) goto failed; } while (0)
    LOAD(SDL_InitSubSystem); LOAD(SDL_QuitSubSystem); LOAD(SDL_GetVersion);
    LOAD(SDL_GetError); LOAD(SDL_SetHint); LOAD(SDL_PumpEvents);
    LOAD(SDL_GameControllerEventState); LOAD(SDL_JoystickEventState);
    LOAD(SDL_GameControllerUpdate); LOAD(SDL_NumJoysticks);
    LOAD(SDL_JoystickGetDeviceInstanceID); LOAD(SDL_IsGameController);
    LOAD(SDL_GameControllerAddMapping); LOAD(SDL_GameControllerOpen);
    LOAD(SDL_GameControllerClose); LOAD(SDL_GameControllerGetAttached);
    LOAD(SDL_GameControllerName); LOAD(SDL_GameControllerGetAxis);
    LOAD(SDL_GameControllerGetButton); LOAD(SDL_GameControllerHasRumble);
    LOAD(SDL_GameControllerRumble);
#undef LOAD
    SDL_version v; p_SDL_GetVersion(&v);
    if (v.major != 2 || (v.minor == 0 && v.patch < 18)) goto failed;
    fprintf(stderr,"[CONTROLLER] SDL %u.%u.%u\n",v.major,v.minor,v.patch);
    return 1;
failed:
    fprintf(stderr,"[CONTROLLER] incompatible SDL library; native XInput retained\n");
    FreeLibrary(library); library = NULL; return 0;
}

static SHORT invert_y(SHORT value) { return value == -32768 ? 32767 : (SHORT)-value; }
static BYTE trigger(SHORT value) { return value <= 0 ? 0 : (BYTE)((unsigned)value * 255u / 32767u); }

static void read_pad(SDL_GameController *pad, XINPUT_GAMEPAD *out)
{
    /* SDL canonical buttons: A B X Y Back Guide Start LS RS LB RB U D L R. */
    static const WORD bits[15] = {0x1000,0x2000,0x4000,0x8000,0x20,0x400,0x10,0x40,0x80,0x100,0x200,1,2,4,8}; /* Guide 0x400: menu only */
    memset(out,0,sizeof *out);
    for (int i=0;i<15;i++) if (p_SDL_GameControllerGetButton(pad,i)) out->wButtons |= bits[i];
    out->sThumbLX = p_SDL_GameControllerGetAxis(pad,0);
    out->sThumbLY = invert_y(p_SDL_GameControllerGetAxis(pad,1));
    out->sThumbRX = p_SDL_GameControllerGetAxis(pad,2);
    out->sThumbRY = invert_y(p_SDL_GameControllerGetAxis(pad,3));
    out->bLeftTrigger = trigger(p_SDL_GameControllerGetAxis(pad,4));
    out->bRightTrigger = trigger(p_SDL_GameControllerGetAxis(pad,5));
}

static DWORD WINAPI run(void *unused)
{
    (void)unused;
    SDL_GameController *pads[4] = {0};
    int32_t ids[4] = {-1,-1,-1,-1};
    ULONGLONG next_scan = 0;
    if (!load_sdl()) { SetEvent(ready_event); return 0; }
    p_SDL_SetHint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS","1");
    /* This thread never pumps window messages (no SDL video). Without its own
     * joystick thread SDL only learns about raw-input pads (Xbox One/Series,
     * DS4Windows/Steam virtual pads) and hot-plugged XInput/DirectInput pads
     * from messages to a hidden window, so they never appeared (issue #4). */
    p_SDL_SetHint("SDL_JOYSTICK_THREAD","1");
    if (p_SDL_InitSubSystem(0x2000) < 0) {
        fprintf(stderr,"[CONTROLLER] SDL initialization failed: %s\n",p_SDL_GetError());
        FreeLibrary(library); library=NULL; SetEvent(ready_event); return 0;
    }
    wchar_t path[32768];
    if (_snwprintf_s(path,32768,_TRUNCATE,L"%ls\\gamecontrollerdb.txt",directory)>=0) {
        FILE *f = _wfopen(path,L"rb");
        if (f) {
            char line[4096]; int loaded=0, rejected=0;
            while (fgets(line,sizeof line,f)) {
                if (line[0]=='#' || line[0]=='\r' || line[0]=='\n') continue;
                if (p_SDL_GameControllerAddMapping(line)>=0) loaded++; else rejected++;
            }
            fclose(f); fprintf(stderr,"[CONTROLLER] mappings loaded=%d ignored=%d\n",loaded,rejected);
        } else fprintf(stderr,"[CONTROLLER] mapping database unavailable; built-in mappings only\n");
    }
    p_SDL_GameControllerEventState(0); p_SDL_JoystickEventState(0);
    InterlockedExchange(&available,1);
    SetEvent(ready_event);
    while (WaitForSingleObject(stop_event,0)==WAIT_TIMEOUT) {
        for (MSG msg; PeekMessageW(&msg,NULL,0,0,PM_REMOVE);) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        p_SDL_PumpEvents(); p_SDL_GameControllerUpdate();
        for (int port=0;port<4;port++) if (pads[port] && !p_SDL_GameControllerGetAttached(pads[port])) {
            p_SDL_GameControllerClose(pads[port]); pads[port]=NULL; ids[port]=-1;
            AcquireSRWLockExclusive(&lock); memset(&slots[port],0,sizeof slots[port]); ReleaseSRWLockExclusive(&lock);
            fprintf(stderr,"[CONTROLLER] port %d disconnected\n",port+1); next_scan=0;
        }
        ULONGLONG now=GetTickCount64();
        if (now>=next_scan) {
            next_scan=now+250;
            int count=p_SDL_NumJoysticks();
            for (int i=0;i<count;i++) {
                int32_t id=p_SDL_JoystickGetDeviceInstanceID(i); int used=0,free_port=-1;
                for (int p=0;p<4;p++) { if(ids[p]==id) used=1; if(!pads[p] && free_port<0) free_port=p; }
                if (id<0 || used || free_port<0 || !p_SDL_IsGameController(i)) continue;
                SDL_GameController *pad=p_SDL_GameControllerOpen(i);
                if (!pad) { fprintf(stderr,"[CONTROLLER] open failed: %s\n",p_SDL_GetError()); continue; }
                pads[free_port]=pad; ids[free_port]=id;
                fprintf(stderr,"[CONTROLLER] port %d: %s (rumble=%d)\n",free_port+1,p_SDL_GameControllerName(pad),p_SDL_GameControllerHasRumble(pad));
            }
        }
        for (int p=0;p<4;p++) if (pads[p]) {
            XINPUT_GAMEPAD sample; read_pad(pads[p],&sample);
            int rumble_supported=p_SDL_GameControllerHasRumble(pads[p]);
            XINPUT_VIBRATION vibration; BOOL send;
            AcquireSRWLockExclusive(&lock);
            Slot *s=&slots[p];
            if (!s->connected || memcmp(&s->state.Gamepad,&sample,sizeof sample)) ++s->state.dwPacketNumber;
            s->state.Gamepad=sample; s->connected=TRUE; s->rumble_supported=rumble_supported;
            send=s->rumble_pending; vibration=s->rumble; s->rumble_pending=FALSE;
            ReleaseSRWLockExclusive(&lock);
            if (send && p_SDL_GameControllerRumble(pads[p],vibration.wLeftMotorSpeed,vibration.wRightMotorSpeed,1000)<0)
                fprintf(stderr,"[CONTROLLER] rumble failed: %s\n",p_SDL_GetError());
        }
        WaitForSingleObject(stop_event,4);
    }
    for(int i=0;i<4;i++) if(pads[i]) { p_SDL_GameControllerRumble(pads[i],0,0,0); p_SDL_GameControllerClose(pads[i]); }
    p_SDL_QuitSubSystem(0x2000);
    InterlockedExchange(&available,0);
    FreeLibrary(library); library=NULL;
    return 0;
}

static BOOL CALLBACK init(PINIT_ONCE unused, void *arg, void **ctx)
{
    (void)unused; (void)arg; (void)ctx;
    const char *enabled=getenv("PUNISHER_SDL_CONTROLLERS");
    if (!enabled || strcmp(enabled,"1")) return TRUE;
    stop_event=CreateEventW(NULL,TRUE,FALSE,NULL); ready_event=CreateEventW(NULL,TRUE,FALSE,NULL);
    if (!stop_event || !ready_event) goto failed;
    worker=CreateThread(NULL,0,run,NULL,0,NULL);
    if (!worker) goto failed;
    WaitForSingleObject(ready_event,INFINITE);
    atexit(punisher_controller_shutdown);
    return TRUE;
failed:
    fprintf(stderr,"[CONTROLLER] worker creation failed (%lu); native XInput retained\n",GetLastError());
    if(stop_event) CloseHandle(stop_event); if(ready_event) CloseHandle(ready_event);
    stop_event=ready_event=NULL; return TRUE;
}

void punisher_controller_shutdown(void)
{
    /* Called after consumers stop, never from DllMain. Idempotent/joined. */
    if(worker) { SetEvent(stop_event); WaitForSingleObject(worker,INFINITE); CloseHandle(worker); worker=NULL; }
    if(stop_event) CloseHandle(stop_event); if(ready_event) CloseHandle(ready_event);
    stop_event=ready_event=NULL;
}

/* The F1 menu reads the physical pads (raw); what the game sees while the
 * menu uses them is the shared rule in pad_menu_filter.h (Linux applies the
 * same rule through the framework's input filter hook). */
static PadMenuFilter menu_filter;
void punisher_controller_set_menu_owned(int owned)
{
    pad_menu_filter_set_owned(&menu_filter, owned);
}
DWORD WINAPI punisher_controller_raw_state(DWORD port,XINPUT_STATE *state)
{
    if(port>=4 || !state) return ERROR_BAD_ARGUMENTS;
    InitOnceExecuteOnce(&once,init,NULL,NULL);
    if(!InterlockedCompareExchange(&available,0,0)) return XInputGetState(port,state);
    AcquireSRWLockShared(&lock); BOOL connected=slots[port].connected; *state=slots[port].state; ReleaseSRWLockShared(&lock);
    return connected ? ERROR_SUCCESS : ERROR_DEVICE_NOT_CONNECTED;
}
DWORD WINAPI punisher_controller_state(DWORD port,XINPUT_STATE *state)
{
    DWORD result = punisher_controller_raw_state(port, state);
    if (result != ERROR_SUCCESS) return result;
    XINPUT_GAMEPAD *g = &state->Gamepad;
    const int at_rest = !g->wButtons && g->bLeftTrigger < 30 && g->bRightTrigger < 30;
    unsigned short buttons = g->wButtons;
    if (pad_menu_filter_apply(&menu_filter, port, at_rest, &buttons)) memset(g, 0, sizeof *g);
    else g->wButtons = buttons;
    return result;
}
DWORD WINAPI punisher_controller_rumble(DWORD port,XINPUT_VIBRATION *value)
{
    if(port>=4 || !value) return ERROR_BAD_ARGUMENTS;
    InitOnceExecuteOnce(&once,init,NULL,NULL);
    if(!InterlockedCompareExchange(&available,0,0)) return XInputSetState(port,value);
    AcquireSRWLockExclusive(&lock);
    DWORD result=!slots[port].connected ? ERROR_DEVICE_NOT_CONNECTED : !slots[port].rumble_supported ? ERROR_NOT_SUPPORTED : ERROR_SUCCESS;
    if(!result) { slots[port].rumble=*value; slots[port].rumble_pending=TRUE; }
    ReleaseSRWLockExclusive(&lock); return result;
}
DWORD WINAPI punisher_controller_caps(DWORD port,DWORD flags,XINPUT_CAPABILITIES *caps)
{
    if(port>=4 || !caps) return ERROR_BAD_ARGUMENTS;
    InitOnceExecuteOnce(&once,init,NULL,NULL);
    if(!InterlockedCompareExchange(&available,0,0)) return XInputGetCapabilities(port,flags,caps);
    if(flags && flags!=XINPUT_FLAG_GAMEPAD) return ERROR_BAD_ARGUMENTS;
    AcquireSRWLockShared(&lock); BOOL connected=slots[port].connected,rumble=slots[port].rumble_supported; ReleaseSRWLockShared(&lock);
    memset(caps,0,sizeof *caps);
    if(!connected) return ERROR_DEVICE_NOT_CONNECTED;
    caps->Type=XINPUT_DEVTYPE_GAMEPAD; caps->SubType=XINPUT_DEVSUBTYPE_GAMEPAD;
    caps->Gamepad.wButtons=0xF3FF; caps->Gamepad.bLeftTrigger=caps->Gamepad.bRightTrigger=255;
    caps->Gamepad.sThumbLX=caps->Gamepad.sThumbLY=caps->Gamepad.sThumbRX=caps->Gamepad.sThumbRY=32767;
    if(rumble) caps->Vibration.wLeftMotorSpeed=caps->Vibration.wRightMotorSpeed=65535;
    return ERROR_SUCCESS;
}
