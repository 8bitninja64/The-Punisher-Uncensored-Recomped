#include "recomp_types.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
RECOMP_TLS uint32_t g_eax, g_ebx, g_ecx, g_edx, g_esi, g_edi, g_ebp, g_esp;
RECOMP_TLS uint32_t g_seh_ebp, g_eflags;
RECOMP_TLS int g_df;
ptrdiff_t g_xbox_mem_offset;
static uint8_t *memory;
static int calls;
static int disabled;
void sub_00298BCC_gen(void) { ++calls; MEM32(1024)=2048; g_eax=0; g_esp+=20; }
void sub_002988E1_gen(void) { ++calls; g_eax=0x80004005; g_esp+=28; }
void sub_0029A1E2_gen(void) { ++calls; MEM32(4096)=0x76543210; g_eax=0x1234; g_esp+=16; }
void sub_0029A635_gen(void) { ++calls; memcpy(memory+3072,memory+4096,12);g_eax=3072;g_esp+=12; }
RECOMP_TLS uint16_t g_fp_control_word = 0x027F;
void sub_002921A6_gen(void) { ++calls; g_esp+=16; } /* native matmul fallback; PUNISHER_NATIVE_MATMUL unset here */
void sub_000B8D70(void) { ++calls; g_esp+=4; } /* unlock_all handler; PUNISHER_TEST_UNLOCK_ALL unset here */
int punisher_unlock_all_take(void) { return 0; }
void punisher_unlock_all_note_done(void) {}
/* Options > Recomp Options (src/patches/recomp_options.inc): not exercised here. */
void sub_000BE750_gen(void) {}
void sub_000BE5D0_gen(void) {}
void sub_000BB960_gen(void) {}
void sub_000BB350_gen(void) {}
void sub_000BB260_gen(void) {}
void sub_000BB220_gen(void) {}
void sub_00188FC0(void) {}
void sub_00094BA0(void) {}
void sub_000C3210(void) {}
void sub_000AEA80(void) {}
void sub_000AE9F0(void) {}
void sub_000C2280(void) {}
/* src/patches/ultrawide.inc: not exercised here (tests/test_ultrawide.c). */
void sub_001722B0_gen(void) {}
void sub_00026500_gen(void) {}
void sub_0002B710_gen(void) {}
void sub_0003B260_gen(void) {}
void sub_00051A40_gen(void) {}
void sub_00173060_gen(void) {}
void sub_001A7C80_gen(void) {}
void sub_00179E60_gen(void) {}
void sub_0016FE10_gen(void) {}
void sub_0031E940_gen(void) {}
void sub_00174620_gen(void) {}
void sub_000A1B80_gen(void) {}
void sub_0009D520_gen(void) {}
void sub_0009E1F0_gen(void) {}
void sub_001A6A60_gen(void) {}
void sub_00174910_gen(void) {}
void sub_00175070_gen(void) {}
void sub_00176150_gen(void) {}
int punisher_widescreen_get(void) { return 0; }
uint32_t xbox_HeapAlloc(uint32_t size, uint32_t alignment) { (void)size; (void)alignment; return 0; }
const char *recomp_setting_label(int id) { (void)id; return ""; }
int recomp_setting_get(int id) { (void)id; return 0; }
const char *recomp_setting_value_text(int id, int value) { (void)id; (void)value; return ""; }
int recomp_setting_step(int id, int delta, const char *who) { (void)id; (void)delta; (void)who; return 0; }
int recomp_setting_available(int id) { (void)id; return 0; }
int recomp_setting_needs_restart(int id) { (void)id; return 0; }
void recomp_settings_restore_defaults(const char *who) { (void)who; }
void recomp_settings_unlock_all(const char *who) { (void)who; }
int recomp_settings_unlock_all_state(void) { return 0; }
extern void sub_00298BCC(void);
extern void sub_002988E1(void);
extern void sub_0029A1E2(void);
extern void sub_0029B351_enter(void);
extern void sub_0029A635(void);
extern void sub_002971D7_enter(void);
static int read_equal(const char *folder, const char *name, const void *data, size_t length)
{
    char path[1024]; uint8_t bytes[256];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    if (disabled) return GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES;
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    size_t n = fread(bytes, 1, sizeof(bytes), file); fclose(file);
    return n == length && !memcmp(data, bytes, n);
}
static int absent(const char *folder, const char *name)
{
    char path[1024]; snprintf(path, sizeof(path), "%s/%s", folder, name);
    return GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES;
}
int main(int argc, char **argv)
{
    if (argc != 2 && argc != 3) return 2;
    disabled = argc == 3 && !strcmp(argv[2], "--disabled");
    char folder[1024];
    snprintf(folder, sizeof(folder), "%s/audio_capture_%lu_%llu", argv[1], GetCurrentProcessId(), (unsigned long long)GetTickCount64());
    memory=VirtualAlloc(NULL,8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if (!memory) return 2;
    g_xbox_mem_offset=(ptrdiff_t)memory;
    SetEnvironmentVariableA("PUNISHER_AUDIO_CAPTURE", disabled ? NULL : folder);
    if (!CreateDirectoryA(folder, NULL)) return 2; /* unique fixture output only */
    for (unsigned i=0;i<64;++i) memory[4096+i]=(uint8_t)(i*7);
    MEM32(2048)=1; MEM32(2052)=0; MEM32(2064)=4096; MEM32(2068)=64;
    g_ebx=2; g_ecx=3; g_edx=4; g_esi=5; g_edi=6; g_ebp=7; g_seh_ebp=8; g_eflags=0x602; g_df=1;
    g_esp=128; MEM32(132)=0; MEM32(136)=4096; MEM32(140)=0; MEM32(144)=1024;
    sub_00298BCC();
    if (g_eax || g_esp!=148 || !read_equal(folder,"001_location.bin",memory+4096,8) ||
        !read_equal(folder,"001_descriptor.bin",memory+2048,40) || !read_equal(folder,"001_state_0.bin",memory+4096,64)) return 1;
    uint32_t expected_record[13] = {0x50414341,1,1,GetCurrentThreadId(),128,0,4,0,4096,0,1024,0,0};
    if (!read_equal(folder,"001_record.bin",expected_record,sizeof(expected_record))) return 1;
    g_esp=128; MEM32(132)=9; MEM32(136)=1; MEM32(140)=32; MEM32(144)=4096; MEM32(148)=4; MEM32(152)=1;
    sub_002988E1();
    if (g_eax!=0x80004005 || g_esp!=156 || !read_equal(folder,"002_effect_data.bin",memory+4096,4)) return 1;
    g_esp=128; MEM32(132)=9; MEM32(136)=4096; MEM32(140)=1;
    uint8_t listener_before[48]; memcpy(listener_before,memory+4096,48);
    sub_0029A1E2();
    if (g_eax!=0x1234 || g_esp!=144 || !read_equal(folder,"003_listener.bin",listener_before,48) ||
        !read_equal(folder,"003_state_0.bin",memory+4096,64)) return 1;
    if (g_ebx!=2 || g_ecx!=3 || g_edx!=4 || g_esi!=5 || g_edi!=6 || g_ebp!=7 || g_seh_ebp!=8 || g_eflags!=0x602 || g_df!=1) return 1;
    /* Invalid optional pointers cannot skip or fake the original call. */
    g_esp=128; MEM32(136)=0xffffffff;
    sub_0029A1E2();
    if (g_eax!=0x1234 || g_esp!=144 || calls!=4) return 1;
    g_esp=128; MEM32(132)=0; MEM32(136)=0x118; MEM32(140)=4096; MEM32(144)=48; MEM32(148)=1;
    sub_0029B351_enter();
    if (g_eax!=0x1234 || g_esp!=128 || calls!=4 || !read_equal(folder,"005_transfer.bin",memory+4096,48)) return 1;
    expected_record[2]=4; expected_record[5]=0xfffffffe; expected_record[6]=5;
    expected_record[7]=0;expected_record[8]=0x118;expected_record[9]=4096;expected_record[10]=48;expected_record[11]=1;
    if (!read_equal(folder,"005_record.bin",expected_record,sizeof(expected_record))) return 1;
    /* GP MMIO cannot be mistaken for readable CPU state. */
    MEM32(140)=0xfe830200;
    sub_0029B351_enter();
    if (!absent(folder,"006_transfer.bin")) return 1;
    /* An observer must not consume another subsystem's page-access event. */
    DWORD old_protection;
    if (!VirtualProtect(memory+4096,4096,PAGE_READWRITE|PAGE_GUARD,&old_protection)) return 2;
    MEM32(140)=4096;
    sub_0029B351_enter();
    MEMORY_BASIC_INFORMATION region;
    if (!VirtualQuery(memory+4096,&region,sizeof(region)) || !(region.Protect&PAGE_GUARD) ||
        !absent(folder,"007_transfer.bin")) return 1;
    if (!VirtualProtect(memory+4096,4096,old_protection,&old_protection)) return 2;
    if (g_eax!=0x1234 || g_esp!=128 || calls!=4 || g_ecx!=3 || g_eflags!=0x602) return 1;
    MEM32(132)=3072;MEM32(136)=4096;sub_0029A635();
    if(g_eax!=3072||g_esp!=140||calls!=5||g_ecx!=3||g_eflags!=0x602||
       !read_equal(folder,"008_wave_format.bin",memory+4096,18)||
       !read_equal(folder,"008_normalized_format.bin",memory+3072,12))return 1;
    g_esp=128;MEM32(132)=123;MEM32(136)=4096;MEM32(140)=32;MEM32(144)=0;MEM32(148)=0;
    sub_002971D7_enter();
    if(g_esp!=128||g_eax!=3072||calls!=5||!read_equal(folder,"009_pcm_0.bin",memory+4096,32)||!absent(folder,"009_pcm_1.bin"))return 1;
    VirtualFree(memory,0,MEM_RELEASE);
    puts("Audio capture fixture: original calls, results, registers, stack and payloads preserved");
    return 0;
}

/* Optional PFB diagnostic linkage; these fixtures do not enable it. */
void probe_pfb_request(void) {}

/* Isolated fixture: no runtime service is installed. */
void punisher_pfb_service_request(void) {}

/* The fixup throttle lives in probe_graphics.c, which this fixture does not link. */
void probe_fixup_throttle(void) {}
