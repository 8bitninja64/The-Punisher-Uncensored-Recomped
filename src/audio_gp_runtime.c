/* SPDX-License-Identifier: GPL-2.0-or-later
   Opt-in integration of the actual xemu GP core with the native APU. */
#include "apu_state.h"
#include "audio_gp_runtime.h"
#include "audio_gp_transport.h"
#include "audio_gp_trace.h"
#include "audio_gp_memory.h"
#include "fpconv.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
/* POSIX: the optional JIT backend is a shared object (dlopen) and timing
 * uses CLOCK_MONOTONIC; the Windows path below is unchanged. */
#include <dlfcn.h>
#include <time.h>
typedef void *HMODULE;
typedef union { long long QuadPart; } GpTicks;
static void gp_counter(GpTicks *t){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);t->QuadPart=(long long)ts.tv_sec*1000000000LL+ts.tv_nsec;}
static void gp_frequency(GpTicks *t){t->QuadPart=1000000000LL;}
#else
typedef LARGE_INTEGER GpTicks;
static void gp_counter(GpTicks *t){QueryPerformanceCounter(t);}
static void gp_frequency(GpTicks *t){QueryPerformanceFrequency(t);}
#endif

typedef struct GpRuntime {
    PunisherGp *gp;
    const PunisherGpApi *api;
    HMODULE module;
    uint64_t frames,idle_frames,reads,writes,ticks;
    GpTicks frequency;
    FILE *trace;
    uint64_t trace_bytes;
    unsigned trace_frames;
} GpRuntime;
extern size_t g_xbox_total_ram,g_xbox_map_size;
static void fatal_gp(const char *operation,unsigned fault,uint32_t offset) {
    fprintf(stderr,"[PUNISHER-GP] %s failed: fault=%u offset=%08X; no synthetic acknowledgement\n",operation,fault,offset);
    fflush(stderr);abort();
}
static void trace_record(GpRuntime *state,uint32_t kind,uint32_t a,uint32_t b,const void *data,size_t bytes){
    if(!state->trace)return;
    if(bytes>0x100000||state->trace_bytes+sizeof(GpTraceRecord)+bytes>256u*1024*1024){
        fprintf(stderr,"[GP-TRACE] byte limit reached; incomplete diagnostic\n");
        fclose(state->trace);state->trace=NULL;return;
    }
    GpTraceRecord record={kind,a,b,(uint32_t)bytes};
    if(fwrite(&record,sizeof(record),1,state->trace)!=1||(bytes&&fwrite(data,1,bytes,state->trace)!=bytes))
        fatal_gp("trace write",0,0);
    state->trace_bytes+=sizeof(record)+bytes;
}
static void trace_finish(GpRuntime *state,unsigned complete){
    if(!state->trace)return;
    trace_record(state,GP_TRACE_END,state->trace_frames,complete,NULL,0);
    if(state->trace){if(fclose(state->trace))fatal_gp("trace close",0,0);state->trace=NULL;}
    fprintf(stderr,"[GP-TRACE] closed: frames=%u bytes=%llu complete=%u\n",state->trace_frames,(unsigned long long)state->trace_bytes,complete);
}
static int physical(void *opaque,uint32_t address,void *buffer,size_t count,int write) {
    MCPXAPUState *d=opaque;GpRuntime *state=d->project_gp_state;
    if(!d->ram_ptr||!punisher_gp_physical_copy(address,buffer,count,write))return 0;
    if(write)++state->writes;else ++state->reads;
    trace_record(state,write?GP_TRACE_BUS_WRITE:GP_TRACE_BUS_READ,address,1,buffer,count);
    return 1;
}
static uint32_t reg_read(void *opaque,uint32_t address) {
    MCPXAPUState *d=opaque;uint32_t value=qatomic_read(&d->regs[address]);
    trace_record(d->project_gp_state,GP_TRACE_REG_READ,address,value,NULL,0);return value;
}
static void reg_write(void *opaque,uint32_t address,uint32_t value) {
    MCPXAPUState *d=opaque;qatomic_set(&d->regs[address],value);
    trace_record(d->project_gp_state,GP_TRACE_REG_WRITE,address,value,NULL,0);
}
int punisher_apu_gp_enabled(const MCPXAPUState *d) {return d&&d->project_gp_state!=NULL;}
void punisher_apu_gp_init(MCPXAPUState *d) {
    const char *setting=getenv("PUNISHER_GP_DSP");
    d->project_gp_state=NULL;
    if(!setting||strcmp(setting,"1"))return;
    GpRuntime *state=calloc(1,sizeof(*state));if(!state)fatal_gp("allocation",0,0);
    d->project_gp_state=state;
    const char *trace_path=getenv("PUNISHER_GP_TRACE");
    if(trace_path&&*trace_path){
        state->trace=fopen(trace_path,"wb");if(!state->trace)fatal_gp("trace open",0,0);
        setvbuf(state->trace,NULL,_IOFBF,1024*1024);
        uint32_t header[4]={GP_TRACE_MAGIC,GP_TRACE_VERSION,sizeof(GpTraceRecord),3000};
        if(fwrite(header,sizeof(header),1,state->trace)!=1)fatal_gp("trace header",0,0);
        state->trace_bytes=sizeof(header);
    }
    gp_frequency(&state->frequency);
    state->api=punisher_gp_get_api();
#ifndef _WIN32
    const char *library=getenv("PUNISHER_GP_DLL");
    if(library&&*library){
        state->module=dlopen(library,RTLD_NOW|RTLD_LOCAL);
        if(!state->module){fprintf(stderr,"[PUNISHER-GP] %s\n",dlerror());fatal_gp("shared object load",0,0);}
        typedef const PunisherGpApi *(*GetApi)(void);
        GetApi get=(GetApi)dlsym(state->module,"punisher_gp_get_api");
        if(!get)fatal_gp("shared object entry",0,0);
        state->api=get();
    }
#else
    wchar_t path[4096],absolute[4096];DWORD length=GetEnvironmentVariableW(L"PUNISHER_GP_DLL",path,4096);
    if(length){
        if(length>=4096)fatal_gp("DLL path length",0,length);
        length=GetFullPathNameW(path,4096,absolute,NULL);
        if(!length||length>=4096)fatal_gp("DLL absolute path",0,GetLastError());
        state->module=LoadLibraryExW(absolute,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if(!state->module)fatal_gp("DLL load",0,GetLastError());
        typedef const PunisherGpApi *(*GetApi)(void);
        GetApi get=(GetApi)GetProcAddress(state->module,"punisher_gp_get_api");
        if(!get)fatal_gp("DLL entry",0,GetLastError());
        state->api=get();
    }
#endif
    const PunisherGpApi *api=state->api;
    if(!api||api->version!=1||api->size!=sizeof(*api)||!api->name||!api->create||!api->destroy||!api->read||!api->write||!api->frame||!api->fault||!api->cycles)
        fatal_gp("backend API",0,0);
    state->gp=api->create((PunisherGpBus){d,physical,reg_read,reg_write});
    if(!state->gp)fatal_gp("core creation",0,0);
    d->gp.realtime=true;
    fprintf(stderr,"[PUNISHER-GP] actual %s DSP enabled; synthetic doorbell ack disabled; EP remains bypassed\n",api->name);
}
void punisher_apu_gp_finalize(MCPXAPUState *d) {
    GpRuntime *state=d->project_gp_state;if(!state)return;
    trace_finish(state,0);
    fprintf(stderr,"[PUNISHER-GP] frames=%llu idle=%llu bus_reads=%llu bus_writes=%llu execution_ms=%.3f\n",
        (unsigned long long)state->frames,(unsigned long long)state->idle_frames,
        (unsigned long long)state->reads,(unsigned long long)state->writes,
        state->ticks*1000.0/state->frequency.QuadPart);
    state->api->destroy(state->gp);
#ifndef _WIN32
    if(state->module)dlclose(state->module);
#else
    if(state->module)FreeLibrary(state->module);
#endif
   free(state);d->project_gp_state=NULL;
}
uint32_t punisher_apu_gp_read(MCPXAPUState *d,uint32_t offset,unsigned size) {
    uint32_t value=0;qemu_mutex_lock(&d->lock);GpRuntime *state=d->project_gp_state;
    if(state)trace_record(state,GP_TRACE_READ,offset,size,NULL,0);
    if(size!=4||!state||!state->api->read(state->gp,offset,&value))fatal_gp("MMIO read",state?state->api->fault(state->gp):0,offset);
    trace_record(state,GP_TRACE_READ_RESULT,offset,value,NULL,0);
    qemu_mutex_unlock(&d->lock);return value;
}
void punisher_apu_gp_write(MCPXAPUState *d,uint32_t offset,uint32_t value,unsigned size) {
    qemu_mutex_lock(&d->lock);GpRuntime *state=d->project_gp_state;
    if(state)trace_record(state,GP_TRACE_WRITE,offset,value,NULL,0);
    if(size!=4||!state||!state->api->write(state->gp,offset,value))fatal_gp("MMIO write",state?state->api->fault(state->gp):0,offset);
    if(offset==NV_PAPU_GPRST&&(value&3)==3){d->pause_requested=false;qemu_cond_signal(&d->cond);}
    qemu_mutex_unlock(&d->lock);
}
static int execute(MCPXAPUState *d,const int32_t *input,int32_t *output,int idle) {
    GpRuntime *state=d->project_gp_state;GpTicks begin,end;
    trace_record(state,GP_TRACE_FRAME,idle,2000000,input,4096);
    gp_counter(&begin);
    int result=state->api->frame(state->gp,input,output,2000000);
    gp_counter(&end);state->ticks+=(uint64_t)(end.QuadPart-begin.QuadPart);
    if(result<0)fatal_gp("DSP frame",state->api->fault(state->gp),0);
    if(state->trace)trace_record(state,GP_TRACE_FRAME_RESULT,(uint32_t)result,state->api->cycles(state->gp),output,result==1?4096:0);
    if(result==1){++state->frames;state->idle_frames+=idle;}
    if(state->trace&&result==1&&!idle&&++state->trace_frames==3000)trace_finish(state,1);
    return result;
}
void punisher_apu_gp_idle(MCPXAPUState *d) {
    if(!punisher_apu_gp_enabled(d))return;
    int32_t input[1024]={0},output[1024];execute(d,input,output,1);
}
/* PUNISHER_GP_BINS=1: level of every mix bin before and after the DSP, about
   every second, and the correlation of each left/right pair (0-1, 4-5, 6-7, 8-9). Shows which speakers the game is really feeding. */
static void log_bins(const int32_t *input,const int32_t *output,int result) {
    static int enabled=-1;static unsigned frames;static double before[32],after[32],pair[2][5];
    if(enabled<0){const char *e=getenv("PUNISHER_GP_BINS");enabled=e&&!strcmp(e,"1");}
    if(!enabled||result!=1)return;
    for(unsigned b=0;b<32;++b)for(unsigned i=0;i<32;++i){
        double x=(int32_t)((uint32_t)input[b*32+i]<<8)/2147483648.0,y=(int32_t)((uint32_t)output[b*32+i]<<8)/2147483648.0;
        before[b]+=x*x;after[b]+=y*y;
    }
    for(unsigned k=0;k<2;++k){const int32_t *v=k?output:input;for(unsigned p=0;p<5;++p)for(unsigned i=0;i<32;++i)
        pair[k][p]+=(int32_t)((uint32_t)v[p*64+i]<<8)/2147483648.0*((int32_t)((uint32_t)v[p*64+32+i]<<8)/2147483648.0);}
    if(++frames<1500)return;
    fprintf(stderr,"[PUNISHER-GP] bins rms x1e4, in/out:");
    for(unsigned b=0;b<32;++b)fprintf(stderr," %u:%.0f/%.0f",b,1e4*sqrt(before[b]/(frames*32.0)),1e4*sqrt(after[b]/(frames*32.0)));
    fprintf(stderr," corr in/out");
    for(unsigned p=0;p<5;++p)if(p!=1)fprintf(stderr," %u-%u:%.2f/%.2f",p*2,p*2+1,pair[0][p]/(sqrt(before[p*2]*before[p*2+1])+1e-12),pair[1][p]/(sqrt(after[p*2]*after[p*2+1])+1e-12));
    fprintf(stderr,"\n");
    memset(pair,0,sizeof(pair));frames=0;memset(before,0,sizeof(before));memset(after,0,sizeof(after));
}
int punisher_apu_gp_frame(MCPXAPUState *d,float mixbins[32][32]) {
    if(!punisher_apu_gp_enabled(d))return 0;
    int32_t input[1024],output[1024];
    trace_record(d->project_gp_state,GP_TRACE_FLOAT_INPUT,0,0,mixbins,4096);
    for(unsigned b=0;b<32;++b)for(unsigned i=0;i<32;++i)input[b*32+i]=(int32_t)float_to_24b(mixbins[b][i]);
    int result=execute(d,input,output,0);
    log_bins(input,output,result);
    int offset=(d->ep_frame_div%8)*32;
    if(d->monitor.point!=MCPX_APU_DEBUG_MON_VP)for(unsigned i=0;i<32;++i){
        /* GP monitoring follows xemu: the processed front pair, not a second
           sum of all bins (which would duplicate intermediate effect inputs). */
        d->monitor.frame_buf[offset+i][0]=result==1?(int16_t)((uint32_t)output[i]>>8):0;
        d->monitor.frame_buf[offset+i][1]=result==1?(int16_t)((uint32_t)output[32+i]>>8):0;
        /* Bins 2-5: centre, LFE, back left, back right. */
        for(unsigned c=0;c<4;++c)d->monitor.surround_buf[offset+i][c]=result==1?(int16_t)((uint32_t)output[(2+c)*32+i]>>8):0;
    }
    GpRuntime *state=d->project_gp_state;
    g_dbg.gp.cycles=state->api->cycles(state->gp);g_dbg.ep.cycles=0;return 1;
}
