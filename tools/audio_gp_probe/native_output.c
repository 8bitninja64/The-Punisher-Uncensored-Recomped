/* Replay a private graph through the real native adapter and monitor.
   Only the physical speaker device is replaced with a recording sink. */
#include "apu_state.h"
#include "apu.h"
#include "apu_xaudio2.h"
#include "audio_gp_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *recomp_lookup(unsigned long address){(void)address;abort();}
void *recomp_lookup_manual(unsigned long address){(void)address;abort();}
extern size_t g_xbox_total_ram,g_xbox_map_size;
extern volatile int g_audio_muted;
static FILE *sink;
static uint64_t samples,submits;
static unsigned errors;
int xa2_init(void){return 1;}
void xa2_shutdown(void){}
int xa2_is_active(void){return 1;}
int xa2_channels(void){return 2;}
int xa2_get_buffer_size(void){return 512;}
int xa2_get_buffer_count(void){return 4;}
unsigned xa2_underruns(void){return 0;}
uint64_t xa2_samples_played(void){return samples;}
int xa2_queued_samples(void){return 0;}
void xa2_expect_drain(void){}
int xa2_submit_samples(const int16_t *pcm,int count){
    if(count!=256||fwrite(pcm,4,(size_t)count,sink)!=(size_t)count){++errors;return 0;}
    samples+=count;++submits;return 1;
}
static void need(int ok,const char *message){if(!ok){fprintf(stderr,"%s\n",message);exit(2);}}
static void put(uint8_t *p,uint32_t value){memcpy(p,&value,4);}
static size_t load(const char *path,uint8_t *dest,size_t maximum){
    FILE *f=fopen(path,"rb");need(f!=NULL,"Cannot open private input");
    size_t count=fread(dest,1,maximum,f);need(!ferror(f)&&fgetc(f)==EOF,"Input exceeds limit");fclose(f);return count;
}
int main(int argc,char **argv){
    need(argc>=5,"Usage: native_output BOOTSTRAP PREPARED_IMAGE OUTPUT_PCM FRAMES [--noise] [--mute] [--clear-before-submit]");
    unsigned frames=(unsigned)strtoul(argv[4],NULL,10);int noise=0,clear=0;
    need(frames>=64&&frames<=100000&&frames%8==0,"Frame count must contain complete eight-frame periods");
    for(int i=5;i<argc;++i){
        if(!strcmp(argv[i],"--noise"))noise=1;
        else if(!strcmp(argv[i],"--mute"))g_audio_muted=1;
        else if(!strcmp(argv[i],"--clear-before-submit"))clear=1;
        else need(0,"Unknown option");
    }
    MCPXAPUState *d=calloc(1,sizeof(*d));uint8_t *ram=calloc(1,0x800000);
    need(d&&ram,"Allocation failed");g_apu_ram_ptr=ram;d->ram_ptr=ram;
    g_xbox_total_ram=g_xbox_map_size=0x800000;
    qemu_mutex_init(&d->lock);qemu_cond_init(&d->cond);
    mcpx_apu_dsp_init(d);need(punisher_apu_gp_enabled(d),"Actual GP must be enabled");
    mcpx_apu_mmio_write(d,NV_PAPU_GPSADDR,0x1000,4);
    mcpx_apu_mmio_write(d,NV_PAPU_GPSMAXSGE,511,4);
    for(unsigned i=0;i<512;++i)put(ram+0x1000+i*8,0x10000+i*0x1000);
    mcpx_apu_mmio_write(d,NV_PAPU_GPFADDR,0x3000,4);
    mcpx_apu_mmio_write(d,NV_PAPU_GPFMAXSGE,1,4);
    put(ram+0x3000,0x400000);put(ram+0x3008,0x401000);
    mcpx_apu_mmio_write(d,NV_PAPU_GPOFBASE0,0,4);
    mcpx_apu_mmio_write(d,NV_PAPU_GPOFEND0,0x2000,4);
    mcpx_apu_mmio_write(d,NV_PAPU_GPOFCUR0,0,4);
    need(load(argv[1],ram+0x10000,0x800)==0x5cc,"Unexpected bootstrap size");
    mcpx_apu_mmio_write(d,0x3fffc,1,4);mcpx_apu_mmio_write(d,0x3ff10,1,4);
    mcpx_apu_mmio_write(d,0x3ff14,0xff,4);mcpx_apu_mmio_write(d,0x3fffc,3,4);
    qemu_mutex_lock(&d->lock);punisher_apu_gp_idle(d);qemu_mutex_unlock(&d->lock);
    uint8_t image[65536];size_t bytes=load(argv[2],image,sizeof(image));need(bytes>=0x818,"Short image");
    memcpy(ram+0x10800,image+0x800,bytes-0x800);put(ram+0x10810,3);
    sink=fopen(argv[3],"wb");need(sink!=NULL,"Cannot create PCM sink");
    d->monitor.point=MCPX_APU_DEBUG_MON_GP_OR_EP;
    uint32_t seed=0x71246813;
    for(unsigned frame=0;frame<frames;++frame){
        float bins[32][32]={{0}};if(frame==2)bins[10][0]=0.5f;
        if(noise&&frame>=2)for(unsigned b=0;b<=10;++b)for(unsigned i=0;i<32;++i){
            seed=seed*1664525u+1013904223u;bins[b][i]=((int32_t)(seed>>9)-0x400000)/8388608.0f;
        }
        d->ep_frame_div=frame;uint64_t before=submits;
        qemu_mutex_lock(&d->lock);mcpx_apu_dsp_frame(d,bins);qemu_mutex_unlock(&d->lock);
        if(clear)memset(d->monitor.frame_buf,0,sizeof(d->monitor.frame_buf));
        mcpx_apu_monitor_frame(d);
        if(submits-before!=((frame%8)==7))++errors;
    }
    need(fclose(sink)==0,"Cannot finish PCM sink");sink=NULL;
    uint32_t doorbell;memcpy(&doorbell,ram+0x10810,4);if(doorbell||samples!=(uint64_t)frames*32)++errors;
    printf("{\"frames\":%u,\"samples\":%llu,\"submits\":%llu,\"errors\":%u,\"doorbell\":%u}\n",
        frames,(unsigned long long)samples,(unsigned long long)submits,errors,doorbell);
    mcpx_apu_dsp_finalize(d);qemu_cond_destroy(&d->cond);qemu_mutex_destroy(&d->lock);free(d);free(ram);
    return errors?1:0;
}
