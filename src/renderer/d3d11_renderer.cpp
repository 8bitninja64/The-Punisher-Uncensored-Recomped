#include <regex>
static unsigned long long program_batch_appends=0,program_batch_flushes=0;
static bool indexed_fixed_enabled=false;
static unsigned long long indexed_fixed_flushes=0,indexed_fixed_state_bytes=0;
static unsigned long long indexed_fixed_appends=0;
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <condition_variable>
#include <thread>
#include <d3d11_4.h>
#include <atomic>
#include <deque>
#include <cstddef>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <unordered_set>
#ifndef _WIN32
#include <SDL.h>
#include <SDL_vulkan.h>
#include "display_aspect.h"
// The F1 menu's hooks for the Linux window presenter (platform/linux).
extern "C" void (*punisher_gpu_overlay_init)(void *window,void *device,void *context);
extern "C" int (*punisher_gpu_overlay_draw)(void *render_target,uint32_t width,uint32_t height);
extern "C" int punisher_renderer_window_present(SDL_Window *window,const void *pixels,uint32_t bpp,uint32_t width,uint32_t height,int vsync);
#endif
extern "C" {
#include "nv2a_backend.h"
ptrdiff_t xbox_GetMemoryOffset(void);
void xbox_FramebufferWindowSet(uint32_t,uint32_t);
void xbox_FramebufferWindowSetAA(uint32_t);
void xbox_FramebufferWindowPresent(uint32_t,uint32_t);
// Used only by the render worker. Renderer fixtures link without the
// framework's window and hook registrations: no-op defaults for them.
void render_worker_absent_window2(uint32_t,uint32_t){}
void render_worker_absent_window1(uint32_t){}
void render_worker_absent_present(void (*)(uint32_t,uint32_t,uint32_t,int)){}
void render_worker_absent_report(void (*)(uint32_t,uint64_t,int)){}
void nv2a_backend_set_gpu_fog(int);
void gpu_fog_absent(int){}
// Fixtures define only nv2a_backend_decode_texture: the detached decode falls back to it.
int decode_texture_detached_absent(const Nv2aTexture *t,uint32_t *out){return nv2a_backend_decode_texture(t,out);}
#ifndef _MSC_VER
// Linux (GCC): the same no-op fallbacks as the /alternatename lines below, as
// weak definitions the framework's real ones replace.
__attribute__((weak)) void nv2a_backend_set_gpu_fog(int on){gpu_fog_absent(on);}
__attribute__((weak)) int nv2a_backend_decode_texture_detached(const Nv2aTexture *t,uint32_t *out){return decode_texture_detached_absent(t,out);}
__attribute__((weak)) void xbox_FramebufferWindowSet(uint32_t a,uint32_t b){render_worker_absent_window2(a,b);}
__attribute__((weak)) void xbox_FramebufferWindowPresent(uint32_t a,uint32_t b){render_worker_absent_window2(a,b);}
__attribute__((weak)) void xbox_FramebufferWindowSetAA(uint32_t a){render_worker_absent_window1(a);}
__attribute__((weak)) void nv2a_backend_register_deferred_present(void (*f)(uint32_t,uint32_t,uint32_t,int)){render_worker_absent_present(f);}
__attribute__((weak)) void nv2a_backend_register_report(void (*f)(uint32_t,uint64_t,int)){render_worker_absent_report(f);}
#endif
#pragma comment(linker,"/alternatename:nv2a_backend_set_gpu_fog=gpu_fog_absent")
#pragma comment(linker,"/alternatename:nv2a_backend_decode_texture_detached=decode_texture_detached_absent")
#pragma comment(linker,"/alternatename:xbox_FramebufferWindowSet=render_worker_absent_window2")
#pragma comment(linker,"/alternatename:xbox_FramebufferWindowPresent=render_worker_absent_window2")
#pragma comment(linker,"/alternatename:xbox_FramebufferWindowSetAA=render_worker_absent_window1")
#pragma comment(linker,"/alternatename:nv2a_backend_register_deferred_present=render_worker_absent_present")
#pragma comment(linker,"/alternatename:nv2a_backend_register_report=render_worker_absent_report")
void xbox_FramebufferWindowStart(void);
void xbox_SetContiguousHostAccess(void (*observer)(void *,size_t));
void xbox_SetContiguousHostIo(void (*observer)(void *,size_t,int));
HANDLE xbox_QueryContiguousAliases(void **physical,void **tiled,size_t *bytes);
}
#include "d3d8_swizzle.h"
#include "surface_transfer.h"
#include "d3d11_renderer.h"
#include "renderer_shader.h"
#include "frame_benchmark.h"
#include "shader_cache.h"
#include "texture_pack.h"
#include "ps_spec.h"
#include "resident_program.h"
#include "resource_alias.h"
#include "geometry_cache.h"
#include "geometry_trace.h"
#include "renderdoc_capture.h"
#include "gpu_timestamps.h"
#include "render_worker.h"
using Microsoft::WRL::ComPtr;

namespace {
bool decoding_on_worker();  // the render worker's thread (defined with on_render_worker)
bool deferred_enabled=false;
// Asynchronous guest semaphore releases (PUNISHER_ASYNC_SEMAPHORE=1, requires
// deferred readback). Count of queued releases, read without the lock by the
// device poller's fast path only.
bool async_semaphores=false;
// PUNISHER_ASYNC_FENCE=1 (with async semaphores): defer the method-5 guest
// event signal behind its GPU ticket instead of draining. Signal function is
// supplied by the graphics hooks (xbox_SignalGuestEvent).
bool async_fence=false;
// PUNISHER_EARLY_RELEASE=1 (with async semaphores): publish a release or fence
// signal as soon as the renderer has consumed everything before it, instead of
// after the GPU finishes it. The GPU never reads guest memory: vertex data is
// copied at decode, textures are compared and uploaded from copies when the
// draw is processed, and render targets are protection-tracked, so CPU access
// to them still waits for the GPU (readback). An unprotected dirty target keeps
// the synchronous path, as before. Guest memory therefore reads the same; only
// the time at which the title learns of completion moves earlier.
bool early_release=false;
unsigned long long early_published=0;
// PUNISHER_GPU_PRESENT=1: hand the finished front buffer to the window as a
// GPU texture (gpu_present.h) instead of a CPU readback and copy.
bool gpu_present_handoff=false;
// PUNISHER_RENDER_SCALE=N (1-4): colour and depth targets are rendered at N
// times the guest resolution. Guest-visible results are unchanged in kind:
// CPU-visible pixels are the NxN box average, occlusion counts are divided by
// N*N, and CPU-written target content is upscaled point-sampled.
// At 32:9 the frame is rendered twice as wide again (render_scale_x): the
// guest's 640 columns cover twice the width they do at 16:9.
UINT render_scale=1,render_scale_x=1;
const char blit_shader[]=R"BLIT(
// Render-scale resampling (PUNISHER_RENDER_SCALE). Full-target passes.
Texture2DArray<float4> blit_source : register(t0);
SamplerState blit_point : register(s0);
cbuffer BlitConstants : register(b0) { int4 blit_params; }; // x, y: scale
struct BlitOut { float4 position : SV_Position; float2 uv : TEXCOORD0; };
BlitOut blit_vs(uint id : SV_VertexID) {
    float2 p = float2((id << 1) & 2, id & 2);
    BlitOut o; o.position = float4(p * float2(2, -2) + float2(-1, 1), 0, 1); o.uv = p; return o;
}
// Upscale a CPU-uploaded native image: each native texel covers scale^2 pixels.
float4 blit_up(BlitOut i) : SV_Target { return blit_source.SampleLevel(blit_point, float3(i.uv, 0), 0); }
// Downscale to native for CPU visibility: the average of the scale x scale block.
float4 blit_down(BlitOut i) : SV_Target {
    int2 s = blit_params.xy; int2 base = int2(i.position.xy) * s; float4 sum = 0;
    for (int y = 0; y < s.y; ++y) for (int x = 0; x < s.x; ++x) sum += blit_source.Load(int4(base + int2(x, y), 0, 0));
    return sum / float(s.x * s.y);
}
)BLIT";
int (*guest_event_signal)(uint32_t)=nullptr;
std::atomic<size_t> pending_release_count{0};
// The oldest pending release's ticket (0: none), for the fence publisher.
std::atomic<uint64_t> pending_front_ticket{0};
// Diagnostics for the release publisher: when the front release was taken,
// and the longest GPU wait and renderer-lock wait it saw (ms).
std::atomic<uint64_t> pending_front_taken{0},publisher_max_gpu_ms{0},publisher_max_lock_ms{0};
std::atomic<uint64_t> idle_calls{0},idle_pending{0};
std::vector<resource_alias::Range> host_exclusions;
std::array<uint32_t,0x4000> host_io_pages{};
std::recursive_mutex renderer_mutex;
// PUNISHER_LOCK_AUDIT=1 (diagnostic): log every outermost renderer-lock hold of
// 50 ms or more with the function that took it. The release publisher can only
// publish while nobody holds this lock.
const bool lock_audit=std::getenv("PUNISHER_LOCK_AUDIT")&&std::getenv("PUNISHER_LOCK_AUDIT")[0]=='1';
thread_local unsigned lock_depth=0;
struct RendererLock {std::unique_lock<std::recursive_mutex> lock;const char *site;ULONGLONG begin=0;
    RendererLock(const char *where=__builtin_FUNCTION()):lock(renderer_mutex,std::defer_lock),site(where){
        if(deferred_enabled)lock.lock();
        if(lock_audit&&lock_depth++==0)begin=GetTickCount64();}
    ~RendererLock(){if(lock_audit&&--lock_depth==0){ULONGLONG held=GetTickCount64()-begin;
        if(held>=50)std::fprintf(stderr,"[LOCK AUDIT] %s held %llu ms\n",site,(unsigned long long)held);}}};
LONG CALLBACK deferred_fault(EXCEPTION_POINTERS *);
FrameBenchmark frame_benchmark;
unsigned long long benchmark_texture_bytes=0,benchmark_readback_bytes=0;
[[noreturn]] void stop(const char *reason,HRESULT hr=E_FAIL) {
    std::fprintf(stderr,"[D3D11 STOP] %s (0x%08X)\n",reason,(unsigned)hr);
    std::fflush(stderr); std::exit(94);
}
void checked(HRESULT hr,const char *reason) { if(FAILED(hr))stop(reason,hr); }
uint8_t *guest(uint32_t va) { return reinterpret_cast<uint8_t *>(xbox_GetMemoryOffset())+va; }
void unpack(uint32_t c,float *v) {
    v[0]=float((c>>16)&255)/255;v[1]=float((c>>8)&255)/255;
    v[2]=float(c&255)/255;v[3]=float(c>>24)/255;
}
struct Timer {
    double &milliseconds;bool enabled;std::chrono::steady_clock::time_point start;
    Timer(double &value,bool on):milliseconds(value),enabled(on){if(on)start=std::chrono::steady_clock::now();}
    ~Timer(){if(enabled)milliseconds+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();}
};
struct PhaseTimer {
    bool enabled;std::chrono::steady_clock::time_point previous;
    explicit PhaseTimer(bool on):enabled(on){if(enabled)previous=std::chrono::steady_clock::now();}
    void lap(double &milliseconds){if(enabled){auto now=std::chrono::steady_clock::now();
        milliseconds+=std::chrono::duration<double,std::milli>(now-previous).count();previous=now;}}
};
struct alignas(16) Constants {
    float viewport[4]; uint32_t control[4],stages[8][4];
    float factor0[8][4],factor1[8][4],final0[4],final1[4],texture_scale[4][4];
    uint32_t texture_flags[4];float fog_color[4];uint32_t tests[4],misc[4];float clear_color[4];
    float bump_matrix[4][4];
};
static_assert(sizeof(Constants)==656,"HLSL constant layout");
static_assert(sizeof(Nv2aVertex)==128,"Vertex input layout");
struct Target {
    Nv2aSurface surface{};UINT width=0,height=0;DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
    ComPtr<ID3D11Texture2D> texture,staging;
    // Render scale only: native-size copy for uploads and downsampled reads.
    ComPtr<ID3D11Texture2D> native;ComPtr<ID3D11ShaderResourceView> native_srv;ComPtr<ID3D11RenderTargetView> native_rtv;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11ShaderResourceView> srv;
    std::vector<uint8_t> snapshot;
    bool dirty=false, host_validated=false;
    bool tracked=false,blocked=false,tracking_disabled=false;
    uint64_t observed_write_generation=0;
    UINT dirty_left=0,dirty_top=0,dirty_right=0,dirty_bottom=0;
};
struct Depth {
    UINT width=0,height=0;ComPtr<ID3D11Texture2D> texture;ComPtr<ID3D11DepthStencilView> view;
};
struct SampledTexture {
    ComPtr<ID3D11Texture2D> texture;ComPtr<ID3D11ShaderResourceView> view;
    std::vector<uint8_t> raw,palette;
    uint64_t validated_epoch=0;
    // Shape of the D3D texture: the guest's, or a texture pack replacement's.
    UINT width=0,height=0,faces=0,mips=0;DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
    // Changes less than half a second apart in a row: dynamic contents (movie frames).
    std::chrono::steady_clock::time_point last_change{};UINT streak=0;
};
struct DrawState {
    Nv2aSurface surface{};Nv2aRenderState state{};Nv2aCombiner combiner{};
    Nv2aTexture textures[4]{};uint32_t use_rc=0,textured=0,clip_plane=0,fog=0;
};

class Renderer {
    RenderDocCapture capture;
    ComPtr<ID3D11Query> completion;
    struct QueuedCompletion {ComPtr<ID3D11Query> query;uint64_t ticket=0,work=0;};
    std::array<QueuedCompletion,64> completion_queue;
    size_t completion_head=0,completion_count=0;
    uint64_t next_ticket=0,completed_ticket=0,queued_waits=0;
    double queued_wait_ms=0;
    uint64_t submitted_work=0,completed_work=0,completion_waits=0,completion_reused=0;
    uint64_t texture_contiguous_bytes=0,texture_other_bytes=0;
    double completion_wait_ms=0;
    bool completion_reference=std::getenv("PUNISHER_COMPLETION_REFERENCE")!=nullptr;
    // PUNISHER_PRESENT_LAG=1 (opt-in): a present sync with no unprotected
    // dirty target queues a completion ticket and waits only for the previous
    // present's ticket, so one frame of GPU work overlaps the next frame's
    // walk. Releases still publish strictly in ticket order (publisher thread
    // and later polls); protected targets are read back on CPU access.
    bool present_lag=std::getenv("PUNISHER_PRESENT_LAG")&&!std::strcmp(std::getenv("PUNISHER_PRESENT_LAG"),"1");
    uint64_t present_lag_ticket=0,present_lag_syncs=0,present_lag_fallbacks=0;
    // A guest semaphore release taken as a completion ticket. Written to guest
    // memory strictly in order, only after that ticket's real GPU event.
    // signal=true: va is a guest event to signal (deferred fence interrupt).
    // reports: GET_REPORTs issued before this release; it is published only
    // after the submit thread has written all of them (PUNISHER_ASYNC_REPORT).
    struct PendingRelease {uint64_t ticket=0;uint32_t va=0,value=0;ULONGLONG taken=0;bool signal=false;uint64_t reports=0;};
    std::deque<PendingRelease> pending_releases;
    // Asynchronous GET_REPORT (PUNISHER_ASYNC_REPORT=1). The walk queues each
    // report and CLEAR_REPORT_VALUE on the submit thread, which owns the
    // occlusion queries; it writes the 16-byte report (stamp, pixel count,
    // 0 for done) once the report's queries have completed, as the console's
    // GPU writes it when it reaches the method. The title polls the done word.
    struct ReportJob {std::vector<ComPtr<ID3D11Query>> queries;size_t next=0;uint64_t partial=0,stamp=0;uint32_t at=0;bool clear=false;};
    std::deque<ReportJob> report_jobs;uint64_t report_total=0;   // submit thread only
    uint64_t reports_issued=0,async_report_count=0,async_report_waits=0;  // walk thread, renderer lock
    std::atomic<uint64_t> reports_written{0},pending_front_reports{0};
public:
    bool async_report_ok() const {return submit_threaded&&async_semaphores&&!early_release;}
    void report_async(uint32_t at,uint64_t stamp,int clear) {
        flush();
        if(!clear)++reports_issued;
        ++async_report_count;
        submit([this,at,stamp,clear]{
            ReportJob job;job.queries.swap(occlusion);job.at=at;job.stamp=stamp;job.clear=clear!=0;
            report_jobs.push_back(std::move(job));context->Flush();poll_reports();});
    }
private:
    // Submit thread: oldest first; a report waits for every earlier one.
    void poll_reports() {
        bool wrote=false;
        while(!report_jobs.empty()) {
            ReportJob &job=report_jobs.front();
            if(job.clear){report_total=0;report_jobs.pop_front();continue;}
            for(;job.next<job.queries.size();++job.next) {
                UINT64 count=0;HRESULT hr=context->GetData(job.queries[job.next].Get(),&count,sizeof count,D3D11_ASYNC_GETDATA_DONOTFLUSH);
                if(hr==S_FALSE)break;
                checked(hr,"occlusion result");job.partial+=count;
            }
            if(job.next<job.queries.size())break;
            report_total+=job.partial;
            uint32_t pixels=uint32_t(report_total/(uint64_t(render_scale_x)*render_scale));uint8_t *mem=guest(job.at);
            std::memcpy(mem,&job.stamp,8);std::memcpy(mem+8,&pixels,4);
            std::atomic_thread_fence(std::memory_order_release);
            *reinterpret_cast<volatile uint32_t *>(mem+12)=0;
            reports_written.fetch_add(1,std::memory_order_release);
            report_jobs.pop_front();wrote=true;
        }
        if(wrote)wake_publisher();
    }
    void wait_reports(uint64_t through) {
        if(reports_written.load(std::memory_order_acquire)>=through)return;
        ++async_report_waits;ULONGLONG begin=GetTickCount64();
        while(reports_written.load(std::memory_order_acquire)<through){
            if(GetTickCount64()-begin>10000)stop("GPU report timeout");
            SwitchToThread();}
    }
    // Diagnostic: which path published the slowest entry (100s digit: 1 idle,
    // 2 submit, 3 take/defer; 10s: waited; units: drain reason).
    unsigned publish_source=0;
    struct {uint64_t max_source=0,max_signal=0,taken=0,signals=0,signals_published=0,signal_failed=0,fallback=0,published=0,max_pending=0,drain_method=0,drain_sync=0,drain_fallback=0,drain_shutdown=0,drain_waited=0;
        ULONGLONG max_delay_ms=0;double drain_wait_ms=0;} release_counts;
    ULONGLONG release_report=GetTickCount64();
    uint8_t *private_memory=nullptr,*physical_alias=nullptr,*tiled_alias=nullptr;
    size_t alias_bytes=0;
    std::array<bool,0x4000> owned_pages{};
    // Render worker: pages of colour targets that are protected (NOACCESS) right
    // now, read without the lock by the walk thread (render_worker gate).
    std::array<uint8_t,0x4000> blocked_pages{};
    // Bumped whenever a page's protection changes (blocked_pages or a texture
    // guard removed): the walk thread's gate results are cached against them.
public:
    std::atomic<uint64_t> protection_generation{1};
private:
    // bit 0: readonly; bit 1: permanently excluded; bit 2: once readonly.
    std::array<uint8_t,0x4000> texture_pages{};
    uint64_t texture_epoch=1,texture_skipped_bytes=0,texture_write_faults=0;
    bool guard_cache=!(std::getenv("PUNISHER_GUARD_CACHE")&&!std::strcmp(std::getenv("PUNISHER_GUARD_CACHE"),"0"));
    uint64_t guard_cache_hits=0;
    bool io_epoch_precise=!(std::getenv("PUNISHER_IO_EPOCH_PRECISE")&&!std::strcmp(std::getenv("PUNISHER_IO_EPOCH_PRECISE"),"0")); // default since io_epoch_01 AB/BA
    uint64_t texture_rejected_bytes[4]={}; // unknown, host, target, protection
    uint64_t texture_io_rejected_bytes=0;
    bool texture_tracking=deferred_enabled&&std::getenv("PUNISHER_TEXTURE_WRITE_TRACKING");
    uint64_t deferred_completions=0,access_readbacks=0,access_reads=0,access_writes=0,rearms=0;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    GpuTimestamps gpu_timestamps;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11Buffer> constants,vertices;
    ComPtr<ID3D11Buffer> program_constants,program_state,program_vertices,program_indices;
    bool constant_cache=std::getenv("PUNISHER_CONSTANT_UPLOAD_CACHE")!=nullptr;
    std::array<uint8_t,sizeof(Constants)> constant_snapshot{};
    std::array<uint8_t,3072> program_constant_snapshot{};
    std::array<uint8_t,48> program_state_snapshot{};
    bool constant_valid=false,program_constant_valid=false,program_state_valid=false;
    uint64_t constant_uploads=0,constant_reuses=0,constant_bytes=0;
    bool upload_ring=std::getenv("PUNISHER_VERTEX_UPLOAD_RING")!=nullptr;
    bool sized_uploads=std::getenv("PUNISHER_SIZED_UPLOADS")!=nullptr;
    bool unbound_upload=sized_uploads||std::getenv("PUNISHER_UNBOUND_UPLOAD")!=nullptr;
    struct UploadBuffer {ComPtr<ID3D11Buffer> buffer;UINT used=0;};
    std::map<UINT,UploadBuffer> ordinary_uploads;
    UINT vertex_used=0,program_vertex_used=0,program_index_used=0;
    uint64_t upload_discards=0,upload_appends=0,upload_bytes=0;
    bool geometry_cache_enabled=std::getenv("PUNISHER_GEOMETRY_CACHE")!=nullptr;
    GeometryCache geometry_cache;
    GeometryTrace geometry_trace;
    ComPtr<ID3D11GeometryShader> program_geometry;
    bool compact_inputs=std::getenv("PUNISHER_COMPACT_INPUTS")!=nullptr;
    bool packed_inputs=compact_inputs||std::getenv("PUNISHER_PACKED_INPUTS")!=nullptr;
    struct Program {ComPtr<ID3D11VertexShader> shader;ComPtr<ID3D11InputLayout> layout;bool attempted=false,indexed_program=false,raw_program=false;
        uint16_t input_mask=0xffff;UINT input_stride=256;std::array<uint8_t,16> attributes{};UINT attribute_count=16;};
    ShaderCache shader_cache;
    // HD texture packs and texture dumps (src/renderer/texture_pack.h, docs/TEXTURE_PACKS.md).
    struct TexturePack:texture_pack::Pack{TexturePack(){open_from_environment();}} texture_pack;
    PsSpecializer ps_spec;
    std::map<std::string,Program> programs;
    // PUNISHER_DECODE_FAST=1 (PUNISHER_DECODE_VERIFY=1 also checks): the
    // previous draw's program, and indices appended without per-element growth.
    const bool decode_verify=std::getenv("PUNISHER_DECODE_VERIFY")&&std::getenv("PUNISHER_DECODE_VERIFY")[0]=='1';
    const bool decode_fast=decode_verify||(std::getenv("PUNISHER_DECODE_FAST")&&(std::getenv("PUNISHER_DECODE_FAST")[0]>='1'&&std::getenv("PUNISHER_DECODE_FAST")[0]<='2'));
    Program *last_program=nullptr;std::string last_program_key;bool last_program_raw=false;
    void append_indices(uint32_t base,const uint32_t *indices,unsigned count){
        if(!decode_fast){for(unsigned i=0;i<count;++i)owned_indices.push_back(base+(indices?indices[i]:i));return;}
        size_t at=owned_indices.size();owned_indices.resize(at+count);uint32_t *out=owned_indices.data()+at;
        if(indices)for(unsigned i=0;i<count;++i)out[i]=base+indices[i];
        else for(unsigned i=0;i<count;++i)out[i]=base+i;
    }
    Program fixed_program,indexed_fixed_program;
    bool program_batch_enabled=std::getenv("PUNISHER_PROGRAM_BATCH")!=nullptr;
    unsigned program_batch_limit=4;
    std::vector<float> program_states;
    ComPtr<ID3D11Buffer> program_state_table;

    std::vector<float> indexed_states;
    ComPtr<ID3D11Buffer> indexed_state_buffer;
    Program *active_program=nullptr;
    const Nv2aProgramBatch *active_raw=nullptr; // points only to owned queued inputs
    Nv2aProgramBatch owned_raw{};
    float owned_constants[192][4]{};
    std::vector<float> owned_inputs;
    std::vector<uint32_t> owned_indices;
    uint64_t resident_draws=0,resident_vertices=0,fixed_draws=0,fixed_vertices=0;
    uint64_t resident_compact_draws=0,resident_input_bytes=0,resident_full_input_bytes=0;
    ULONGLONG resident_report=GetTickCount64();
    std::map<uint32_t,Target> targets;
    std::map<uint32_t,Depth> depths;
    std::map<std::string,SampledTexture> textures;
    std::map<std::string,ComPtr<ID3D11SamplerState>> samplers;
    struct TextureLookup {
        Nv2aTexture descriptor{};
        SampledTexture *sampled=nullptr;
        ID3D11SamplerState *sampler=nullptr;
        bool valid=false;
    } texture_lookups[4];
    std::map<std::string,ComPtr<ID3D11BlendState>> blends;
    std::map<std::string,ComPtr<ID3D11DepthStencilState>> depth_states;
    std::map<std::string,ComPtr<ID3D11RasterizerState>> raster_states;
    std::vector<ComPtr<ID3D11Query>> occlusion;
    uint64_t zpass_total=0;
    DrawState pending{};
    std::vector<Nv2aVertex> queued;
    ID3D11ShaderResourceView *pending_views[4]{};
    ID3D11SamplerState *pending_samplers[4]{};
    Target *pending_target=nullptr;
    UINT vertex_capacity=65536;
    struct Counters {uint64_t draws=0,flushes=0,uploads=0,syncs=0,target_bytes=0,texture_bytes=0,readback_bytes=0,snapshot_bytes=0;uint64_t copy_boundaries=0,copy_skipped=0,copy_reads=0,tracked_writes=0;
        uint64_t comparisons=0,changes=0,reused=0,maps=0,readback_sync=0,readback_alias=0,readback_resize=0,present_sync=0,execution_sync=0;
        double target_ms=0,sample_ms=0,flush_ms=0,sync_ms=0,compare_ms=0,decode_ms=0,upload_ms=0,snapshot_ms=0,map_ms=0,copy_ms=0,transfer_ms=0,query_ms=0,target_compare_ms=0,target_upload_ms=0;
        uint64_t geometry_calls[3]{},geometry_bytes[3]{};
        double geometry_map_ms[3]{},geometry_copy_ms[3]{},geometry_unmap_ms[3]{};
        double flush_target_ms=0,flush_state_ms=0,flush_constants_ms=0,flush_bind_ms=0,flush_geometry_ms=0,flush_cache_ms=0,flush_draw_ms=0,flush_query_ms=0,flush_bounds_ms=0;} counts;
    ULONGLONG report_time=GetTickCount64();
    bool profile=std::getenv("RECOMP_GPU_PROFILE")!=nullptr;
    bool full_snapshot=std::getenv("PUNISHER_SNAPSHOT_FULL")!=nullptr;
    bool full_readback=std::getenv("PUNISHER_READBACK_FULL")!=nullptr;
    uint64_t write_generation=0;
    bool range_copy=std::getenv("PUNISHER_RANGE_COPY")!=nullptr;
    bool batch_readback=std::getenv("PUNISHER_BATCH_READBACK")!=nullptr;
    // Swizzled colour targets (render-to-texture) are protection-tracked with
    // the render worker, so draws into them can be queued (render worker gate).
    // Readback, upload and snapshots already use the private alias for them.
    // Swizzled (render-to-texture) targets get deferred, page-protected readback:
    // always with the render worker; alone with PUNISHER_TRACK_SWIZZLED=1. Otherwise
    // each one is read back eagerly at every present and execution sync.
    bool track_swizzled=(std::getenv("PUNISHER_RENDER_WORKER")&&!std::strcmp(std::getenv("PUNISHER_RENDER_WORKER"),"1"))||
        (std::getenv("PUNISHER_TRACK_SWIZZLED")&&!std::strcmp(std::getenv("PUNISHER_TRACK_SWIZZLED"),"1"));
    bool stage_reuse=std::getenv("PUNISHER_TEXTURE_STAGE_REUSE")!=nullptr;
    bool lookup_reference=std::getenv("PUNISHER_TEXTURE_LOOKUP_REFERENCE")!=nullptr;
    void report() {
        ULONGLONG now=GetTickCount64();
        if(resident_draws&&now-resident_report>=5000) {
            shader_cache.report();ps_spec.report();
            std::fprintf(stderr,"[D3D11 RESIDENT] draws=%llu vertices=%llu shaders=%zu\n",resident_draws,resident_vertices,programs.size());resident_report=now;
            if(program_batch_enabled&&std::getenv("PUNISHER_PROGRAM_BATCH_AUDIT"))std::fprintf(stderr,"[PROGRAM BATCH] appends=%llu flushes=%llu limit=%u\n",program_batch_appends,program_batch_flushes,program_batch_limit);
            if(std::getenv("PUNISHER_FIXED_BATCH_AUDIT")){
                std::fprintf(stderr,"[INDEXED FIXED] flushes=%llu state_bytes=%llu appends=%llu\n",indexed_fixed_flushes,indexed_fixed_state_bytes,indexed_fixed_appends);
            }
            if(fixed_draws)std::fprintf(stderr,"[D3D11 FIXED] draws=%llu vertices=%llu indexed-capable cumulative\n",fixed_draws,fixed_vertices);
            std::fprintf(stderr,"[D3D11 INPUT] compact_draws=%llu source_bytes=%llu full_bytes=%llu\n",resident_compact_draws,resident_input_bytes,resident_full_input_bytes);
        }
        if(!profile||now-report_time<5000)return;
        std::fprintf(stderr,"[D3D11 PROFILE] draws %llu flushes %llu uploads %llu syncs %llu target-check %.1f MB texture-check %.1f MB readback %.1f MB snapshot %.1f MB\n",
            counts.draws,counts.flushes,counts.uploads,counts.syncs,counts.target_bytes/1048576.0,counts.texture_bytes/1048576.0,counts.readback_bytes/1048576.0,counts.snapshot_bytes/1048576.0);
        std::fprintf(stderr,"[D3D11 TIME] target %.3f ms sample %.3f ms flush %.3f ms sync %.3f ms (nested scopes)\n",
            counts.target_ms,counts.sample_ms,counts.flush_ms,counts.sync_ms);
        std::fprintf(stderr,"[D3D11 FLUSH] target_ms=%.3f state_ms=%.3f constants_ms=%.3f bind_ms=%.3f geometry_upload_ms=%.3f cache_trace_ms=%.3f draw_ms=%.3f query_ms=%.3f bounds_ms=%.3f (CPU wall subdivisions; API calls include driver overhead)\n",
            counts.flush_target_ms,counts.flush_state_ms,counts.flush_constants_ms,counts.flush_bind_ms,counts.flush_geometry_ms,
            counts.flush_cache_ms,counts.flush_draw_ms,counts.flush_query_ms,counts.flush_bounds_ms);
        const char *upload_kind[3]={"ordinary","resident","index"};
        for(unsigned kind=0;kind<3;++kind)std::fprintf(stderr,"[D3D11 GEOMETRY TIME] kind=%s calls=%llu bytes=%llu map_ms=%.3f copy_ms=%.3f unmap_ms=%.3f\n",
            upload_kind[kind],counts.geometry_calls[kind],counts.geometry_bytes[kind],counts.geometry_map_ms[kind],counts.geometry_copy_ms[kind],counts.geometry_unmap_ms[kind]);
        std::fprintf(stderr,"[D3D11 DETAIL] compare_ms=%.3f decode_ms=%.3f upload_ms=%.3f snapshot_ms=%.3f copy_ms=%.3f map_wait_ms=%.3f transfer_ms=%.3f query_wait_ms=%.3f target_compare_ms=%.3f target_upload_ms=%.3f comparisons=%llu changes=%llu stage_reused=%llu maps=%llu sync_reads=%llu alias_reads=%llu resize_reads=%llu present_sync=%llu execution_sync=%llu (nested CPU wall scopes; Map includes driver overhead)\n",
            counts.compare_ms,counts.decode_ms,counts.upload_ms,counts.snapshot_ms,counts.copy_ms,counts.map_ms,counts.transfer_ms,counts.query_ms,counts.target_compare_ms,counts.target_upload_ms,
            counts.comparisons,counts.changes,counts.reused,counts.maps,counts.readback_sync,counts.readback_alias,counts.readback_resize,counts.present_sync,counts.execution_sync);
        std::fprintf(stderr,"[D3D11 COPY] boundaries=%llu skipped_dirty=%llu read_targets=%llu tracked_writes=%llu generation=%llu\n",
            counts.copy_boundaries,counts.copy_skipped,counts.copy_reads,counts.tracked_writes,write_generation);
        std::fprintf(stderr,"[D3D11 DEFERRED] deferred=%llu access_readbacks=%llu reads=%llu writes=%llu rearms=%llu\n",
            deferred_completions,access_readbacks,access_reads,access_writes,rearms);
        std::fprintf(stderr,"[D3D11 COMPLETION] waits=%llu reused=%llu wait_ms=%.3f submitted=%llu completed=%llu (cumulative)\n",
            completion_waits,completion_reused,completion_wait_ms,submitted_work,completed_work);
        std::fprintf(stderr,"[D3D11 TEXTURE DOMAIN] contiguous_bytes=%llu other_bytes=%llu (cumulative)\n",texture_contiguous_bytes,texture_other_bytes);
        std::fprintf(stderr,"[D3D11 TEXTURE WATCH] skipped_bytes=%llu write_faults=%llu epoch=%llu (cumulative)\n",texture_skipped_bytes,texture_write_faults,texture_epoch);
        std::fprintf(stderr,"[D3D11 VERTEX UPLOAD] discards=%llu appends=%llu bytes=%llu (cumulative)\n",upload_discards,upload_appends,upload_bytes);
        std::fprintf(stderr,"[D3D11 CONSTANT UPLOAD] uploads=%llu reused=%llu bytes=%llu (cumulative)\n",constant_uploads,constant_reuses,constant_bytes);
        if(geometry_cache_enabled){const auto &g=geometry_cache.stats;
            std::fprintf(stderr,"[D3D11 GEOMETRY CACHE] hits=%llu misses=%llu collisions=%llu evictions=%llu creations=%llu compared_bytes=%llu created_bytes=%llu resident_bytes=%llu (cumulative)\n",
                g.hits,g.misses,g.collisions,g.evictions,g.creations,g.compared_bytes,g.created_bytes,g.resident_bytes);}
        if(texture_tracking) {
            unsigned pages[4]={},active=0;
            for(auto count:host_io_pages)if(count)++active;
            for(auto flags:texture_pages){if(flags&128)++pages[0];if(flags&32)++pages[1];if(flags&16)++pages[2];if(flags&64)++pages[3];}
            std::fprintf(stderr,"[D3D11 TEXTURE IO] active_pages=%u rejected_bytes=%llu\n",active,texture_io_rejected_bytes);
            std::fprintf(stderr,"[D3D11 TEXTURE COVERAGE] excluded_pages unknown=%u host=%u target=%u protection=%u rejected_bytes=%llu,%llu,%llu,%llu (page reasons overlap; first rejected page classifies each request)\n",
                pages[0],pages[1],pages[2],pages[3],texture_rejected_bytes[0],texture_rejected_bytes[1],texture_rejected_bytes[2],texture_rejected_bytes[3]);
        }
        counts={};report_time=now;
    }
    template<class T> static std::string key(const T &value) {
        return std::string(reinterpret_cast<const char *>(&value),sizeof value);
    }
    static UINT bytes_per_texel(uint32_t f) {
        switch(f) {
        case 0:case 1:case 0xB:case 0x13:case 0x19:case 0x1F:return 1;
        case 2:case 3:case 4:case 5:case 0x10:case 0x11:case 0x1C:case 0x1D:case 0x24:case 0x25:return 2;
        default:return 4;
        }
    }
    static bool normalized(uint32_t f) {return d3d8_format_is_swizzled(f)||d3d8_format_dxt_block_bytes(f);}
    static size_t face_stride(const Nv2aTexture &t) {
        size_t total=0;UINT block=d3d8_format_dxt_block_bytes(t.color);
        if(!normalized(t.color))return (size_t(t.pitch)*t.height+127)&~size_t(127);
        for(UINT n=0;n<std::max(1u,t.levels);++n) {
            UINT w=std::max(1u,t.width>>n),h=std::max(1u,t.height>>n);
            total+=block?size_t((w+3)/4)*((h+3)/4)*block:size_t(w)*h*bytes_per_texel(t.color);
        }
        return (total+127)&~size_t(127);
    }
    static size_t base_size(const Nv2aTexture &t) {
        UINT block=d3d8_format_dxt_block_bytes(t.color);
        if(block)return size_t((t.width+3)/4)*((t.height+3)/4)*block;
        return normalized(t.color)?size_t(t.width)*t.height*bytes_per_texel(t.color):size_t(t.pitch)*t.height;
    }
    static D3D11_COMPARISON_FUNC compare(UINT f) {
        if(f<0x200||f>0x207)stop("unknown depth/stencil comparison");
        return D3D11_COMPARISON_FUNC(f-0x200+1);
    }
    static D3D11_STENCIL_OP stencil(UINT op) {
        switch(op) {
        case 0x1E00:return D3D11_STENCIL_OP_KEEP;case 0:return D3D11_STENCIL_OP_ZERO;
        case 0x1E01:return D3D11_STENCIL_OP_REPLACE;case 0x1E02:return D3D11_STENCIL_OP_INCR_SAT;
        case 0x1E03:return D3D11_STENCIL_OP_DECR_SAT;case 0x150A:return D3D11_STENCIL_OP_INVERT;
        case 0x8507:return D3D11_STENCIL_OP_INCR;case 0x8508:return D3D11_STENCIL_OP_DECR;
        default:stop("unknown stencil operation");
        }
    }
    static D3D11_BLEND factor(UINT f,bool alpha) {
        switch(f) {
        case 0:return D3D11_BLEND_ZERO;case 1:return D3D11_BLEND_ONE;
        case 0x300:return alpha?D3D11_BLEND_SRC_ALPHA:D3D11_BLEND_SRC_COLOR;
        case 0x301:return alpha?D3D11_BLEND_INV_SRC_ALPHA:D3D11_BLEND_INV_SRC_COLOR;
        case 0x302:return D3D11_BLEND_SRC_ALPHA;case 0x303:return D3D11_BLEND_INV_SRC_ALPHA;
        case 0x304:return D3D11_BLEND_DEST_ALPHA;case 0x305:return D3D11_BLEND_INV_DEST_ALPHA;
        case 0x306:return alpha?D3D11_BLEND_DEST_ALPHA:D3D11_BLEND_DEST_COLOR;
        case 0x307:return alpha?D3D11_BLEND_INV_DEST_ALPHA:D3D11_BLEND_INV_DEST_COLOR;
        case 0x308:return alpha?D3D11_BLEND_ONE:D3D11_BLEND_SRC_ALPHA_SAT;
        case 0x8001:case 0x8003:return D3D11_BLEND_BLEND_FACTOR;
        case 0x8002:case 0x8004:return D3D11_BLEND_INV_BLEND_FACTOR;
        default:stop("unknown blend factor");
        }
    }
    static D3D11_BLEND_OP equation(UINT e) {
        switch(e){case 0x8006:return D3D11_BLEND_OP_ADD;case 0x800A:return D3D11_BLEND_OP_SUBTRACT;
        case 0x800B:return D3D11_BLEND_OP_REV_SUBTRACT;case 0x8007:return D3D11_BLEND_OP_MIN;
        case 0x8008:return D3D11_BLEND_OP_MAX;default:stop("unknown blend equation");}
    }
    uint8_t *target_memory(const Target &t) {
        if(t.tracked)return private_memory+resource_alias::contiguous(t.surface.color_va,1).begin;
        return guest(t.surface.color_va);
    }
    void protect_target(Target &t,DWORD protection) {
        auto range=target_range(t);DWORD old;
        if(!range.known||!VirtualProtect(physical_alias+range.begin,size_t(range.end-range.begin),protection,&old)||
           !VirtualProtect(tiled_alias+range.begin,size_t(range.end-range.begin),protection,&old))
            stop("alias protection transition failed");
        t.blocked=protection==PAGE_NOACCESS;
        {volatile uint8_t *pages=blocked_pages.data();
         for(size_t page=size_t(range.begin/4096);page<size_t((range.end+4095)/4096)&&page<blocked_pages.size();++page)pages[page]=t.blocked?1:0;}
        protection_generation.fetch_add(1,std::memory_order_seq_cst);
    }
    void release_target(Target &t) {
        if(t.tracked){readback(t);protect_target(t,PAGE_READWRITE);t.tracked=false;}
    }
    bool ensure_aliases() {
        if(!private_memory) {
            void *a=nullptr,*b=nullptr;HANDLE section=xbox_QueryContiguousAliases(&a,&b,&alias_bytes);
            if(!section)return false;
            private_memory=static_cast<uint8_t*>(MapViewOfFile(section,FILE_MAP_ALL_ACCESS,0,0,alias_bytes));
            if(!private_memory)return false;
            physical_alias=static_cast<uint8_t*>(a);tiled_alias=static_cast<uint8_t*>(b);
            for(auto &entry:targets)exclude_texture(target_range(entry.second));
            for(auto range:host_exclusions)exclude_texture(range,32);
            std::fprintf(stderr,"[D3D11 DEFERRED] complete contiguous/tiled catalog: %zu bytes\n",alias_bytes);
        }
        return true;
    }
    void texture_protect(size_t first,size_t last,DWORD protection) {
        DWORD old;
        if(protection!=PAGE_READONLY)protection_generation.fetch_add(1,std::memory_order_seq_cst);
        if(!VirtualProtect(physical_alias+first*4096,(last-first)*4096,protection,&old)||
           !VirtualProtect(tiled_alias+first*4096,(last-first)*4096,protection,&old))stop("texture alias protection transition");
    }
    void exclude_texture(resource_alias::Range range,unsigned reason=16) {
        if(!texture_tracking||!private_memory)return;
        // Unknown resource aliases conservatively disable this optimization.
        size_t first=range.known?size_t(range.begin/4096):0;
        size_t last=range.known?size_t((range.end+4095)/4096):alias_bytes/4096;
        last=std::min(last,alias_bytes/4096);
        for(size_t page=first;page<last;++page){
            if(texture_pages[page]&1){texture_protect(page,page+1,PAGE_READWRITE);++texture_epoch;}
            texture_pages[page]=(texture_pages[page]&~1u)|2|reason|(range.known?0:128);
        }
    }
    bool guard_texture(resource_alias::Range range) {
        if(!texture_tracking||!range.known||!ensure_aliases()||range.end>alias_bytes)return false;
        size_t first=size_t(range.begin/4096),last=size_t((range.end+4095)/4096);
        for(size_t page=first;page<last;++page)if(host_io_pages[page]){texture_io_rejected_bytes+=range.end-range.begin;return false;}
        for(size_t page=first;page<last;++page)if(texture_pages[page]&2){
            unsigned flags=texture_pages[page];
            texture_rejected_bytes[(flags&128)?0:(flags&32)?1:(flags&16)?2:3]+=range.end-range.begin;
            return false;
        }
        for(size_t page=first;page<last;) {
            if(texture_pages[page]&1){++page;continue;}
            size_t end=page+1;while(end<last&&!(texture_pages[end]&1))++end;
            // Preserve pre-existing guest/debugger protections.
            for(auto alias:{physical_alias,tiled_alias})for(size_t at=page*4096;at<end*4096;) {
                MEMORY_BASIC_INFORMATION info{};
                if(!VirtualQuery(alias+at,&info,sizeof info)||info.State!=MEM_COMMIT||info.Protect!=PAGE_READWRITE){exclude_texture(range,64);return false;}
                at=size_t(static_cast<uint8_t*>(info.BaseAddress)-alias)+info.RegionSize;
            }
            texture_protect(page,end,PAGE_READONLY);
            for(;page<end;++page)texture_pages[page]|=5;
        }
        return true;
    }
    void arm_target(Target &t) {
        if(!deferred_enabled||t.tracking_disabled||t.blocked)return;
        auto range=target_range(t);
        if(!range.known||range.begin%4096||(range.end-range.begin)%4096||(((t.surface.format>>8)&15)==2&&!track_swizzled))return;
        for(const auto &excluded:host_exclusions)if(resource_alias::may_overlap(range,excluded)){t.tracking_disabled=true;return;}
        for(size_t page=size_t(range.begin/4096);page<size_t((range.end+4095)/4096);++page)if(host_io_pages[page])return;
        if(!ensure_aliases())return;
        if(range.end>alias_bytes)return;
        for(auto &entry:targets)if(&entry.second!=&t&&entry.second.texture) {
            auto other=target_range(entry.second);
            if(resource_alias::may_overlap(range,other)) {
                release_target(entry.second);entry.second.tracking_disabled=true;
                release_target(t);t.tracking_disabled=true;return;
            }
        }
        for(uint64_t page=range.begin/4096;page<range.end/4096;++page)owned_pages[size_t(page)]=true;
        t.tracked=true;
        // Close BOTH consumer views before inspecting CPU bytes or issuing GPU
        // writes. Fault handlers take the same lock and cannot reopen a view
        // midway through this transition. In-flight earlier CPU writes are
        // observed by the subsequent exact comparison through the private view.
        protect_target(t,PAGE_NOACCESS);t.host_validated=false;++rearms;
    }
    void upload_target(Target &t) {
        Timer timing(counts.target_upload_ms,profile);
        const auto &s=t.surface;UINT bpp=s.bytes_per_pixel;
        std::vector<uint8_t> linear(size_t(t.width)*t.height*bpp);
        bool swizzled=((s.format>>8)&15)==2;
        if(!swizzled) {
            for(UINT y=0;y<t.height;++y)std::memcpy(linear.data()+size_t(y)*t.width*bpp,target_memory(t)+size_t(y)*s.pitch,size_t(t.width)*bpp);
        } else if(bpp==4)transfer_swizzled<4,false>(linear.data(),target_memory(t),t.width,t.height,size_t(t.width)*4);
        else transfer_swizzled<2,false>(linear.data(),target_memory(t),t.width,t.height,size_t(t.width)*2);
        ++submitted_work;
        size_t span=swizzled?linear.size():size_t(s.pitch)*t.height;
        submit([this,linear=std::move(linear),texture=t.texture,native=t.native,native_srv=t.native_srv,rtv=t.rtv,w=t.width,h=t.height,bpp]{
            if(render_scale_x>1){context->UpdateSubresource(native.Get(),0,nullptr,linear.data(),w*bpp,0);blit(native_srv.Get(),rtv.Get(),w*render_scale_x,h*render_scale,false);}
            else context->UpdateSubresource(texture.Get(),0,nullptr,linear.data(),w*bpp,0);});
        t.snapshot.assign(target_memory(t),target_memory(t)+span);t.host_validated=true;
    }
    void queue_readback(Target &t) {
        if(!t.dirty)return;
        Timer timing(counts.copy_ms,profile);
        D3D11_BOX box{t.dirty_left,t.dirty_top,0,t.dirty_right,t.dirty_bottom,1};
        ++submitted_work;
        submit([this,box,staging=t.staging,texture=t.texture,native=t.native,srv=t.srv,native_rtv=t.native_rtv,w=t.width,h=t.height]{
            if(render_scale_x>1){blit(srv.Get(),native_rtv.Get(),w,h,true);context->CopySubresourceRegion(staging.Get(),0,box.left,box.top,0,native.Get(),0,&box);}
            else context->CopySubresourceRegion(staging.Get(),0,box.left,box.top,0,texture.Get(),0,&box);});
    }
    void readback(Target &t,unsigned reason=0,bool copied=false) {
        if(!t.dirty)return;
        if(reason==1)++counts.readback_alias;else if(reason==2)++counts.readback_resize;else ++counts.readback_sync;
        if(!copied)queue_readback(t);
        D3D11_BOX box{t.dirty_left,t.dirty_top,0,t.dirty_right,t.dirty_bottom,1};
        D3D11_MAPPED_SUBRESOURCE mapped{};
        barrier(1);
        {Timer timing(counts.map_ms,profile);++counts.maps;
         {PfbPhase pfb(6);checked(context->Map(t.staging.Get(),0,D3D11_MAP_READ,0,&mapped),"readback map");}}
        Timer transfer_timing(counts.transfer_ms,profile);
        UINT bpp=t.surface.bytes_per_pixel;bool swizzled=((t.surface.format>>8)&15)==2;
        if(!swizzled) {
            for(UINT y=box.top;y<box.bottom;++y)std::memcpy(target_memory(t)+size_t(y)*t.surface.pitch+box.left*bpp,
                static_cast<uint8_t *>(mapped.pData)+size_t(y)*mapped.RowPitch+box.left*bpp,size_t(box.right-box.left)*bpp);
        } else if(bpp==4)transfer_swizzled_region<4,true>(target_memory(t),mapped.pData,t.width,t.height,mapped.RowPitch,box.left,box.top,box.right,box.bottom);
        else transfer_swizzled_region<2,true>(target_memory(t),mapped.pData,t.width,t.height,mapped.RowPitch,box.left,box.top,box.right,box.bottom);
        context->Unmap(t.staging.Get(),0);
        size_t span=swizzled?size_t(t.width)*t.height*bpp:size_t(t.surface.pitch)*t.height;
        counts.readback_bytes+=size_t(box.right-box.left)*(box.bottom-box.top)*bpp;
        benchmark_readback_bytes+=size_t(box.right-box.left)*(box.bottom-box.top)*bpp;
        if(swizzled||full_snapshot||t.snapshot.size()!=span) {
            t.snapshot.assign(target_memory(t),target_memory(t)+span);
            counts.snapshot_bytes+=span;
        } else {
            // The snapshot already describes untouched GPU pixels. Update only
            // the completed rectangle; keep full comparison at the next CPU
            // ownership boundary, including bytes outside this rectangle.
            size_t bytes=size_t(box.right-box.left)*bpp;
            for(UINT y=box.top;y<box.bottom;++y) {
                size_t offset=size_t(y)*t.surface.pitch+box.left*bpp;
                std::memcpy(t.snapshot.data()+offset,target_memory(t)+offset,bytes);
            }
            counts.snapshot_bytes+=bytes*(box.bottom-box.top);
        }
        t.dirty=false;t.host_validated=false;
    }
    Target &target(const Nv2aSurface &s) {
        Timer timing(counts.target_ms,profile);
        if((s.bytes_per_pixel!=2&&s.bytes_per_pixel!=4)||!s.pitch)stop("invalid color surface");
        UINT w=std::max(s.pitch/s.bytes_per_pixel,s.clip_x+s.width);
        UINT h=std::max(s.clip_y+s.height,s.clear_y+s.clear_height);
        if(((s.format>>8)&15)==2){w=1u<<((s.format>>16)&15);h=1u<<((s.format>>24)&15);}
        if(!w||!h||w>4096||h>4096)stop("surface dimensions out of range");
        if(((s.format>>8)&15)!=2 && w*s.bytes_per_pixel>s.pitch)stop("color pitch smaller than surface extent");
        DXGI_FORMAT format=s.bytes_per_pixel==2?DXGI_FORMAT_B5G6R5_UNORM:DXGI_FORMAT_B8G8R8A8_UNORM;
        Target &t=targets[s.color_va];
        if(t.texture && (t.format!=format||t.width!=w||t.height<h||t.surface.pitch!=s.pitch||((t.surface.format^s.format)&0xFFFF0F00))) {
            flush();readback(t,2);release_target(t);t=Target{};
        }
        if(!t.texture) {
            t.surface=s;t.width=w;t.height=h;t.format=format;exclude_texture(target_range(t));
            D3D11_TEXTURE2D_DESC d{};d.Width=w*render_scale_x;d.Height=h*render_scale;d.MipLevels=1;d.ArraySize=1;
            d.Format=format;d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
            checked(device->CreateTexture2D(&d,nullptr,&t.texture),"color target");
            checked(device->CreateRenderTargetView(t.texture.Get(),nullptr,&t.rtv),"color view");
            D3D11_SHADER_RESOURCE_VIEW_DESC srv{};srv.Format=format;srv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
            srv.Texture2DArray.MipLevels=1;srv.Texture2DArray.ArraySize=1;
            checked(device->CreateShaderResourceView(t.texture.Get(),&srv,&t.srv),"target sample view");
            d.Width=w;d.Height=h;
            if(render_scale_x>1) {
                checked(device->CreateTexture2D(&d,nullptr,&t.native),"native target copy");
                checked(device->CreateRenderTargetView(t.native.Get(),nullptr,&t.native_rtv),"native target view");
                checked(device->CreateShaderResourceView(t.native.Get(),&srv,&t.native_srv),"native target sample view");
            }
            d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            checked(device->CreateTexture2D(&d,nullptr,&t.staging),"target staging");upload_target(t);
        }
        arm_target(t);
        if(!t.host_validated) {
            // Legal guest CPU writes occur after GPU completion. Validate once
            // after that boundary, then retain GPU ownership until readback.
            counts.target_bytes+=t.snapshot.size();
            bool changed=false;
            {Timer timing(counts.target_compare_ms,profile);changed=!t.snapshot.empty() && std::memcmp(t.snapshot.data(),target_memory(t),t.snapshot.size());}
            if(changed)upload_target(t);
            t.host_validated=true;
        }
        return t;
    }
    Depth *depth(const Nv2aRenderState &s,UINT w,UINT h) {
        if(!s.zeta_va)return nullptr;
        Depth &d=depths[s.zeta_va];
        if(d.texture&&(d.width!=w||d.height!=h)){d=Depth{};}
        if(!d.texture){
            D3D11_TEXTURE2D_DESC desc{};desc.Width=w*render_scale_x;desc.Height=h*render_scale;desc.MipLevels=1;desc.ArraySize=1;
            desc.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
            checked(device->CreateTexture2D(&desc,nullptr,&d.texture),"depth target");
            checked(device->CreateDepthStencilView(d.texture.Get(),nullptr,&d.view),"depth view");
            d.width=w;d.height=h;++submitted_work;
            submit([this,view=d.view]{context->ClearDepthStencilView(view.Get(),D3D11_CLEAR_DEPTH|D3D11_CLEAR_STENCIL,1,0);});
        }
        return &d;
    }
    TextureLookup &texture_lookup(const Nv2aTexture &t,UINT stage) {
        auto &lookup=texture_lookups[stage];
        if(lookup_reference||!lookup.valid||std::memcmp(&lookup.descriptor,&t,sizeof t)) {
            lookup={};lookup.descriptor=t;lookup.valid=true;
        }
        return lookup;
    }
public:
    // PUNISHER_RENDER_WORKER_VERIFY=1 (diagnostic): FNV-1a of the guest bytes a
    // draw can read -- each texture and palette, then the destination target --
    // one value per part, so a change between enqueue and execution names it.
    static uint64_t fnv(const uint8_t *p,size_t n){uint64_t h=1469598103934665603ull;size_t i=0;for(;i+8<=n;i+=8){uint64_t w;std::memcpy(&w,p+i,8);h=(h^w)*1099511628211ull;h^=h>>29;}for(;i<n;++i){h^=p[i];h*=1099511628211ull;}return h;}
    // Unprotected view of guest bytes (the private alias), for diagnostics.
    const uint8_t *quiet_view(uint32_t va,size_t n){auto range=resource_alias::contiguous(va,n);
        return private_memory&&range.known&&range.end<=alias_bytes?private_memory+range.begin:guest(va);}
    void fingerprint(const Nv2aSurface &s,const Nv2aBatch &b,uint64_t out[6]) {
        for(unsigned i=0;i<6;++i)out[i]=0;
        auto tex=[&](const Nv2aTexture &t,unsigned slot){
            if(!t.valid||!t.width||!t.height||t.width>4096||t.height>4096)return;
            size_t stride=face_stride(t),size=t.cube?stride*6:base_size(t);
            if(t.offset+size>0x84000000ull)return;
            out[slot]=fnv(quiet_view(t.offset,size),size)^(t.color==0xB?fnv(quiet_view(t.palette,1024),1024):0);};
        if(b.textures)for(unsigned i=0;i<4;++i)tex(b.textures[i],i);
        else if(b.texture)tex(*b.texture,0);
        size_t bytes=size_t(s.pitch)*(s.clip_y+s.height);
        if(s.color_va&&s.pitch&&bytes<=256u*1024)out[4]=fnv(quiet_view(s.color_va,bytes),bytes);
    }
    // Render worker: an image copy the walk thread made (ordered with the queue)
    // left the targets it wrote CPU-owned and unprotected. Validate them now --
    // upload the copied pixels and protect again -- so later draws into them
    // can be queued instead of waiting.
    void rearm_written(unsigned destination,unsigned bytes){
        auto written=destination<0x4000000?resource_alias::contiguous(0x80000000u+destination,bytes):resource_alias::Range{};
        if(!written.known)return;
        std::vector<Nv2aSurface> again;
        for(auto &entry:targets)if(entry.second.texture&&resource_alias::may_overlap(target_range(entry.second),written))again.push_back(entry.second.surface);
        for(const auto &surface:again)target(surface);
    }
    // Render worker: may a draw into surface s run later than now? Only if the
    // whole colour target is protected now, so a CPU access must fault (and
    // drain the worker); an untracked or CPU-owned target is drawn now.
    bool surface_stable(const Nv2aSurface &s) {
        if(!deferred_enabled||!private_memory||!s.pitch||!s.bytes_per_pixel)return false;
        uint64_t bytes;
        if(((s.format>>8)&15)==2)bytes=(uint64_t(1)<<((s.format>>16)&15))*(uint64_t(1)<<((s.format>>24)&15))*s.bytes_per_pixel;
        else bytes=uint64_t(s.pitch)*std::max(s.clip_y+s.height,s.clear_y+s.clear_height);
        auto range=resource_alias::contiguous(s.color_va,bytes);
        if(!range.known||range.end>alias_bytes)return false;
        const volatile uint8_t *pages=blocked_pages.data();
        for(size_t page=size_t(range.begin/4096);page<size_t((range.end+4095)/4096);++page)if(!pages[page]){
            static unsigned shown=0;static const bool diag=std::getenv("PUNISHER_GATE_DIAG")!=nullptr;
            if(diag&&shown++<40){auto it=targets.find(s.color_va);
                std::fprintf(stderr,"[GATE] surface %08X pitch %u fmt %X clip %u+%u clear %u+%u page %zu (%zu..%zu) target %s tracked %d blocked %d disabled %d\n",
                    s.color_va,s.pitch,s.format,s.clip_y,s.height,s.clear_y,s.clear_height,page,size_t(range.begin/4096),size_t((range.end+4095)/4096),
                    it==targets.end()?"none":"yes",it==targets.end()?-1:int(it->second.tracked),it==targets.end()?-1:int(it->second.blocked),it==targets.end()?-1:int(it->second.tracking_disabled));}
            return false;}
        return true;
    }
    // Render worker: may a draw sampling t run later than now? Only if every
    // page it reads is guarded now, so a guest write must fault -- and the
    // fault drains the worker first. A render target, an unguarded texture or
    // palette, or tracking off: the draw is processed now instead.
    bool texture_stable(const Nv2aTexture &t) {
        if(!t.valid)return true;
        if(!texture_tracking||!private_memory)return false;
        if(!t.width||!t.height||t.width>4096||t.height>4096)return false;
        auto guarded=[&](resource_alias::Range range){
            if(!range.known||range.end>alias_bytes)return false;
            const volatile uint8_t *pages=texture_pages.data();
            for(size_t page=size_t(range.begin/4096);page<size_t((range.end+4095)/4096);++page)if(!(pages[page]&1))return false;
            return true;};
        size_t stride=face_stride(t),size=t.cube?stride*6:base_size(t);
        if(!guarded(resource_alias::contiguous(t.offset,size)))return false;
        return t.color!=0xB||guarded(resource_alias::contiguous(t.palette,1024));
    }
private:
    ID3D11SamplerState *sampler(const Nv2aTexture &t,UINT stage) {
        auto &lookup=texture_lookup(t,stage);
        if(lookup.sampler)return lookup.sampler;
        D3D11_SAMPLER_DESC d{};UINT min=(t.filter>>16)&255,mag=(t.filter>>24)&15;
        d.Filter=(mag==2||min==2||min==4||min==6)?D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT:D3D11_FILTER_MIN_MAG_MIP_POINT;
        auto address=[&](UINT mode){switch(mode){case 1:return D3D11_TEXTURE_ADDRESS_WRAP;case 2:return D3D11_TEXTURE_ADDRESS_MIRROR;
            case 4:return t.border_color?D3D11_TEXTURE_ADDRESS_BORDER:D3D11_TEXTURE_ADDRESS_CLAMP;default:return D3D11_TEXTURE_ADDRESS_CLAMP;}};
        d.AddressU=address(t.addr_u);d.AddressV=address(t.addr_v);d.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        d.MaxAnisotropy=1;d.ComparisonFunc=D3D11_COMPARISON_NEVER;unpack(t.border,d.BorderColor);
        // All levels: guest textures have one, a texture pack's may have a chain.
        d.MaxLOD=D3D11_FLOAT32_MAX;
        auto &state=samplers[key(d)];if(!state)checked(device->CreateSamplerState(&d,&state),"sampler state");
        lookup.sampler=state.Get();return lookup.sampler;
    }
    // PUNISHER_TARGET_DUMP=<prefix> with PUNISHER_TARGET_DUMP_TRIGGER=<file>
    // (diagnostic, needs PUNISHER_SUBMIT_THREAD=0): once the trigger exists,
    // the raw texels of each render target the first time a draw samples it
    // directly, as <prefix><va>.raw with a "w h dxgi_format row_bytes" line.
    void dump_sampled_target(Target &source,uint32_t va) {
        static const char *prefix=std::getenv("PUNISHER_TARGET_DUMP");
        static const char *trigger=std::getenv("PUNISHER_TARGET_DUMP_TRIGGER");
        static std::unordered_set<uint32_t> done;
        if(!prefix||!trigger||submit_threaded||GetFileAttributesA(trigger)==INVALID_FILE_ATTRIBUTES||!done.insert(va).second)return;
        D3D11_TEXTURE2D_DESC d{};source.texture->GetDesc(&d);
        d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.MiscFlags=0;d.MipLevels=1;d.ArraySize=1;
        ComPtr<ID3D11Texture2D> staging;if(FAILED(device->CreateTexture2D(&d,nullptr,&staging)))return;
        context->CopySubresourceRegion(staging.Get(),0,0,0,0,source.texture.Get(),0,nullptr);
        D3D11_MAPPED_SUBRESOURCE m{};if(FAILED(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&m)))return;
        char path[1024];std::snprintf(path,sizeof path,"%s%08X.raw",prefix,va);
        UINT row=d.Width*(d.Format==DXGI_FORMAT_B5G6R5_UNORM||d.Format==DXGI_FORMAT_B5G5R5A1_UNORM?2:4);
        if(FILE *f=std::fopen(path,"wb")){std::fprintf(f,"%u %u %u %u\n",d.Width,d.Height,unsigned(d.Format),row);
            for(UINT y=0;y<d.Height;++y)std::fwrite(static_cast<const uint8_t *>(m.pData)+size_t(y)*m.RowPitch,1,row,f);std::fclose(f);
            std::fprintf(stderr,"[TARGET DUMP] %s %ux%u format %u dirty %d\n",path,d.Width,d.Height,unsigned(d.Format),int(source.dirty));}
        context->Unmap(staging.Get(),0);
    }
    ID3D11ShaderResourceView *sample(const Nv2aTexture &t,Target &destination,UINT stage) {
        Timer timing(counts.sample_ms,profile);
        if(!t.valid)return nullptr;
        auto rt=targets.find(t.offset);
        const bool from_target=rt!=targets.end();
        if(from_target) {
            flush();Target &source=rt->second;
            if(&source==&destination)stop("render-target feedback requires a snapshot path");
            bool compatible=(source.surface.bytes_per_pixel==2&&(t.color==5||t.color==0x11))||
                            (source.surface.bytes_per_pixel==4&&(t.color==6||t.color==0x12));
            if(compatible && source.width==t.width && source.height==t.height) {
                // A completed target may have become CPU-owned even when it
                // was only sampled in the preceding submission.
                target(source.surface);
                dump_sampled_target(source,t.offset);
                return source.srv.Get();
            }
            readback(source,1);
        }
        if(!t.width||!t.height||t.width>4096||t.height>4096)stop("texture dimensions out of range");
        size_t stride=face_stride(t),size=t.cube?stride*6:base_size(t);
        if(size>64*1024*1024)stop("texture span out of range");
        // Map nodes live for the renderer lifetime. Reuse only the lookup;
        // guest texels and palettes must still be compared on every draw.
        auto &lookup=texture_lookup(t,stage);
        if(!lookup.sampled)lookup.sampled=&textures[key(t)];
        SampledTexture &cached=*lookup.sampled;
        bool palette=t.color==0xB;
        if(palette&&!t.palette)stop("paletted texture without palette");
        // A texture validated at the current epoch is still fully guarded:
        // every site that removes a guarded page's protection (write fault,
        // exclusion, host I/O over it) advances texture_epoch. So the page
        // walks of guard_texture can be skipped (PUNISHER_GUARD_CACHE=0: always walk).
        bool guarded;
        if(guard_cache&&cached.validated_epoch&&cached.validated_epoch==texture_epoch){guarded=true;++guard_cache_hits;}
        else {
            guarded=guard_texture(resource_alias::contiguous(t.offset,size));
            if(palette)guarded=guard_texture(resource_alias::contiguous(t.palette,1024))&&guarded;
        }
        bool changed=false;
        if(guarded&&cached.validated_epoch==texture_epoch)texture_skipped_bytes+=size;
        else {
            counts.texture_bytes+=size;benchmark_texture_bytes+=size;
            if(profile){if(resource_alias::contiguous(t.offset,size).known)texture_contiguous_bytes+=size;else texture_other_bytes+=size;}
            Timer timing(counts.compare_ms,profile);++counts.comparisons;
            changed=cached.raw.size()!=size||std::memcmp(cached.raw.data(),guest(t.offset),size)||
                (palette&&(cached.palette.size()!=1024||std::memcmp(cached.palette.data(),guest(t.palette),1024)));
        }
        if(changed) {
            ++counts.changes;
            flush();counts.uploads++;UINT faces=t.cube?6:1;
            // Texture pack: the hash of the guest data picks a replacement or names a dump.
            uint64_t pack_hash=0;std::shared_ptr<const texture_pack::Image> replacement;
            // Not for rendered images or contents that keep changing (movie frames).
            bool dynamic=false;
            if(texture_pack.active()) {
                auto now=std::chrono::steady_clock::now();
                cached.streak=now-cached.last_change<std::chrono::milliseconds(500)?cached.streak+1:0;
                cached.last_change=now;dynamic=cached.streak>=3;
            }
            if(texture_pack.active()&&!t.cube&&!from_target&&!dynamic) {
                pack_hash=texture_pack::texture_hash(guest(t.offset),size,palette?guest(t.palette):nullptr,palette?1024:0,t.width,t.height,t.color);
                replacement=texture_pack.find(pack_hash);
                if(replacement&&(replacement->width*t.height!=replacement->height*t.width)) {
                    static bool warned;if(!warned){warned=true;std::fprintf(stderr,"[TEXTURE PACK] %s is not %ux%u's shape; not used\n",texture_pack::hex(pack_hash).c_str(),t.width,t.height);}
                    replacement=nullptr;
                }
            }
            std::vector<uint32_t> decoded;
            if(!replacement||texture_pack.dumping()) {
                decoded.resize(size_t(t.width)*t.height*faces);
                Timer timing(counts.decode_ms,profile);
                for(UINT face=0;face<faces;++face){Nv2aTexture one=t;one.offset+=UINT(stride*face);one.cube=0;
                    // On the render worker the executor runs ahead on its own thread: decode
                    // without its flush or state (framework patch decode-texture-detached).
                    if(!(decoding_on_worker()?nv2a_backend_decode_texture_detached:nv2a_backend_decode_texture)(&one,decoded.data()+size_t(face)*t.width*t.height))stop("unsupported texture decode");}
                if(pack_hash)texture_pack.dump(pack_hash,decoded.data(),t.width,t.height);
            }
            Timer upload_timing(counts.upload_ms,profile);
            const UINT want_w=replacement?replacement->width:t.width,want_h=replacement?replacement->height:t.height;
            const UINT want_mips=replacement?UINT(replacement->mips.size()):1;
            const DXGI_FORMAT want_format=replacement?DXGI_FORMAT(replacement->format):DXGI_FORMAT_B8G8R8A8_UNORM;
            if(cached.texture&&(cached.width!=want_w||cached.height!=want_h||cached.faces!=faces||cached.mips!=want_mips||cached.format!=want_format)) {
                cached.view.Reset();cached.texture.Reset();
            }
            if(!cached.texture) {
                D3D11_TEXTURE2D_DESC d{};d.Width=want_w;d.Height=want_h;d.MipLevels=want_mips;d.ArraySize=faces;
                d.Format=want_format;d.SampleDesc.Count=1;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
                checked(device->CreateTexture2D(&d,nullptr,&cached.texture),"sample texture");
                D3D11_SHADER_RESOURCE_VIEW_DESC v{};v.Format=d.Format;v.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
                v.Texture2DArray.MipLevels=want_mips;v.Texture2DArray.ArraySize=faces;
                checked(device->CreateShaderResourceView(cached.texture.Get(),&v,&cached.view),"sample view");
                cached.width=want_w;cached.height=want_h;cached.faces=faces;cached.mips=want_mips;cached.format=want_format;
            }
            ++submitted_work;
            if(replacement)
                submit([this,replacement,texture=cached.texture]{
                    for(UINT m=0;m<UINT(replacement->mips.size());++m)context->UpdateSubresource(texture.Get(),m,nullptr,
                        replacement->mips[m].data(),replacement->row_pitch[m],0);});
            else
                submit([this,decoded=std::move(decoded),texture=cached.texture,faces,w=t.width,h=t.height]{
                    for(UINT face=0;face<faces;++face)context->UpdateSubresource(texture.Get(),face,nullptr,
                        decoded.data()+size_t(face)*w*h,w*4,0);});
            Timer snapshot_timing(counts.snapshot_ms,profile);
            cached.raw.assign(guest(t.offset),guest(t.offset)+size);
            if(palette)cached.palette.assign(guest(t.palette),guest(t.palette)+1024);
        }
        cached.validated_epoch=guarded?texture_epoch:0;
        return cached.view.Get();
    }
    void bind_states(const DrawState &p,bool z) {
        const auto &s=p.state;
        D3D11_BLEND_DESC b{};auto &r=b.RenderTarget[0];r.BlendEnable=s.blend_enable!=0;
        r.RenderTargetWriteMask=UINT8(((s.color_mask>>16)&1)|(((s.color_mask>>8)&1)<<1)|((s.color_mask&1)<<2)|(((s.color_mask>>24)&1)<<3));
        r.SrcBlend=factor(s.blend_src,false);r.DestBlend=factor(s.blend_dst,false);
        r.SrcBlendAlpha=factor(s.blend_src,true);r.DestBlendAlpha=factor(s.blend_dst,true);
        r.BlendOp=r.BlendOpAlpha=equation(s.blend_eq?s.blend_eq:0x8006);
        auto &blend=blends[key(b)];if(!blend)checked(device->CreateBlendState(&b,&blend),"blend state");
        float color[4];unpack(s.blend_color,color);
        if(s.blend_src==0x8003||s.blend_src==0x8004||s.blend_dst==0x8003||s.blend_dst==0x8004) {
            if(s.blend_src==0x8001||s.blend_src==0x8002||s.blend_dst==0x8001||s.blend_dst==0x8002)stop("mixed constant RGB/alpha blend factors");
            color[0]=color[1]=color[2]=color[3];
        }
        context->OMSetBlendState(blend.Get(),color,~0u);
        D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=z&&(s.depth_test_enable||s.depth_write);
        ds.DepthWriteMask=s.depth_write?D3D11_DEPTH_WRITE_MASK_ALL:D3D11_DEPTH_WRITE_MASK_ZERO;
        ds.DepthFunc=s.depth_test_enable?compare(s.depth_func):D3D11_COMPARISON_ALWAYS;
        ds.StencilEnable=z&&s.stencil_enable;ds.StencilReadMask=UINT8(s.stencil_func_mask);ds.StencilWriteMask=UINT8(s.stencil_write_mask);
        ds.FrontFace.StencilFunc=compare(s.stencil_func?s.stencil_func:0x207);
        ds.FrontFace.StencilFailOp=stencil(s.stencil_enable?s.stencil_fail:0x1E00);
        ds.FrontFace.StencilDepthFailOp=stencil(s.stencil_enable?s.stencil_zfail:0x1E00);
        ds.FrontFace.StencilPassOp=stencil(s.stencil_enable?s.stencil_zpass:0x1E00);ds.BackFace=ds.FrontFace;
        auto &depth_state=depth_states[key(ds)];if(!depth_state)checked(device->CreateDepthStencilState(&ds,&depth_state),"depth/stencil state");
        context->OMSetDepthStencilState(depth_state.Get(),s.stencil_ref);
        D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.ScissorEnable=TRUE;rs.DepthClipEnable=FALSE;
        rs.FrontCounterClockwise=s.front_face==0x901;
        rs.CullMode=!s.cull_enable?D3D11_CULL_NONE:s.cull_face==0x404?D3D11_CULL_FRONT:D3D11_CULL_BACK;
        auto &raster=raster_states[key(rs)];if(!raster)checked(device->CreateRasterizerState(&rs,&raster),"raster state");
        context->RSSetState(raster.Get());
    }
public:
    void capture_boundary(){barrier(2);report_submit_periodic();if(!capture.boundary(device.Get()))stop("RenderDoc frame capture");
        if(!gpu_timestamps.boundary())stop("GPU timestamp capture");}
    void texture_stats(unsigned long long *skipped,unsigned long long *faults) {*skipped=texture_skipped_bytes;*faults=texture_write_faults;}
    void completion_stats(unsigned long long *waits,unsigned long long *reused,double *ms) {
        *waits=completion_waits;*reused=completion_reused;*ms=completion_wait_ms;
    }
    // Offline probe API only. The live pusher still uses synchronous completion.
    // Events retain their query until observed complete; a bounded queue waits
    // for the oldest entry before reusing its storage. No timer grants completion.
    // PUNISHER_SUBMIT_THREAD=1: a second thread owns the immediate context and
    // runs submit() tasks in order; the decode thread prepares owned packets.
    // barrier() waits until every queued task has run; only then may the
    // decode thread use the context itself. Inline (default), submit() runs the
    // task at once, which is the original single-thread order. Completion
    // tickets then use a D3D11.4 fence: signalled by the submit thread, polled
    // from any thread without the context.
    struct Task {virtual ~Task()=default;virtual void run()=0;};
    template<class F> struct TaskOf:Task {F f;explicit TaskOf(F &&g):f(std::move(g)){} void run() override{f();}};
    bool submit_threaded=false;
    std::mutex submit_mutex;std::condition_variable submit_ready,submit_idle,submit_space;
    std::deque<std::unique_ptr<Task>> submit_queue;bool submit_busy=false,submit_stop=false;
    std::thread submit_thread;size_t submit_depth=256;
    long submit_test_delay_us=std::getenv("PUNISHER_SUBMIT_TEST_DELAY_US")?std::atol(std::getenv("PUNISHER_SUBMIT_TEST_DELAY_US")):0;
    uint64_t submit_tasks=0,submit_barriers=0,submit_barrier_waits=0,submit_backpressure=0,submit_max_queue=0;
    double submit_barrier_ms=0;
    ComPtr<ID3D11Fence> fence;ComPtr<ID3D11DeviceContext4> context4;HANDLE fence_event=nullptr;
    template<class F> void submit(F &&f) {
        if(!submit_threaded){f();return;}
        std::unique_ptr<Task> task=std::make_unique<TaskOf<std::decay_t<F>>>(std::forward<F>(f));
        {std::unique_lock<std::mutex> lock(submit_mutex);
         if(submit_queue.size()>=submit_depth){++submit_backpressure;submit_space.wait(lock,[&]{return submit_queue.size()<submit_depth;});}
         submit_queue.push_back(std::move(task));++submit_tasks;submit_max_queue=std::max<uint64_t>(submit_max_queue,submit_queue.size());}
        submit_ready.notify_one();
    }
    // Barrier reasons: 0 other, 1 readback Map, 2 capture boundary, 3 zpass,
    // 4 GPU hand-off, 5 sync.
    uint64_t barrier_by_reason[6]{},barrier_waits_by_reason[6]{};
    void barrier(unsigned reason=0) {
        if(!submit_threaded)return;
        std::unique_lock<std::mutex> lock(submit_mutex);++submit_barriers;++barrier_by_reason[reason];
        if(submit_queue.empty()&&!submit_busy)return;
        ++submit_barrier_waits;++barrier_waits_by_reason[reason];Timer timing(submit_barrier_ms,true);
        submit_idle.wait(lock,[&]{return submit_queue.empty()&&!submit_busy;});
    }
    void submit_loop() {
        for(;;) {
            std::unique_ptr<Task> task;
            {std::unique_lock<std::mutex> lock(submit_mutex);
             if(report_jobs.empty())submit_ready.wait(lock,[&]{return submit_stop||!submit_queue.empty();});
             else while(!submit_stop&&submit_queue.empty()) {
                 // Pending reports: poll their queries while the queue is empty.
                 submit_ready.wait_for(lock,std::chrono::microseconds(200));
                 if(submit_queue.empty()){
                     lock.unlock();poll_reports();lock.lock();
                     if(report_jobs.empty())submit_ready.wait(lock,[&]{return submit_stop||!submit_queue.empty();});
                 }
             }
             if(submit_queue.empty())return;
             task=std::move(submit_queue.front());submit_queue.pop_front();submit_busy=true;}
            submit_space.notify_one();
            // Test control: hold each task so any missing barrier shows as a
            // wrong pixel or a guest-visible value read too early.
            if(submit_test_delay_us)std::this_thread::sleep_for(std::chrono::microseconds(submit_test_delay_us));
            task->run();task.reset();
            if(!report_jobs.empty())poll_reports();
            {std::lock_guard<std::mutex> lock(submit_mutex);submit_busy=false;}
            submit_idle.notify_all();
        }
    }
    void start_submit() {
        const char *e=std::getenv("PUNISHER_SUBMIT_THREAD");
        if(!e||std::strcmp(e,"1"))return;
        ComPtr<ID3D11Device5> device5;
        if(FAILED(device.As(&device5))||FAILED(context.As(&context4))||
           FAILED(device5->CreateFence(0,D3D11_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)))||!(fence_event=CreateEventW(nullptr,FALSE,FALSE,nullptr))) {
            std::fputs("[D3D11 SUBMIT] D3D11.4 fence unavailable; single-thread submission\n",stderr);fence.Reset();context4.Reset();return;
        }
        if(const char *d=std::getenv("PUNISHER_SUBMIT_QUEUE_DEPTH")){long v=std::atol(d);if(v>=1&&v<=4096)submit_depth=size_t(v);}
        submit_threaded=true;submit_thread=std::thread([this]{SetThreadDescription(GetCurrentThread(),L"D3D11 submit");g_submit_thread_id.store(GetCurrentThreadId());submit_loop();});
        if(async_semaphores)start_publisher();
        std::fprintf(stderr,"[D3D11 SUBMIT] submit thread started (queue depth %zu, fence tickets)\n",submit_depth);
    }
    // With fence tickets, a publisher thread waits on the fence for the
    // oldest pending release and publishes as soon as the GPU completes it,
    // whatever the decode thread is doing (a long scan during loading delayed
    // publication by seconds, async_fence/packet_pool evidence). Publication
    // still runs under the renderer lock, oldest first, as publish_releases.
    std::thread publisher;HANDLE publish_wake=nullptr,publish_fence_event=nullptr;std::atomic<bool> publish_stop{false};
    uint64_t publisher_publishes=0;
    void wake_publisher(){if(publish_wake)SetEvent(publish_wake);}
    void start_publisher();
    void stop_publisher() {
        if(!publisher.joinable())return;
        publish_stop=true;SetEvent(publish_wake);publisher.join();
    }
    void stop_submit(bool join) {
        if(!submit_threaded)return;
        barrier();
        {std::lock_guard<std::mutex> lock(submit_mutex);submit_stop=true;}
        submit_ready.notify_all();
        if(join)submit_thread.join();else submit_thread.detach();
        submit_threaded=false;
    }
    void report_submit_periodic() {
        static ULONGLONG last=0;ULONGLONG now=GetTickCount64();
        if(!submit_threaded||now-last<5000)return;
        last=now;report_submit();
    }
    void report_submit() {
        if(!submit_threaded)return;
        std::fprintf(stderr,"[D3D11 SUBMIT] tasks=%llu barriers=%llu waited=%llu wait_ms=%.3f backpressure=%llu max_queue=%llu (cumulative)\n",
            submit_tasks,submit_barriers,submit_barrier_waits,submit_barrier_ms,submit_backpressure,submit_max_queue);
        std::fprintf(stderr,"[D3D11 SUBMIT] barriers(count/waited) other=%llu/%llu readback=%llu/%llu capture=%llu/%llu zpass=%llu/%llu handoff=%llu/%llu sync=%llu/%llu\n",
            barrier_by_reason[0],barrier_waits_by_reason[0],barrier_by_reason[1],barrier_waits_by_reason[1],barrier_by_reason[2],barrier_waits_by_reason[2],
            barrier_by_reason[3],barrier_waits_by_reason[3],barrier_by_reason[4],barrier_waits_by_reason[4],barrier_by_reason[5],barrier_waits_by_reason[5]);
    }
    uint64_t poll_completions(bool wait=false,uint64_t through=UINT64_MAX) {
        if(fence) {
            // Fence tickets: completed in order up to the fence's value.
            if(wait&&completion_count) {
                uint64_t last=completion_queue[(completion_head+completion_count-1)%completion_queue.size()].ticket;
                uint64_t want=std::min(through,last);
                if(fence->GetCompletedValue()<want) {
                    Timer timing(queued_wait_ms,true);++queued_waits;
#ifdef _WIN32
                    checked(fence->SetEventOnCompletion(want,fence_event),"fence wait");
                    if(WaitForSingleObject(fence_event,10000)!=WAIT_OBJECT_0)stop("queued GPU completion timeout");
#else
                    // DXVK-native cannot signal an OS event from a fence; a null
                    // event makes SetEventOnCompletion block until the value.
                    checked(fence->SetEventOnCompletion(want,nullptr),"fence wait");
#endif
                }
            }
            uint64_t done=fence->GetCompletedValue();
            while(completion_count&&completed_ticket<through&&completion_queue[completion_head].ticket<=done) {
                auto &front=completion_queue[completion_head];
                completed_work=std::max(completed_work,front.work);completed_ticket=front.ticket;
                completion_head=(completion_head+1)%completion_queue.size();--completion_count;
            }
            return completed_ticket;
        }
        while(completion_count&&completed_ticket<through) {
            auto &front=completion_queue[completion_head];BOOL ready=FALSE;HRESULT hr;
            ULONGLONG begin=GetTickCount64();
            {Timer timing(queued_wait_ms,wait);
            for(;;) {
                hr=context->GetData(front.query.Get(),&ready,sizeof ready,D3D11_ASYNC_GETDATA_DONOTFLUSH);
                if(hr!=S_FALSE||!wait)break;
                if(GetTickCount64()-begin>10000)stop("queued GPU completion timeout");
                SwitchToThread();
            }}
            checked(hr,"queued GPU completion");
            if(hr==S_FALSE)break;
            if(!ready)stop("incomplete queued GPU event");
            if(wait)++queued_waits;
            completed_work=std::max(completed_work,front.work);
            completed_ticket=front.ticket;
            completion_head=(completion_head+1)%completion_queue.size();--completion_count;
        }
        return completed_ticket;
    }
    uint64_t enqueue_completion() {
        if(!deferred_enabled)return 0;
        flush();
        // Unprotected dirty targets still need eager CPU visibility. A caller
        // receiving zero must take the ordinary synchronous path.
        for(auto &entry:targets)if(entry.second.dirty&&!(entry.second.tracked&&entry.second.blocked))return 0;
        poll_completions();
        if(completion_count==completion_queue.size())poll_completions(true,completion_queue[completion_head].ticket);
        auto &slot=completion_queue[(completion_head+completion_count)%completion_queue.size()];
        if(next_ticket==UINT64_MAX)stop("completion ticket overflow");
        if(fence) {
            slot.ticket=++next_ticket;slot.work=submitted_work;++completion_count;
            const uint64_t value=slot.ticket;
            submit([this,value]{checked(context4->Signal(fence.Get(),value),"fence signal");context->Flush();});
            return slot.ticket;
        }
        if(!slot.query){D3D11_QUERY_DESC q{D3D11_QUERY_EVENT,0};checked(device->CreateQuery(&q,&slot.query),"queued completion query");}
        slot.ticket=++next_ticket;slot.work=submitted_work;
        context->End(slot.query.Get());context->Flush();++completion_count;
        return slot.ticket;
    }
    void wait_completion(uint64_t ticket) {
        if(!ticket||ticket>next_ticket)stop("invalid completion ticket");
        poll_completions(true,ticket);
        if(completed_ticket<ticket)stop("completion queue lost ticket");
    }
    // Publish every pending release whose ticket has completed, oldest first.
    // wait=true first waits for all of them (a guest-observable ordering point).
    void publish_from(unsigned source){publish_source=source;publish_releases(false,0);publish_source=0;}
    void publish_releases(bool wait,unsigned reason) {
        if(wait&&reports_issued)wait_reports(reports_issued);
        if(pending_releases.empty())return;
        if(wait) {
            switch(reason){case 0:++release_counts.drain_method;break;case 1:++release_counts.drain_sync;break;case 2:++release_counts.drain_fallback;break;default:++release_counts.drain_shutdown;}
            if(completed_ticket<pending_releases.back().ticket){++release_counts.drain_waited;Timer timing(release_counts.drain_wait_ms,true);poll_completions(true,pending_releases.back().ticket);}
        } else poll_completions();
        ULONGLONG now=GetTickCount64();bool any=false;
        const uint64_t written=reports_written.load(std::memory_order_acquire);
        while(!pending_releases.empty()&&pending_releases.front().ticket<=completed_ticket&&pending_releases.front().reports<=written) {
            const auto &r=pending_releases.front();
            if(r.signal){if(!guest_event_signal||!guest_event_signal(r.va))++release_counts.signal_failed;++release_counts.signals_published;}
            else *reinterpret_cast<volatile uint32_t *>(guest(r.va))=r.value;
            if(now-r.taken>=release_counts.max_delay_ms) {
                release_counts.max_delay_ms=now-r.taken;release_counts.max_signal=r.signal;
                release_counts.max_source=(wait?10:0)+reason+(publish_source*100);
            }
            ++release_counts.published;pending_releases.pop_front();any=true;
        }
        // Same CPU-ownership boundary as sync(): unprotected targets may be
        // written by the guest once it observes completion.
        if(any)for(auto &entry:targets)if(!(entry.second.tracked&&entry.second.blocked))entry.second.host_validated=false;
        pending_release_count.store(pending_releases.size(),std::memory_order_release);
        pending_front_taken.store(pending_releases.empty()?0:pending_releases.front().taken,std::memory_order_relaxed);
        pending_front_reports.store(pending_releases.empty()?0:pending_releases.front().reports,std::memory_order_relaxed);
        pending_front_ticket.store(pending_releases.empty()?0:pending_releases.front().ticket,std::memory_order_release);
        if(wait&&!pending_releases.empty())stop("semaphore release lost its ticket");
    }
    // Nonzero: the release is queued behind a real GPU event. Zero: the caller
    // performs the synchronous finish and writes the value (earlier releases
    // are published first, so guest memory never sees values out of order).
    // Early publication (PUNISHER_EARLY_RELEASE). Zero: the caller takes the
    // synchronous path (an unprotected dirty target needs eager CPU visibility).
    bool early_publish() {
        flush();
        for(auto &entry:targets)if(entry.second.dirty&&!(entry.second.tracked&&entry.second.blocked)){
            ++release_counts.fallback;publish_releases(true,2);return false;}
        publish_releases(true,0); // anything queued before the option applied
        for(auto &entry:targets)if(!(entry.second.tracked&&entry.second.blocked))entry.second.host_validated=false;
        ++early_published;++release_counts.published;
        return true;
    }
    int take_release(uint32_t va,uint32_t value) {
        if(early_release){
            if(!early_publish())return 0;
            *reinterpret_cast<volatile uint32_t *>(guest(va))=value;++release_counts.taken;
            report_releases(false);return 1;
        }
        uint64_t ticket=enqueue_completion();
        if(!ticket){++release_counts.fallback;publish_releases(true,2);return 0;}
        for(auto &entry:targets)if(!(entry.second.tracked&&entry.second.blocked))entry.second.host_validated=false;
        pending_releases.push_back({ticket,va,value,GetTickCount64(),false,reports_issued});++release_counts.taken;
        pending_front_reports.store(pending_releases.front().reports,std::memory_order_relaxed);
        pending_front_taken.store(pending_releases.front().taken,std::memory_order_relaxed);
        pending_front_ticket.store(pending_releases.front().ticket,std::memory_order_release);wake_publisher();
        release_counts.max_pending=std::max<uint64_t>(release_counts.max_pending,pending_releases.size());
        publish_from(3);report_releases(false);
        return 1;
    }
    // Software method 5 (the XDK fence interrupt): the console raises it when
    // the GPU reaches it. Queue the guest event signal in the same ordered FIFO
    // behind a real GPU event, so every earlier semaphore value is written
    // first and every later one after it. Zero: caller drains and signals now.
    int defer_event(uint32_t event) {
        if(early_release){
            if(!early_publish())return 0;
            if(!guest_event_signal||!guest_event_signal(event))++release_counts.signal_failed;
            ++release_counts.signals;++release_counts.signals_published;return 1;
        }
        uint64_t ticket=enqueue_completion();
        if(!ticket){++release_counts.fallback;publish_releases(true,2);return 0;}
        pending_releases.push_back({ticket,event,0,GetTickCount64(),true,reports_issued});++release_counts.signals;
        pending_front_reports.store(pending_releases.front().reports,std::memory_order_relaxed);
        release_counts.max_pending=std::max<uint64_t>(release_counts.max_pending,pending_releases.size());
        pending_release_count.store(pending_releases.size(),std::memory_order_release);
        pending_front_taken.store(pending_releases.front().taken,std::memory_order_relaxed);
        pending_front_ticket.store(pending_releases.front().ticket,std::memory_order_release);wake_publisher();
        publish_from(3);report_releases(false);
        return 1;
    }
    void report_releases(bool final) {
        if(!async_semaphores)return;
        ULONGLONG now=GetTickCount64();
        if(!final&&now-release_report<5000)return;
        release_report=now;
        std::fprintf(stderr,"[D3D11 ASYNC SEMAPHORE] taken=%llu sync_fallback=%llu published=%llu pending=%zu max_pending=%llu max_delay_ms=%llu drains method=%llu sync=%llu fallback=%llu shutdown=%llu waited=%llu wait_ms=%.3f%s\n",
            release_counts.taken,release_counts.fallback,release_counts.published,pending_releases.size(),release_counts.max_pending,release_counts.max_delay_ms,
            release_counts.drain_method,release_counts.drain_sync,release_counts.drain_fallback,release_counts.drain_shutdown,release_counts.drain_waited,release_counts.drain_wait_ms,
            final?" (final)":" (cumulative)");
        if(async_fence)std::fprintf(stderr,"[D3D11 ASYNC FENCE] deferred=%llu signalled=%llu failed=%llu%s\n",
            release_counts.signals,release_counts.signals_published,release_counts.signal_failed,final?" (final)":" (cumulative)");
        if(publisher.joinable())std::fprintf(stderr,"[RELEASE PUBLISHER] publishes=%llu\n",publisher_publishes);
        if(gpu_present_handoff)std::fprintf(stderr,"[GPU PRESENT] handoff=%llu declined=%llu\n",handoff_frames,handoff_declined);
        std::fprintf(stderr,"[D3D11 ASYNC DIAG] max_delay_source=%llu max_delay_signal=%llu idle_calls=%llu idle_pending=%llu publisher_max_gpu_ms=%llu publisher_max_lock_ms=%llu\n",
            release_counts.max_source,release_counts.max_signal,idle_calls.load(),idle_pending.load(),
            (unsigned long long)publisher_max_gpu_ms.load(),(unsigned long long)publisher_max_lock_ms.load());
    }
    void queued_completion_stats(unsigned long long *issued,unsigned long long *done,unsigned long long *waits,double *ms) {
        *issued=next_ticket;*done=completed_ticket;*waits=queued_waits;*ms=queued_wait_ms;
    }
    void upload_stats(unsigned long long *discards,unsigned long long *appends,unsigned long long *bytes) {
        *discards=upload_discards;*appends=upload_appends;*bytes=upload_bytes;
    }
    void constant_stats(unsigned long long *uploads,unsigned long long *reuses,unsigned long long *bytes) {
        *uploads=constant_uploads;*reuses=constant_reuses;*bytes=constant_bytes;
    }
    void geometry_stats(ProbeGeometryStats *out) {
        const auto &s=geometry_cache.stats;
        *out={s.hits,s.misses,s.collisions,s.evictions,s.creations,s.compared_bytes,s.created_bytes,s.resident_bytes};
    }
    void begin_host_io(resource_alias::Range range) {
        // The global lease already blocks rearming in every renderer callback.
        // Default (PUNISHER_IO_EPOCH_PRECISE=0 restores the old bump): a guarded texture has every page
        // protected, so only an I/O range that unprotects a guarded page can
        // change one; others need no global revalidation (file streaming
        // otherwise forced every texture to be re-compared about once a frame).
        bool unprotected=false;
        if(!io_epoch_precise)++texture_epoch;
        if(private_memory)for(size_t page=size_t(range.begin/4096);page<size_t((range.end+4095)/4096);++page) {
            if(texture_pages[page]&1){texture_protect(page,page+1,PAGE_READWRITE);texture_pages[page]&=~uint8_t(1);unprotected=true;}
        }
        if(io_epoch_precise&&unprotected)++texture_epoch;
        flush();
        for(auto &entry:targets)if(resource_alias::may_overlap(target_range(entry.second),range)) {
            release_target(entry.second);entry.second.tracking_disabled=true;
        }
    }
    void retire_host_range(resource_alias::Range range) {
        exclude_texture(range,32);flush();
        for(auto &entry:targets)if(resource_alias::may_overlap(target_range(entry.second),range)) {
            release_target(entry.second);entry.second.tracking_disabled=true;
        }
    }
    ~Renderer(){
        if(publisher.joinable()){publish_stop=true;SetEvent(publish_wake);publisher.detach();}
        stop_submit(false);
        capture.shutdown(device.Get());
        // The host may already have torn down guest mappings on normal exit.
        // Never touch retired aliases from a static destructor.
        if(private_memory){void *a=nullptr,*b=nullptr;size_t bytes=0;
            if(xbox_QueryContiguousAliases(&a,&b,&bytes)&&a==physical_alias&&b==tiled_alias)shutdown();
            else UnmapViewOfFile(private_memory);
        }
    }
    void shutdown() {
        if(program_batch_enabled)std::fprintf(stderr,"[PROGRAM BATCH] appends=%llu flushes=%llu limit=%u\n",program_batch_appends,program_batch_flushes,program_batch_limit);
        capture.shutdown(device.Get());
        flush();barrier();poll_completions(true);publish_releases(false,3);report_releases(true);report_submit();
        stop_publisher();stop_submit(true);
        for(auto &entry:targets)release_target(entry.second);
        exclude_texture({});
        if(private_memory){UnmapViewOfFile(private_memory);private_memory=nullptr;}
    }
    LONG access_fault(const EXCEPTION_RECORD &e) {
        if(e.ExceptionCode!=EXCEPTION_ACCESS_VIOLATION||e.NumberParameters<2||e.ExceptionInformation[0]>1||!private_memory)
            return EXCEPTION_CONTINUE_SEARCH;
        uintptr_t address=e.ExceptionInformation[1];uint64_t offset=UINT64_MAX;
        for(auto alias:{physical_alias,tiled_alias})if(address>=uintptr_t(alias)&&address-uintptr_t(alias)<alias_bytes)offset=address-uintptr_t(alias);
        if(offset==UINT64_MAX)return EXCEPTION_CONTINUE_SEARCH;
        for(auto &entry:targets) {
            Target &t=entry.second;auto range=target_range(t);
            if(!t.tracked||!range.known||offset<range.begin||offset>=range.end)continue;
            // A stale fault may arrive after another consumer opened the views.
            if(t.blocked){flush();if(t.dirty)++access_readbacks;readback(t);protect_target(t,PAGE_READWRITE);t.host_validated=false;}
            if(e.ExceptionInformation[0])++access_writes;else ++access_reads;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        size_t page=size_t(offset/4096);
        if(texture_tracking&&e.ExceptionInformation[0]==1&&(texture_pages[page]&1)) {
            texture_protect(page,page+1,PAGE_READWRITE);texture_pages[page]&=~uint8_t(1);
            ++texture_epoch;++texture_write_faults;return EXCEPTION_CONTINUE_EXECUTION;
        }
        // An already-dispatched fault can acquire the lock after retirement.
        // Retry only pages we previously protected that are now actually RW;
        // unrelated faults and guest-requested protection failures propagate.
        MEMORY_BASIC_INFORMATION info{};
        if(offset/4096<owned_pages.size()&&(owned_pages[size_t(offset/4096)]||(texture_pages[size_t(offset/4096)]&4))&&
           VirtualQuery(reinterpret_cast<void*>(address),&info,sizeof info)&&info.State==MEM_COMMIT&&info.Protect==PAGE_READWRITE)
            return EXCEPTION_CONTINUE_EXECUTION;
        return EXCEPTION_CONTINUE_SEARCH;
    }
    Renderer() {
        if(!capture.initialize())stop("RenderDoc initialization");
        xbox_FramebufferWindowStart();
#ifndef _WIN32
        // Linux: DXVK-native's window system integration is SDL2, the window's
        // library; it asks SDL for the Vulkan instance extensions, which needs
        // SDL's video subsystem and Vulkan loader.
        if(!std::getenv("DXVK_WSI_DRIVER"))setenv("DXVK_WSI_DRIVER","SDL2",0);
        if(!SDL_WasInit(SDL_INIT_VIDEO)&&SDL_InitSubSystem(SDL_INIT_VIDEO)!=0)stop("SDL video for DXVK");
        if(SDL_Vulkan_LoadLibrary(nullptr)!=0)stop("SDL Vulkan loader for DXVK");
#endif
        ComPtr<IDXGIFactory1> factory;checked(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"DXGI factory");
        ComPtr<IDXGIAdapter1> chosen;SIZE_T memory=0;
        for(UINT i=0;;++i){ComPtr<IDXGIAdapter1> a;if(factory->EnumAdapters1(i,&a)==DXGI_ERROR_NOT_FOUND)break;
            DXGI_ADAPTER_DESC1 d{};a->GetDesc1(&d);if(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)continue;
            if(!chosen||d.DedicatedVideoMemory>memory){chosen=a;memory=d.DedicatedVideoMemory;}}
        if(!chosen)stop("no hardware adapter");
        D3D_FEATURE_LEVEL level;checked(D3D11CreateDevice(chosen.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr,0,D3D11_SDK_VERSION,&device,&level,&context),"hardware device");
        if(!gpu_timestamps.init(device.Get(),context.Get(),std::getenv("PUNISHER_GPU_TIMESTAMPS"),
            std::getenv("PUNISHER_GPU_TIMESTAMP_TRIGGER")))stop("GPU timestamp initialization");
        if(deferred_enabled){D3D11_QUERY_DESC q{D3D11_QUERY_EVENT,0};checked(device->CreateQuery(&q,&completion),"completion query");}
        if(render_scale_x>1)init_blit();
        if(deferred_enabled)start_submit();
        DXGI_ADAPTER_DESC1 info{};chosen->GetDesc1(&info);
        {   // Narrow output: on Linux a wide print to stderr is dropped once narrow text was written.
            char name[129]{};for(int i=0;i<128&&info.Description[i];++i)name[i]=info.Description[i]<128?char(info.Description[i]):'?';
            std::fprintf(stderr,"[D3D11] %s feature %X\n",name,unsigned(level));}
        ComPtr<ID3DBlob> vcode,pcode,error;
        // Diagnostic control: compare the identity-tail shortcut against the
        // original interpreter in the same executable and compiler settings.
        D3D_SHADER_MACRO shader_options[5]{};{int m=0;
            for(const char *name:{"PUNISHER_DISABLE_IDENTITY_TAIL","PUNISHER_DIAG_TRIVIAL_PS","PUNISHER_DIAG_TRIVIAL_GS"})
                if(std::getenv(name))shader_options[m++]={name,"1"};}
        const UINT strict=std::getenv("PUNISHER_DIAG_NO_IEEE")?0:D3DCOMPILE_IEEE_STRICTNESS;
        auto compile=[&](const char *entry,const char *profile,ComPtr<ID3DBlob> &code){
            HRESULT hr=shader_cache.compile(renderer_shader,sizeof renderer_shader-1,"nv2a.hlsl",
                shader_options[0].Name?shader_options:nullptr,entry,profile,
                D3DCOMPILE_OPTIMIZATION_LEVEL3|strict,&code,&error);
            if(error){std::fwrite(error->GetBufferPointer(),1,error->GetBufferSize(),stderr);error.Reset();}checked(hr,"shader compile");};
        compile("vs_main","vs_5_0",vcode);compile("ps_main","ps_5_0",pcode);
        checked(device->CreateVertexShader(vcode->GetBufferPointer(),vcode->GetBufferSize(),nullptr,&vs),"vertex shader");
        checked(device->CreatePixelShader(pcode->GetBufferPointer(),pcode->GetBufferSize(),nullptr,&ps),"pixel shader");
        ps_spec.init(device.Get(),renderer_shader,sizeof renderer_shader-1,D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_IEEE_STRICTNESS,std::getenv("PUNISHER_PS_SPEC"));
        D3D11_INPUT_ELEMENT_DESC inputs[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",5,DXGI_FORMAT_R32G32_FLOAT,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",1,DXGI_FORMAT_R32G32B32A32_FLOAT,0,44,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,60,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",1,DXGI_FORMAT_R32G32B32A32_FLOAT,0,76,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",2,DXGI_FORMAT_R32G32B32A32_FLOAT,0,92,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",3,DXGI_FORMAT_R32G32B32A32_FLOAT,0,108,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",4,DXGI_FORMAT_R32_FLOAT,0,124,D3D11_INPUT_PER_VERTEX_DATA,0}};
        checked(device->CreateInputLayout(inputs,UINT(std::size(inputs)),vcode->GetBufferPointer(),vcode->GetBufferSize(),&layout),"input layout");
        D3D11_BUFFER_DESC d{};d.ByteWidth=sizeof(Constants);d.Usage=D3D11_USAGE_DYNAMIC;d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        checked(device->CreateBuffer(&d,nullptr,&constants),"constant buffer");d.ByteWidth=vertex_capacity*sizeof(Nv2aVertex);d.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        checked(device->CreateBuffer(&d,nullptr,&vertices),"vertex buffer");
        if(std::getenv("PUNISHER_RESIDENT_PROGRAMS")||std::getenv("PUNISHER_RESIDENT_FIXED")) {
        d.ByteWidth=65536*256;checked(device->CreateBuffer(&d,nullptr,&program_vertices),"program vertices");
        d.ByteWidth=65536*4;d.BindFlags=D3D11_BIND_INDEX_BUFFER;
        checked(device->CreateBuffer(&d,nullptr,&program_indices),"program indices");
        d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.ByteWidth=192*16;
        checked(device->CreateBuffer(&d,nullptr,&program_constants),"program constants");
        d.ByteWidth=48;checked(device->CreateBuffer(&d,nullptr,&program_state),"program state");
        ComPtr<ID3DBlob> geometry;compile("resident_geometry","gs_5_0",geometry);
        checked(device->CreateGeometryShader(geometry->GetBufferPointer(),geometry->GetBufferSize(),nullptr,&program_geometry),"program geometry");
        }
        std::fputs("[SHADER CACHE] startup shaders ready\n",stderr);
        if(const char *selftest=std::getenv("PUNISHER_PS_SPEC_SELFTEST"))std::exit(ps_spec_selftest(selftest));
    }
    // PUNISHER_PS_SPEC_SELFTEST=<constants dump>: for every dumped draw state,
    // render the same random quads with the general and the specialised pixel
    // shader into a float target and compare every output bit (discarded pixels
    // keep a sentinel). Returns the process exit code: 0 when all are identical.
    int ps_spec_selftest(const char *path) {
        std::vector<Constants> states;
        if(FILE *f=std::fopen(path,"rb")){Constants c;while(std::fread(&c,sizeof c,1,f)==1)states.push_back(c);std::fclose(f);}
        if(states.empty()){std::fprintf(stderr,"[PS SPEC TEST] no states in %s\n",path);return 2;}
        if(!ps_spec.enabled())ps_spec.init(device.Get(),renderer_shader,sizeof renderer_shader-1,D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_IEEE_STRICTNESS,"sync");
        const UINT S=64;const bool mutate=std::getenv("PUNISHER_PS_SPEC_SELFTEST_MUTATE")!=nullptr; // negative control
        D3D11_TEXTURE2D_DESC td{};td.Width=td.Height=S;td.MipLevels=td.ArraySize=1;td.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;td.SampleDesc.Count=1;
        td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_RENDER_TARGET;
        ComPtr<ID3D11Texture2D> rt,staging;ComPtr<ID3D11RenderTargetView> rtv;
        checked(device->CreateTexture2D(&td,nullptr,&rt),"selftest target");checked(device->CreateRenderTargetView(rt.Get(),nullptr,&rtv),"selftest rtv");
        td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;checked(device->CreateTexture2D(&td,nullptr,&staging),"selftest staging");
        uint32_t seed=0x12345678u;auto rnd=[&]{seed=seed*1664525u+1013904223u;return seed;};
        auto uni=[&](float lo,float hi){return lo+(hi-lo)*float(rnd()>>8)/16777216.0f;};
        ComPtr<ID3D11ShaderResourceView> srv[4];ComPtr<ID3D11SamplerState> smp[2];
        for(int t=0;t<4;++t){D3D11_TEXTURE2D_DESC x{};x.Width=x.Height=16;x.MipLevels=1;x.ArraySize=6;x.Format=DXGI_FORMAT_R8G8B8A8_UNORM;x.SampleDesc.Count=1;
            x.Usage=D3D11_USAGE_DEFAULT;x.BindFlags=D3D11_BIND_SHADER_RESOURCE;std::vector<uint32_t> px(16*16*6);for(auto &v:px)v=rnd();
            D3D11_SUBRESOURCE_DATA init[6];for(int k=0;k<6;++k)init[k]={px.data()+k*256,64,0};
            ComPtr<ID3D11Texture2D> tex;checked(device->CreateTexture2D(&x,init,&tex),"selftest texture");checked(device->CreateShaderResourceView(tex.Get(),nullptr,&srv[t]),"selftest srv");}
        for(int m=0;m<2;++m){D3D11_SAMPLER_DESC sd{};sd.Filter=m?D3D11_FILTER_MIN_MAG_MIP_LINEAR:D3D11_FILTER_MIN_MAG_MIP_POINT;
            sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;sd.MaxLOD=D3D11_FLOAT32_MAX;checked(device->CreateSamplerState(&sd,&smp[m]),"selftest sampler");}
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
        ComPtr<ID3D11RasterizerState> raster;checked(device->CreateRasterizerState(&rd,&raster),"selftest raster");
        D3D11_BUFFER_DESC bd{};bd.ByteWidth=6*sizeof(Nv2aVertex);bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        ComPtr<ID3D11Buffer> vb;checked(device->CreateBuffer(&bd,nullptr,&vb),"selftest vertices");
        unsigned long long pixels=0,bit_diff=0,byte_diff=0,kept=0;size_t bad_states=0,failed=0;
        std::vector<float> ra(S*S*4),rb(S*S*4);
        auto draw=[&](ID3D11PixelShader *pixel,std::vector<float> &out){
            const float sentinel[4]={-7,-7,-7,-7};context->ClearRenderTargetView(rtv.Get(),sentinel);
            context->PSSetShader(pixel,nullptr,0);context->Draw(6,0);context->CopyResource(staging.Get(),rt.Get());
            D3D11_MAPPED_SUBRESOURCE map{};checked(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&map),"selftest readback");
            for(UINT y=0;y<S;++y)std::memcpy(out.data()+y*S*4,static_cast<char*>(map.pData)+y*map.RowPitch,S*16);context->Unmap(staging.Get(),0);};
        for(size_t i=0;i<states.size();++i){
            Constants c=states[i];c.viewport[0]=c.viewport[1]=float(S);if(c.viewport[2]==0)c.viewport[2]=1.0f/65535.0f;
            ComPtr<ID3D11PixelShader> spec;
            PsSpecKey key=ps_spec_key(c.control,c.stages,c.texture_flags,c.tests,c.misc,c.viewport[3]);
            if(mutate&&key.w[43])key.w[0]^=1; // control: changes the combiner stage count
            if(!ps_spec.compile_now(key,spec)){++failed;continue;}
            constant_valid=false;upload_constant(constants.Get(),&c,constant_snapshot,constant_valid);
            ID3D11Buffer *cb=constants.Get();context->VSSetConstantBuffers(0,1,&cb);context->PSSetConstantBuffers(0,1,&cb);
            ID3D11RenderTargetView *target=rtv.Get();context->OMSetRenderTargets(1,&target,nullptr);
            D3D11_VIEWPORT vp{0,0,float(S),float(S),0,1};context->RSSetViewports(1,&vp);context->RSSetState(raster.Get());
            context->OMSetBlendState(nullptr,nullptr,0xffffffff);context->OMSetDepthStencilState(nullptr,0);
            context->VSSetShader(vs.Get(),nullptr,0);context->GSSetShader(nullptr,nullptr,0);context->IASetInputLayout(layout.Get());
            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            UINT stride=sizeof(Nv2aVertex),offset=0;ID3D11Buffer *v=vb.Get();context->IASetVertexBuffers(0,1,&v,&stride,&offset);
            ID3D11ShaderResourceView *views[4]{srv[0].Get(),srv[1].Get(),srv[2].Get(),srv[3].Get()};context->PSSetShaderResources(0,4,views);
            bool bad=false;
            for(int pass=0;pass<8;++pass){
                ID3D11SamplerState *s4[4];for(auto &x:s4)x=smp[pass&1].Get();context->PSSetSamplers(0,4,s4);
                float corner[4][32]{};const float xy[4][2]={{-1,-1},{S+1.0f,-1},{-1,S+1.0f},{S+1.0f,S+1.0f}};
                for(int k=0;k<4;++k){float *f=corner[k];f[0]=xy[k][0];f[1]=xy[k][1];f[2]=0.5f/c.viewport[2];f[3]=uni(0.5f,2.0f);
                    f[5]=uni(0,32);f[6]=uni(0,32);for(int j=7;j<15;++j)f[j]=uni(0,1);
                    for(int t=0;t<4;++t){float *q=f+15+4*t;q[0]=uni(-1.5f,2.5f);q[1]=uni(-1.5f,2.5f);q[2]=uni(-1,1);q[3]=(pass&2)?uni(0.5f,1.5f):((pass&4)?0.0f:1.0f);}
                    f[31]=uni(0,1);}
                const int order[6]={0,1,2,2,1,3};
                D3D11_MAPPED_SUBRESOURCE map{};checked(context->Map(vb.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map),"selftest vertex upload");
                for(int k=0;k<6;++k)std::memcpy(static_cast<char*>(map.pData)+k*sizeof(Nv2aVertex),corner[order[k]],sizeof(Nv2aVertex));context->Unmap(vb.Get(),0);
                draw(ps.Get(),ra);draw(spec.Get(),rb);
                for(UINT q=0;q<S*S;++q){++pixels;if(ra[q*4]==-7.0f)++kept;
                    if(std::memcmp(&ra[q*4],&rb[q*4],16)){++bit_diff;bad=true;
                        for(int ch=0;ch<4;++ch)if(int(ra[q*4+ch]*255.0f+0.5f)!=int(rb[q*4+ch]*255.0f+0.5f)){++byte_diff;break;}}}
            }
            if(bad){++bad_states;std::fprintf(stderr,"[PS SPEC TEST] state %zu differs: control %08X %08X %08X %08X misc %u tests %u\n",i,
                c.control[0],c.control[1],c.control[2],c.control[3],c.misc[0],c.tests[0]);}
        }
        std::fprintf(stderr,"[PS SPEC TEST] states=%zu compile_failed=%zu differing_states=%zu pixels=%llu discarded=%llu bit_diff=%llu byte_diff=%llu\n",
            states.size(),failed,bad_states,pixels,kept,bit_diff,byte_diff);std::fflush(stderr);
        return failed||bad_states?1:0;
    }
    ComPtr<ID3D11VertexShader> blit_vs;ComPtr<ID3D11PixelShader> blit_up_ps,blit_down_ps;
    ComPtr<ID3D11SamplerState> blit_sampler;ComPtr<ID3D11Buffer> blit_constants;
    ComPtr<ID3D11RasterizerState> blit_raster;ComPtr<ID3D11DepthStencilState> blit_depth;ComPtr<ID3D11BlendState> blit_blend;
    void init_blit() {
        ComPtr<ID3DBlob> code,error;
        auto make=[&](const char *entry,const char *profile){
            HRESULT hr=shader_cache.compile(blit_shader,sizeof blit_shader-1,"blit.hlsl",nullptr,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,&code,&error);
            if(error){std::fwrite(error->GetBufferPointer(),1,error->GetBufferSize(),stderr);error.Reset();}checked(hr,"blit shader compile");};
        make("blit_vs","vs_5_0");checked(device->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&blit_vs),"blit vs");
        make("blit_up","ps_5_0");checked(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&blit_up_ps),"blit up");
        make("blit_down","ps_5_0");checked(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&blit_down_ps),"blit down");
        D3D11_SAMPLER_DESC s{};s.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;s.MaxLOD=D3D11_FLOAT32_MAX;
        checked(device->CreateSamplerState(&s,&blit_sampler),"blit sampler");
        D3D11_BUFFER_DESC b{};b.ByteWidth=16;b.Usage=D3D11_USAGE_DEFAULT;b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        int params[4]={int(render_scale_x),int(render_scale),0,0};D3D11_SUBRESOURCE_DATA init{params,0,0};
        checked(device->CreateBuffer(&b,&init,&blit_constants),"blit constants");
        D3D11_RASTERIZER_DESC r{};r.FillMode=D3D11_FILL_SOLID;r.CullMode=D3D11_CULL_NONE;r.DepthClipEnable=TRUE;
        checked(device->CreateRasterizerState(&r,&blit_raster),"blit raster");
        D3D11_DEPTH_STENCIL_DESC z{};checked(device->CreateDepthStencilState(&z,&blit_depth),"blit depth");
        D3D11_BLEND_DESC bl{};bl.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        checked(device->CreateBlendState(&bl,&blit_blend),"blit blend");
    }
    // A full-target resampling pass. Every pipeline state it touches is
    // captured first and restored after, so the draw path's bindings hold.
    void blit(ID3D11ShaderResourceView *source,ID3D11RenderTargetView *destination,UINT width,UINT height,bool down) {
        ComPtr<ID3D11VertexShader> old_vs;ComPtr<ID3D11PixelShader> old_ps;ComPtr<ID3D11GeometryShader> old_gs;
        ComPtr<ID3D11InputLayout> old_layout;D3D11_PRIMITIVE_TOPOLOGY old_topology;
        ComPtr<ID3D11RasterizerState> old_raster;ComPtr<ID3D11DepthStencilState> old_depth;UINT old_ref=0;
        ComPtr<ID3D11BlendState> old_blend;float old_factor[4];UINT old_mask=0;
        ComPtr<ID3D11RenderTargetView> old_rtv;ComPtr<ID3D11DepthStencilView> old_dsv;
        D3D11_VIEWPORT old_vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];UINT vps=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        D3D11_RECT old_sc[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];UINT scs=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        ComPtr<ID3D11ShaderResourceView> old_srv;ComPtr<ID3D11SamplerState> old_sampler;ComPtr<ID3D11Buffer> old_cb;
        context->VSGetShader(&old_vs,nullptr,nullptr);context->PSGetShader(&old_ps,nullptr,nullptr);context->GSGetShader(&old_gs,nullptr,nullptr);
        context->IAGetInputLayout(&old_layout);context->IAGetPrimitiveTopology(&old_topology);
        context->RSGetState(&old_raster);context->OMGetDepthStencilState(&old_depth,&old_ref);context->OMGetBlendState(&old_blend,old_factor,&old_mask);
        context->OMGetRenderTargets(1,&old_rtv,&old_dsv);context->RSGetViewports(&vps,old_vp);context->RSGetScissorRects(&scs,old_sc);
        context->PSGetShaderResources(0,1,&old_srv);context->PSGetSamplers(0,1,&old_sampler);context->PSGetConstantBuffers(0,1,&old_cb);
        ID3D11ShaderResourceView *none=nullptr;context->PSSetShaderResources(0,1,&none);
        context->OMSetRenderTargets(1,&destination,nullptr);
        D3D11_VIEWPORT vp{0,0,float(width),float(height),0,1};context->RSSetViewports(1,&vp);
        context->VSSetShader(blit_vs.Get(),nullptr,0);context->PSSetShader(down?blit_down_ps.Get():blit_up_ps.Get(),nullptr,0);context->GSSetShader(nullptr,nullptr,0);
        context->IASetInputLayout(nullptr);context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->RSSetState(blit_raster.Get());context->OMSetDepthStencilState(blit_depth.Get(),0);context->OMSetBlendState(blit_blend.Get(),nullptr,0xFFFFFFFF);
        context->PSSetShaderResources(0,1,&source);ID3D11SamplerState *sampler=blit_sampler.Get();context->PSSetSamplers(0,1,&sampler);
        ID3D11Buffer *cb=blit_constants.Get();context->PSSetConstantBuffers(0,1,&cb);
        context->Draw(3,0);
        context->PSSetShaderResources(0,1,&none);
        context->VSSetShader(old_vs.Get(),nullptr,0);context->PSSetShader(old_ps.Get(),nullptr,0);context->GSSetShader(old_gs.Get(),nullptr,0);
        context->IASetInputLayout(old_layout.Get());context->IASetPrimitiveTopology(old_topology);
        context->RSSetState(old_raster.Get());context->OMSetDepthStencilState(old_depth.Get(),old_ref);context->OMSetBlendState(old_blend.Get(),old_factor,old_mask);
        ID3D11RenderTargetView *rt=old_rtv.Get();context->OMSetRenderTargets(1,&rt,old_dsv.Get());
        if(vps)context->RSSetViewports(vps,old_vp);if(scs)context->RSSetScissorRects(scs,old_sc);
        ID3D11ShaderResourceView *srv=old_srv.Get();context->PSSetShaderResources(0,1,&srv);
        ID3D11SamplerState *smp=old_sampler.Get();context->PSSetSamplers(0,1,&smp);ID3D11Buffer *ocb=old_cb.Get();context->PSSetConstantBuffers(0,1,&ocb);
    }
    UINT upload_vertices(ID3D11Buffer* buffer,const void* source,UINT count,UINT stride,UINT capacity,UINT& used,unsigned kind) {
        PhaseTimer phase(profile);
        if(!count||count>capacity||used>capacity)stop("vertex upload range");
        // Optional driver-cost experiment: release the old vertex binding before
        // DISCARD/append, then bind the completed upload immediately before Draw.
        if(unbound_upload&&kind<2){ID3D11Buffer *none=nullptr;UINT zero=0;context->IASetVertexBuffers(0,1,&none,&zero,&zero);}
        // Never reuse a written range without DISCARD. NO_OVERWRITE only appends
        // beyond all prior draws in this backing, including earlier frames.
        if(!upload_ring||count>capacity-used)used=0;
        UINT first=used;D3D11_MAPPED_SUBRESOURCE mapped{};
        {PfbPhase pfb(1);checked(context->Map(buffer,0,first?D3D11_MAP_WRITE_NO_OVERWRITE:D3D11_MAP_WRITE_DISCARD,0,&mapped),"geometry upload map");}
        phase.lap(counts.geometry_map_ms[kind]);
        std::memcpy(static_cast<uint8_t*>(mapped.pData)+size_t(first)*stride,source,size_t(count)*stride);
        phase.lap(counts.geometry_copy_ms[kind]);
        context->Unmap(buffer,0);used+=count;
        phase.lap(counts.geometry_unmap_ms[kind]);
        if(profile){++counts.geometry_calls[kind];counts.geometry_bytes[kind]+=uint64_t(count)*stride;}
        if(first)++upload_appends;else ++upload_discards;upload_bytes+=uint64_t(count)*stride;
        return first;
    }
    template<size_t Size> void upload_constant(ID3D11Buffer *buffer,const void *data,std::array<uint8_t,Size> &snapshot,bool &valid) {
        // Only these owned constant buffers use this helper. Compare every byte;
        // GPU buffer contents remain valid across shader changes and readbacks.
        if(constant_cache&&valid&&!std::memcmp(snapshot.data(),data,Size)){++constant_reuses;return;}
        D3D11_MAPPED_SUBRESOURCE map{};checked(context->Map(buffer,0,D3D11_MAP_WRITE_DISCARD,0,&map),"constant map");
        std::memcpy(map.pData,data,Size);context->Unmap(buffer,0);
        if(constant_cache){std::memcpy(snapshot.data(),data,Size);valid=true;}
        ++constant_uploads;constant_bytes+=Size;
    }
    // One flushed draw, owned: everything the D3D11 calls need, captured on
    // the decode thread and executed in order by execute_draw (inline, or on
    // the submit thread with PUNISHER_SUBMIT_THREAD=1).
    struct DrawPacket {
        DrawState state{};bool has_depth=false;
        ComPtr<ID3D11RenderTargetView> rtv;ComPtr<ID3D11DepthStencilView> dsv;
        float vp_w=0,vp_h=0;D3D11_RECT scissor{};
        Constants c{};
        ComPtr<ID3D11ShaderResourceView> views[4];ComPtr<ID3D11SamplerState> samplers[4];
        bool zpass=false;
        std::vector<Nv2aVertex> vertices;
        // Resident program / fixed batch (raw).
        bool raw=false;int raw_kind=0; // 0 plain program constants, 1 indexed fixed, 2 indexed program
        std::vector<float> table;float constants[192][4];float geometry_state[12];
        ComPtr<ID3D11VertexShader> shader;ComPtr<ID3D11InputLayout> layout;UINT input_stride=0;
        std::vector<float> inputs;std::vector<uint32_t> indices;bool indexed=false;UINT count=0,vertex_count=0;
    };
    void flush() {
        if(queued.empty()&&!active_raw)return;
        counts.flushes++;Timer timing(counts.flush_ms,profile);PhaseTimer phase(profile);
        const auto &p=pending;Target &t=*pending_target;Depth *z=depth(p.state,t.width,t.height);
        if(t.tracked&&!t.blocked)target(p.surface);
        phase.lap(counts.flush_target_ms);

        if(p.state.cull_enable&&p.state.cull_face==0x408){queued.clear();active_raw=nullptr;owned_inputs.clear();owned_indices.clear();return;}
        ++submitted_work;
        std::unique_ptr<DrawPacket> pk=acquire_packet();
        pk->state=p;pk->has_depth=z!=nullptr;pk->rtv=t.rtv;pk->dsv=z?z->view:nullptr;
        pk->vp_w=float(t.width*render_scale_x);pk->vp_h=float(t.height*render_scale);
        D3D11_RECT scissor{LONG(p.surface.clip_x),LONG(p.surface.clip_y),LONG(p.surface.clip_x+p.surface.width),LONG(p.surface.clip_y+p.surface.height)};
        {const LONG kx=LONG(render_scale_x),k=LONG(render_scale);pk->scissor=D3D11_RECT{scissor.left*kx,scissor.top*k,scissor.right*kx,scissor.bottom*k};}
        pk->c=Constants{};Constants &c=pk->c;c.viewport[0]=float(t.width);c.viewport[1]=float(t.height);
        c.viewport[2]=((p.surface.format>>4)&15)==1?1.0f/65535.0f:1.0f/16777215.0f;c.viewport[3]=float(p.textured);
        if(p.use_rc){const auto &rc=p.combiner;c.control[0]=rc.control;c.control[1]=rc.final0;c.control[2]=rc.final1;c.control[3]=rc.stage_program;
            for(UINT i=0;i<8;++i){c.stages[i][0]=rc.color_icw[i];c.stages[i][1]=rc.alpha_icw[i];c.stages[i][2]=rc.color_ocw[i];c.stages[i][3]=rc.alpha_ocw[i];unpack(rc.factor0[i],c.factor0[i]);unpack(rc.factor1[i],c.factor1[i]);}
            unpack(rc.final_c0,c.final0);unpack(rc.final_c1,c.final1);c.misc[0]=1;c.misc[2]=rc.other_stage_input;
            std::memcpy(c.bump_matrix,rc.bump_matrix,sizeof c.bump_matrix);}
        for(UINT st=0;st<4;++st){const auto &tex=p.textures[st];
            c.texture_scale[st][2]=tex.width?1.0f/tex.width:1;c.texture_scale[st][3]=tex.height?1.0f/tex.height:1;
            c.texture_scale[st][0]=normalized(tex.color)?1:c.texture_scale[st][2];c.texture_scale[st][1]=normalized(tex.color)?1:c.texture_scale[st][3];
            c.texture_flags[st]=(tex.valid?1:0)|(tex.cube?2:0);}
        unpack(p.fog,c.fog_color);std::swap(c.fog_color[0],c.fog_color[2]);
        c.tests[0]=p.state.alpha_test_enable;c.tests[1]=p.state.alpha_func;c.tests[2]=p.state.alpha_ref;c.tests[3]=p.clip_plane;
        for(UINT i=0;i<4;++i){pk->views[i]=pending_views[i];pk->samplers[i]=pending_samplers[i];}
        pk->zpass=p.state.zpass_enable;pk->raw=false;pk->raw_kind=0;pk->indexed=false;pk->count=pk->vertex_count=0;
        if(active_raw) {
            const auto &raw=*active_raw;pk->raw=true;
            if(active_program==&indexed_fixed_program){
                if(indexed_states.empty()||indexed_states.size()>60*68*4)stop("indexed fixed state capacity");
                pk->raw_kind=1;pk->table.swap(indexed_states);
            }else if(active_program->indexed_program){
                if(program_states.empty()||program_states.size()>4*768)stop("indexed program table extent");
                pk->raw_kind=2;pk->table.swap(program_states);
            }else std::memcpy(pk->constants,raw.constants,sizeof pk->constants);
            std::memcpy(pk->geometry_state,raw.scale,16);std::memcpy(pk->geometry_state+4,raw.legacy,16);
            // Fog unit for resident_geometry.hlsl (zero unless PUNISHER_GPU_FOG).
            pk->geometry_state[8]=p.state.fog_enable?1.0f:0.0f;pk->geometry_state[9]=float(p.state.fog_mode);
            pk->geometry_state[10]=p.state.fog_param[0];pk->geometry_state[11]=p.state.fog_param[1];
            pk->shader=active_program->shader;pk->layout=active_program->layout;pk->input_stride=active_program->input_stride;
            pk->indexed=raw.indices!=nullptr;pk->count=raw.count;pk->vertex_count=raw.vertex_count;
            pk->inputs.swap(owned_inputs);if(pk->indexed)pk->indices.swap(owned_indices);
        }
        // Positive homogeneous w makes the projected triangle convex. Bound
        // all possible color writes, with a pixel margin for raster rounding.
        // Unknown/nonpositive w conservatively retains the whole clip region.
        UINT left=std::min(UINT(scissor.left),t.width),top=std::min(UINT(scissor.top),t.height);
        UINT right=std::min(UINT(scissor.right),t.width),bottom=std::min(UINT(scissor.bottom),t.height);
        float lo_x=float(right),lo_y=float(bottom),hi_x=float(left),hi_y=float(top);bool bounded=!active_raw;
        if(!full_readback && p.state.color_mask)for(const auto &v:queued) {
            if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.rhw)||v.rhw<=0){bounded=false;break;}
            lo_x=std::min(lo_x,v.x);lo_y=std::min(lo_y,v.y);hi_x=std::max(hi_x,v.x);hi_y=std::max(hi_y,v.y);
        }
        if(full_readback){left=top=0;right=t.width;bottom=t.height;}
        else if(!p.state.color_mask){left=top=0;right=bottom=1;}
        else if(bounded) {
            left=UINT(std::clamp(std::floor(lo_x)-1,float(left),float(right)));
            top=UINT(std::clamp(std::floor(lo_y)-1,float(top),float(bottom)));
            right=UINT(std::clamp(std::ceil(hi_x)+1,float(left),float(right)));
            bottom=UINT(std::clamp(std::ceil(hi_y)+1,float(top),float(bottom)));
        }
        // A one-pixel transfer also waits for real completion of depth-only
        // or wholly clipped draws; no guest semaphore is released early.
        if(left>=right||top>=bottom){left=top=0;right=bottom=1;}
        if(t.dirty){t.dirty_left=std::min(t.dirty_left,left);t.dirty_top=std::min(t.dirty_top,top);
            t.dirty_right=std::max(t.dirty_right,right);t.dirty_bottom=std::max(t.dirty_bottom,bottom);}
        else {t.dirty_left=left;t.dirty_top=top;t.dirty_right=right;t.dirty_bottom=bottom;}
        t.dirty=true;
        pk->vertices.swap(queued);queued.clear();active_raw=nullptr;owned_inputs.clear();owned_indices.clear();
        phase.lap(counts.flush_bounds_ms);
        submit([this,pk=std::move(pk)]()mutable{execute_draw(*pk);release_packet(std::move(pk));});
    }
    // Draw packets are recycled with their vectors' capacity: swapping a
    // recycled packet's buffers into the decode thread's queues means the next
    // batch fills existing storage instead of allocating and regrowing.
    // PUNISHER_PACKET_POOL=0: allocate every packet (reference for A/B).
    std::mutex packet_mutex;std::vector<std::unique_ptr<DrawPacket>> free_packets;
    bool packet_pool=!(std::getenv("PUNISHER_PACKET_POOL")&&!std::strcmp(std::getenv("PUNISHER_PACKET_POOL"),"0"));
    std::unique_ptr<DrawPacket> acquire_packet() {
        if(packet_pool){std::lock_guard<std::mutex> lock(packet_mutex);
         if(!free_packets.empty()){auto pk=std::move(free_packets.back());free_packets.pop_back();return pk;}}
        return std::make_unique<DrawPacket>();
    }
    void release_packet(std::unique_ptr<DrawPacket> pk) {
        if(!packet_pool)return;
        std::lock_guard<std::mutex> lock(packet_mutex);
        if(free_packets.size()<512)free_packets.push_back(std::move(pk));
    }
    // The D3D11 half of flush(), in the original order. Submit-side state only.
    void execute_draw(DrawPacket &pk) {
        PhaseTimer phase(profile);
        const auto &p=pk.state;
        bind_states(p,pk.has_depth);
        ID3D11ShaderResourceView *none[4]{};context->PSSetShaderResources(0,4,none);
        ID3D11RenderTargetView *rt=pk.rtv.Get();context->OMSetRenderTargets(1,&rt,pk.dsv.Get());
        D3D11_VIEWPORT vp{};vp.Width=pk.vp_w;vp.Height=pk.vp_h;vp.MaxDepth=1;context->RSSetViewports(1,&vp);
        context->RSSetScissorRects(1,&pk.scissor);
        phase.lap(counts.flush_state_ms);
        upload_constant(constants.Get(),&pk.c,constant_snapshot,constant_valid);
        phase.lap(counts.flush_constants_ms);
        ID3D11Buffer *cb=constants.Get();context->VSSetConstantBuffers(0,1,&cb);context->PSSetConstantBuffers(0,1,&cb);
        ID3D11PixelShader *pixel=nullptr;
        if(ps_spec.enabled())pixel=ps_spec.lookup(ps_spec_key(pk.c.control,pk.c.stages,pk.c.texture_flags,pk.c.tests,pk.c.misc,pk.c.viewport[3]),&pk.c,sizeof pk.c);
        context->VSSetShader(vs.Get(),nullptr,0);context->PSSetShader(pixel?pixel:ps.Get(),nullptr,0);context->IASetInputLayout(layout.Get());context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->GSSetShader(nullptr,nullptr,0);
        ID3D11ShaderResourceView *views[4];ID3D11SamplerState *samplers[4];
        for(UINT i=0;i<4;++i){views[i]=pk.views[i].Get();samplers[i]=pk.samplers[i].Get();}
        context->PSSetShaderResources(0,4,views);context->PSSetSamplers(0,4,samplers);
        UINT stride=sizeof(Nv2aVertex),offset=0;ID3D11Buffer *vb=vertices.Get();
        if(!unbound_upload)context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
        phase.lap(counts.flush_bind_ms);
        ComPtr<ID3D11Query> query;
        if(pk.zpass){D3D11_QUERY_DESC q{D3D11_QUERY_OCCLUSION,0};checked(device->CreateQuery(&q,&query),"occlusion query");context->Begin(query.Get());}
        phase.lap(counts.flush_query_ms);
        if(pk.raw) {
            if(pk.raw_kind==1){
                if(!indexed_state_buffer){D3D11_BUFFER_DESC desc{};desc.ByteWidth=60*68*16;
                    desc.Usage=D3D11_USAGE_DYNAMIC;desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;desc.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
                    checked(device->CreateBuffer(&desc,nullptr,&indexed_state_buffer),"indexed fixed state buffer");}
                D3D11_MAPPED_SUBRESOURCE map{};checked(context->Map(indexed_state_buffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map),"indexed fixed state upload");
                std::memcpy(map.pData,pk.table.data(),pk.table.size()*4);context->Unmap(indexed_state_buffer.Get(),0);
                ++indexed_fixed_flushes;indexed_fixed_state_bytes+=pk.table.size()*4;
            }else if(pk.raw_kind==2){
                if(!program_state_table){D3D11_BUFFER_DESC desc{};desc.ByteWidth=4*3072;desc.Usage=D3D11_USAGE_DYNAMIC;desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;desc.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;checked(device->CreateBuffer(&desc,nullptr,&program_state_table),"indexed program table");}
                D3D11_MAPPED_SUBRESOURCE map{};checked(context->Map(program_state_table.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map),"indexed program constants");
                std::memcpy(map.pData,pk.table.data(),pk.table.size()*4);context->Unmap(program_state_table.Get(),0);++program_batch_flushes;
            }else upload_constant(program_constants.Get(),pk.constants,program_constant_snapshot,program_constant_valid);
            upload_constant(program_state.Get(),pk.geometry_state,program_state_snapshot,program_state_valid);
            phase.lap(counts.flush_constants_ms);
            // This cursor is in bytes: successive shaders may have different
            // packed strides. Reinterpreting it as vertices could overwrite a
            // still-live range when switching to a smaller stride.
            UINT input_stride=pk.input_stride;
            UINT input_bytes=(pk.indexed?pk.vertex_count:pk.count)*input_stride;
            const uint32_t *indices=pk.indexed?pk.indices.data():nullptr;
            if(!geometry_trace.record(pk.inputs.data(),input_bytes,indices,indices?size_t(pk.count)*4:0,input_stride))stop("geometry trace output");
            auto *cached=geometry_cache_enabled?geometry_cache.find(device.Get(),pk.inputs.data(),input_bytes,
                indices,indices?size_t(pk.count)*4:0,input_stride):nullptr;
            phase.lap(counts.flush_cache_ms);
            UINT first_byte=cached?0:upload_vertices(program_vertices.Get(),pk.inputs.data(),
                input_bytes,1,65536*256,program_vertex_used,1);
            phase.lap(counts.flush_geometry_ms);
            ID3D11Buffer *vertex_constants=pk.raw_kind==1?indexed_state_buffer.Get():pk.raw_kind==2?program_state_table.Get():program_constants.Get();
            context->VSSetConstantBuffers(1,1,&vertex_constants);
            context->GSSetConstantBuffers(0,1,constants.GetAddressOf());context->GSSetConstantBuffers(2,1,program_state.GetAddressOf());
            context->VSSetShader(pk.shader.Get(),nullptr,0);context->IASetInputLayout(pk.layout.Get());
            context->GSSetShader(program_geometry.Get(),nullptr,0);
            stride=input_stride;offset=first_byte;vb=cached?cached->vertex_buffer.Get():program_vertices.Get();context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
            phase.lap(counts.flush_bind_ms);
            if(indices) {
                UINT first_index=cached?0:upload_vertices(program_indices.Get(),indices,pk.count,4,65536,program_index_used,2);
                phase.lap(counts.flush_geometry_ms);
                context->IASetIndexBuffer(cached?cached->index_buffer.Get():program_indices.Get(),DXGI_FORMAT_R32_UINT,0);
                phase.lap(counts.flush_bind_ms);
                if(!gpu_timestamps.begin(2,pk.count))stop("GPU timestamp begin");
                context->DrawIndexed(pk.count,first_index,0);
                if(!gpu_timestamps.end())stop("GPU timestamp end");gpu_timestamps.note(unsigned(pk.vp_w)<<16|unsigned(pk.vp_h),unsigned((pk.scissor.right-pk.scissor.left)<<16|(pk.scissor.bottom-pk.scissor.top)),p.use_rc?p.combiner.control:0x80000000u|p.textured,p.use_rc?p.combiner.stage_program:0);
            } else {
                if(!gpu_timestamps.begin(1,pk.count))stop("GPU timestamp begin");
                context->Draw(pk.count,0);
                if(!gpu_timestamps.end())stop("GPU timestamp end");gpu_timestamps.note(unsigned(pk.vp_w)<<16|unsigned(pk.vp_h),unsigned((pk.scissor.right-pk.scissor.left)<<16|(pk.scissor.bottom-pk.scissor.top)),p.use_rc?p.combiner.control:0x80000000u|p.textured,p.use_rc?p.combiner.stage_program:0);
            }
            phase.lap(counts.flush_draw_ms);
        }
        const auto &queued_vertices=pk.vertices;
        for(size_t begin=0;begin<queued_vertices.size();){UINT n=UINT(std::min<size_t>(vertex_capacity-vertex_capacity%3,queued_vertices.size()-begin));
            UINT capacity=vertex_capacity,*used=&vertex_used;ID3D11Buffer *ordinary=vertices.Get();
            if(sized_uploads){
                capacity=32;while(capacity<n)capacity*=2;
                auto &upload=ordinary_uploads[capacity];
                if(!upload.buffer){D3D11_BUFFER_DESC d{};d.ByteWidth=capacity*sizeof(Nv2aVertex);d.Usage=D3D11_USAGE_DYNAMIC;
                    d.BindFlags=D3D11_BIND_VERTEX_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
                    checked(device->CreateBuffer(&d,nullptr,&upload.buffer),"sized ordinary upload");}
                ordinary=upload.buffer.Get();used=&upload.used;
            }
            UINT first=upload_vertices(ordinary,queued_vertices.data()+begin,n,sizeof(Nv2aVertex),capacity,*used,0);
            phase.lap(counts.flush_geometry_ms);
            if(unbound_upload)context->IASetVertexBuffers(0,1,&ordinary,&stride,&offset);
            phase.lap(counts.flush_bind_ms);
            if(!gpu_timestamps.begin(0,n))stop("GPU timestamp begin");
            context->Draw(n,first);
            if(!gpu_timestamps.end())stop("GPU timestamp end");gpu_timestamps.note(unsigned(pk.vp_w)<<16|unsigned(pk.vp_h),unsigned((pk.scissor.right-pk.scissor.left)<<16|(pk.scissor.bottom-pk.scissor.top)),p.use_rc?p.combiner.control:0x80000000u|p.textured,p.use_rc?p.combiner.stage_program:0);
            begin+=n;phase.lap(counts.flush_draw_ms);}
        if(query){context->End(query.Get());occlusion.push_back(query);}
        phase.lap(counts.flush_query_ms);
    }
    void capture_dependent(const DrawState &state,ID3D11ShaderResourceView **views) {
        static bool captured=false;static const char *prefix=std::getenv("PUNISHER_DEPENDENT_DUMP");
        if(captured||!prefix||!state.use_rc)return;
        bool dependent=false;for(UINT st=0;st<4;++st){UINT mode=(state.combiner.stage_program>>(st*5))&31;dependent|=mode==15||mode==16;}
        if(!dependent)return;captured=true;flush();barrier();
        // Diagnostic copies observe actual GPU samples without writing guest memory.
        for(UINT st=0;st<4;++st)if(views[st]){
            ComPtr<ID3D11Resource> resource;views[st]->GetResource(&resource);
            ComPtr<ID3D11Texture2D> source;checked(resource.As(&source),"diagnostic texture");
            D3D11_TEXTURE2D_DESC d{};source->GetDesc(&d);
            d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.MiscFlags=0;
            ComPtr<ID3D11Texture2D> staging;checked(device->CreateTexture2D(&d,nullptr,&staging),"diagnostic staging");
            ++submitted_work;context->CopyResource(staging.Get(),source.Get());D3D11_MAPPED_SUBRESOURCE m{};
            checked(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&m),"diagnostic readback");
            std::string path=std::string(prefix)+"_stage"+std::to_string(st)+".bmp";
            FILE *f=std::fopen(path.c_str(),"wb");
            if(f){BITMAPFILEHEADER h{};BITMAPINFOHEADER info{};
                h.bfType=0x4D42;h.bfOffBits=sizeof h+sizeof info;h.bfSize=h.bfOffBits+d.Width*d.Height*4;
                info.biSize=sizeof info;info.biWidth=d.Width;info.biHeight=-LONG(d.Height);info.biPlanes=1;info.biBitCount=32;
                std::fwrite(&h,sizeof h,1,f);std::fwrite(&info,sizeof info,1,f);
                for(UINT y=0;y<d.Height;++y){auto row=static_cast<const uint8_t *>(m.pData)+size_t(y)*m.RowPitch;
                    if(d.Format==DXGI_FORMAT_B8G8R8A8_UNORM)std::fwrite(row,4,d.Width,f);
                    else if(d.Format==DXGI_FORMAT_B5G6R5_UNORM)for(UINT x=0;x<d.Width;++x){uint16_t v;std::memcpy(&v,row+2*x,2);
                        uint32_t c=0xFF000000|(((v>>11)*255/31)<<16)|((((v>>5)&63)*255/63)<<8)|((v&31)*255/31);std::fwrite(&c,4,1,f);}
                }std::fclose(f);
            }context->Unmap(staging.Get(),0);
            const auto &t=state.textures[st];
            std::fprintf(stderr,"[D3D11 CAPTURE] stage=%u va=%08X format=%X pitch=%u size=%ux%u GPU=%ux%u format=%u\n",st,t.offset,t.color,t.pitch,t.width,t.height,d.Width,d.Height,unsigned(d.Format));
        }
    }
    bool draw_program(const Nv2aSurface &s,const Nv2aBatch &b,const Nv2aProgramBatch &raw) {
        if(!raw.count||raw.count%3||raw.count>65532||!raw.instructions||raw.instructions>136)return false;
        if(raw.raw_inputs) {
            if(!compact_inputs||!program_batch_enabled||raw.inputs||raw.compact_inputs||raw.input_mask!=7||!raw.indices||!raw.program||!raw.constants)return false;
            if(resident_input_mask(raw.program,raw.instructions)!=7)return false;
        } else if(raw.compact_inputs) {
            if(!compact_inputs||raw.inputs)return false;
        } else if(!raw.inputs)return false;
        if(raw.indices&&(!raw.vertex_count||raw.vertex_count>65536))return false;
        if(raw.indices)for(unsigned i=0;i<raw.count;++i)if(raw.indices[i]>=raw.vertex_count)return false;
        // PUNISHER_DECODE_FAST: a program identical to the previous draw's was
        // already validated and keyed; skip both. Verify mode re-checks.
        const bool raw_layout=raw.raw_inputs!=nullptr;
        Program *cached=nullptr;
        if(decode_fast&&last_program&&last_program_raw==raw_layout&&last_program_key.size()==size_t(raw.instructions)*16&&
           !std::memcmp(last_program_key.data(),raw.program,last_program_key.size()))cached=last_program;
        for(unsigned i=0;(!cached||decode_verify)&&i<raw.instructions;++i) {
            const auto *instruction=raw.program+i*4;
            if(bool(instruction[3]&1)!=(i==raw.instructions-1) || ((instruction[1]>>21)&15)>13)return false;
            // The SDK clamps relative constant indices, while the CPU reference
            // maps out-of-range indices to c[0]. Retain CPU execution until that
            // semantic difference has an independently tested adapter.
            if((instruction[3]&2) || ((instruction[1]>>13)&255)>=192)return false;
            if(((instruction[3]>>12)&15) && (instruction[3]&(1u<<11)) && ((instruction[3]>>3)&255)>=13)return false;
        }
        if(!cached||decode_verify){
            std::string k(reinterpret_cast<const char*>(raw.program),raw.instructions*16);
            k.push_back(raw.raw_inputs?1:0);
            Program *keyed=&programs[k]; // std::map nodes are stable and never erased
            if(cached&&cached!=keyed)stop("decode fast-path mismatch: program cache");
            cached=keyed;
            if(decode_fast){last_program_key.assign(k.data(),k.size()-1);last_program_raw=raw_layout;last_program=cached;}
        }
        auto &program=*cached;
        if(!program.attempted) {
            program.raw_program=raw.raw_inputs!=nullptr;
            program.attempted=true;ComPtr<ID3DBlob> code,error;
            if(packed_inputs)program.input_mask=resident_input_mask(raw.program,raw.instructions);
            // An unused dummy lane keeps a valid layout for constant-only shaders.
            if(!program.input_mask)program.input_mask=1;
            std::string source=resident_vertex_source(raw.program,raw.instructions,program.input_mask);
            program.indexed_program=program_batch_enabled&&program.input_mask==7;
            if(program.indexed_program){
                auto patch=[&](const std::string &from,const std::string &to){auto at=source.find(from);if(at==std::string::npos||source.find(from,at+from.size())!=std::string::npos)stop("indexed program shader anchor");source.replace(at,from.size(),to);};
                patch("float4 c[192];","float4 indexedConstants[768];");
                source=std::regex_replace(source,std::regex("\\bc\\["),"indexedConstants[stateBase+");
                patch("struct VIn {","struct VIn { uint state:ATTR16;");
                patch("ResidentVertex main(VIn i) {","ResidentVertex main(VIn i) { uint stateBase=i.state*192;");
                if(program.raw_program)patch("ResidentVertex main(VIn i) { uint stateBase=i.state*192;",R"(
struct RawInput {float3 position:ATTR0;uint color:ATTR1;float2 uv:ATTR2;uint state:ATTR16;};
ResidentVertex main(RawInput raw) { VIn i;i.state=raw.state;i.v0=float4(raw.position,1);
i.v1=float4((raw.color>>16)&255,(raw.color>>8)&255,raw.color&255,raw.color>>24)/255.0;
i.v2=float4(raw.uv,0,1);uint stateBase=i.state*192;
)");
            }

            HRESULT hr=shader_cache.compile(source.data(),source.size(),"resident_program",nullptr,"main","vs_5_0",
                D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_IEEE_STRICTNESS,&code,&error);
            if(FAILED(hr)){std::fprintf(stderr,"[D3D11 RESIDENT] compile rejected; CPU fallback\n");return false;}
            checked(device->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&program.shader),"resident vertex shader");
            D3D11_INPUT_ELEMENT_DESC attrs[17]{};
            UINT count=0;
            for(UINT i=0;i<16;++i)if(program.input_mask&(1u<<i)){
                program.attributes[count]=uint8_t(i);
                attrs[count]={"ATTR",i,DXGI_FORMAT_R32G32B32A32_FLOAT,0,count*16,D3D11_INPUT_PER_VERTEX_DATA,0};++count;}
            program.input_stride=count*16;program.attribute_count=count;
            if(program.indexed_program){attrs[count]={"ATTR",16,DXGI_FORMAT_R32_UINT,0,count*16,D3D11_INPUT_PER_VERTEX_DATA,0};++count;program.input_stride+=4;}

            if(program.raw_program){
                attrs[0]={"ATTR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0};
                attrs[1]={"ATTR",1,DXGI_FORMAT_R32_UINT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0};
                attrs[2]={"ATTR",2,DXGI_FORMAT_R32G32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0};
                attrs[3]={"ATTR",16,DXGI_FORMAT_R32_UINT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0};
                count=4;program.input_stride=28;
            }
            checked(device->CreateInputLayout(attrs,count,code->GetBufferPointer(),code->GetBufferSize(),&program.layout),"resident input layout");
        }
        if(!program.shader)return false;
        // The compiled layout is keyed by every program byte. Check the claimed
        // layout before reading any input or changing queued render state.
        if(raw.compact_inputs&&raw.input_mask!=program.input_mask)return false;
        if(program.indexed_program)return queue_indexed_program(s,b,raw,program);
        return queue_resident(s,b,raw,program);
    }
    bool queue_indexed_program(const Nv2aSurface &s,const Nv2aBatch &b,const Nv2aProgramBatch &raw,Program &program){
        const unsigned lanes=program.raw_program?7:13;
        const unsigned input_count=raw.indices?raw.vertex_count:raw.count;
        if(!queued.empty()||(active_raw&&(active_program!=&program||
            std::memcmp(owned_raw.scale,raw.scale,16)||std::memcmp(owned_raw.legacy,raw.legacy,16)||
            owned_inputs.size()/lanes+input_count>65536||owned_indices.size()+raw.count>65532||
            (program_states.size()/768>=program_batch_limit&&std::memcmp(program_states.data()+program_states.size()-768,raw.constants,3072)))))flush();
        // Includes target ownership, texture bytes/palettes and all pixel state.
        // It can flush; do not append any new owned data until validation ends.
        draw(s,b,true);
        if(!active_raw){program_states.clear();owned_raw=raw;owned_raw.program=nullptr;owned_raw.raw_inputs=nullptr;owned_raw.inputs=nullptr;owned_raw.compact_inputs=nullptr;owned_raw.constants=owned_constants;}
        else ++program_batch_appends;
        const float *constants=&raw.constants[0][0];
        if(program_states.empty()||std::memcmp(program_states.data()+program_states.size()-768,constants,3072))program_states.insert(program_states.end(),constants,constants+768);
        uint32_t state=uint32_t(program_states.size()/768-1),base=uint32_t(owned_inputs.size()/lanes);
        size_t start=owned_inputs.size();owned_inputs.resize(start+size_t(input_count)*lanes);
        for(unsigned v=0;v<input_count;++v){float *dst=owned_inputs.data()+start+size_t(v)*lanes;
            if(raw.raw_inputs)std::memcpy(dst,raw.raw_inputs+size_t(v)*24,24);
            else if(raw.compact_inputs)std::memcpy(dst,raw.compact_inputs+size_t(v)*12,48);
            else for(unsigned a=0;a<3;++a)std::memcpy(dst+a*4,raw.inputs[v][a],16);
            std::memcpy(dst+lanes-1,&state,4);}
        append_indices(base,raw.indices,raw.count);
        owned_raw.indices=owned_indices.data();owned_raw.count=UINT(owned_indices.size());owned_raw.vertex_count=UINT(owned_inputs.size()/lanes);
        active_program=&program;active_raw=&owned_raw;++resident_draws;resident_vertices+=raw.count;return true;
    }

    bool queue_indexed_fixed(const Nv2aSurface &s,const Nv2aBatch &b,const Nv2aFixedBatch &fixed,Program &program){
        if(!fixed.indices)return false;
        if(!queued.empty()||(active_raw&&(active_program!=&program||
            std::memcmp(owned_raw.scale,fixed.scale,16)||std::memcmp(owned_raw.legacy,fixed.legacy,16)||
            owned_inputs.size()/36+fixed.vertex_count>65536||owned_indices.size()+fixed.count>65532||
            (indexed_states.size()==60*68*4&&std::memcmp(indexed_states.data()+indexed_states.size()-68*4,fixed.constants,68*16)))))flush();
        // Preserve all normal target/texture/mutation and pixel-state checks.
        draw(s,b,true);
        bool appended=active_raw!=nullptr;
        if(!active_raw){
            indexed_states.clear();owned_raw={};
            std::memset(owned_constants,0,sizeof owned_constants);
            owned_raw.constants=owned_constants;owned_raw.input_mask=0x1ff;
            std::memcpy(owned_raw.scale,fixed.scale,16);std::memcpy(owned_raw.legacy,fixed.legacy,16);
        }
        if(indexed_states.empty()||std::memcmp(indexed_states.data()+indexed_states.size()-68*4,fixed.constants,68*16)){
            const float *state=&fixed.constants[0][0];indexed_states.insert(indexed_states.end(),state,state+68*4);
        }
        uint32_t state_index=uint32_t(indexed_states.size()/(68*4)-1),base=uint32_t(owned_inputs.size()/36);
        if(fixed.inputs){const float *first=&fixed.inputs[0][0][0];owned_inputs.insert(owned_inputs.end(),first,first+size_t(fixed.vertex_count)*36);}
        else{ // shared form (docs/VERTEX_CACHE.md): cached static lanes, this draw's position and w
            const float *first=&fixed.shared_inputs[0][0][0];owned_inputs.insert(owned_inputs.end(),first,first+size_t(fixed.vertex_count)*36);
            for(unsigned v=0;v<fixed.vertex_count;++v){float *dst=&owned_inputs[(base+v)*36];
                std::memcpy(dst,fixed.prepared[v],16);dst[11]=fixed.prepared[v][4];}
        }
        // flags.y is unused by the original fixed shader. Mutate ONLY owned data.
        for(unsigned v=0;v<fixed.vertex_count;++v)std::memcpy(&owned_inputs[(base+v)*36+33],&state_index,4);
        append_indices(base,fixed.indices,fixed.count);
        owned_raw.indices=owned_indices.data();owned_raw.count=UINT(owned_indices.size());owned_raw.vertex_count=UINT(owned_inputs.size()/36);
        active_raw=&owned_raw;active_program=&program;
        ++resident_compact_draws;resident_input_bytes+=uint64_t(fixed.vertex_count)*144;
        resident_full_input_bytes+=uint64_t(fixed.vertex_count)*256;++resident_draws;resident_vertices+=fixed.count;
        ++fixed_draws;fixed_vertices+=fixed.vertex_count;indexed_fixed_appends+=appended;return true;
    }

    std::vector<float> shared_assembled;
    // The shared form's lanes as one input array (docs/VERTEX_CACHE.md).
    const float (*assemble_shared(const Nv2aFixedBatch &fixed))[9][4] {
        shared_assembled.resize(size_t(fixed.vertex_count)*36);
        std::memcpy(shared_assembled.data(),fixed.shared_inputs,size_t(fixed.vertex_count)*144);
        for(unsigned v=0;v<fixed.vertex_count;++v){float *dst=&shared_assembled[size_t(v)*36];
            std::memcpy(dst,fixed.prepared[v],16);dst[11]=fixed.prepared[v][4];}
        return reinterpret_cast<const float (*)[9][4]>(shared_assembled.data());
    }
    bool draw_fixed(const Nv2aSurface &s,const Nv2aBatch &b,const Nv2aFixedBatch &given) {
        const bool shared=given.shared_inputs&&given.prepared&&given.indices;
        if(!given.inputs&&!shared)return false;
        Nv2aFixedBatch fixed=given;
        if(shared&&given.inputs){ // verify mode: the shared form must equal the full path's inputs
            if(std::memcmp(assemble_shared(given),given.inputs,size_t(given.vertex_count)*144))stop("fixed vertex cache: shared inputs differ");
            fixed.shared_inputs=nullptr;fixed.prepared=nullptr;
        }else if(shared&&!indexed_fixed_enabled)fixed.inputs=assemble_shared(given);
        if(!fixed.count||fixed.count%3||fixed.count>65532||!fixed.constants)return false;
        if(fixed.indices&&(!fixed.vertex_count||fixed.vertex_count>65536))return false;
        if(fixed.indices)for(unsigned i=0;i<fixed.count;++i)if(fixed.indices[i]>=fixed.vertex_count)return false;
        auto &program=indexed_fixed_enabled?indexed_fixed_program:fixed_program;
        if(!program.attempted){
            program.attempted=true;ComPtr<ID3DBlob> code,error;
            const D3D_SHADER_MACRO indexed_macros[]={{"PUNISHER_INDEXED_FIXED_STATE","1"},{nullptr,nullptr}};
            HRESULT hr=shader_cache.compile(fixed_function_source,sizeof fixed_function_source-1,"fixed_function",indexed_fixed_enabled?indexed_macros:nullptr,"main","vs_5_0",
                D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_IEEE_STRICTNESS,&code,&error);
            if(FAILED(hr)){std::fprintf(stderr,"[D3D11 FIXED] compile rejected; CPU fallback: %s\n",error?static_cast<const char*>(error->GetBufferPointer()):"");return false;}
            checked(device->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&program.shader),"fixed vertex shader");
            D3D11_INPUT_ELEMENT_DESC attrs[9]{};
            for(UINT i=0;i<9;++i)attrs[i]={"ATTR",i,DXGI_FORMAT_R32G32B32A32_FLOAT,0,i*16,D3D11_INPUT_PER_VERTEX_DATA,0};
            checked(device->CreateInputLayout(attrs,9,code->GetBufferPointer(),code->GetBufferSize(),&program.layout),"fixed input layout");
            program.input_mask=0x1ff;program.input_stride=144;program.attribute_count=9;
            std::fputs("[D3D11 FIXED] program ready\n",stderr);
        }
        if(!program.shader)return false;
        if(indexed_fixed_enabled)return queue_indexed_fixed(s,b,fixed,program);

        float constants[192][4]{};std::memcpy(constants,fixed.constants,NV2A_FIXED_CONSTANTS*16);
        Nv2aProgramBatch raw{};raw.constants=constants;raw.compact_inputs=&fixed.inputs[0][0][0];
        raw.count=fixed.count;raw.vertex_count=fixed.vertex_count;raw.indices=fixed.indices;raw.input_mask=0x1ff;
        std::memcpy(raw.scale,fixed.scale,16);std::memcpy(raw.legacy,fixed.legacy,16);
        bool accepted=queue_resident(s,b,raw,program);
        if(accepted){++fixed_draws;fixed_vertices+=fixed.vertex_count?fixed.vertex_count:fixed.count;}
        return accepted;
    }
    bool queue_resident(const Nv2aSurface &s,const Nv2aBatch &b,const Nv2aProgramBatch &raw,Program &program) {
        unsigned input_count=raw.indices?raw.vertex_count:raw.count;
        if(!queued.empty() || (active_raw && (active_program!=&program ||
            std::memcmp(owned_constants,raw.constants,sizeof owned_constants) ||
            std::memcmp(owned_raw.scale,raw.scale,16) || std::memcmp(owned_raw.legacy,raw.legacy,16) ||
            owned_inputs.size()/(active_program->input_stride/4)+input_count>65536 || owned_indices.size()+raw.count>65532)))flush();
        // Preparing textures/state can flush earlier work. Append only after it
        // finishes, so a texture upload never submits new vertices with old state.
        draw(s,b,true);
        if(!active_raw) {
            owned_raw=raw;std::memcpy(owned_constants,raw.constants,sizeof owned_constants);
            owned_raw.constants=owned_constants;owned_raw.program=nullptr;owned_raw.inputs=nullptr;owned_raw.compact_inputs=nullptr;
        }
        uint32_t base=uint32_t(owned_inputs.size()/(program.input_stride/4));
        if(raw.compact_inputs){
            owned_inputs.insert(owned_inputs.end(),raw.compact_inputs,raw.compact_inputs+size_t(input_count)*(program.input_stride/4));
        } else if(program.input_mask==0xffff){const float *first=&raw.inputs[0][0][0];
            owned_inputs.insert(owned_inputs.end(),first,first+size_t(input_count)*64);
        } else {
            size_t begin=owned_inputs.size();owned_inputs.resize(begin+size_t(input_count)*(program.input_stride/4));
            float *destination=owned_inputs.data()+begin;
            for(unsigned vertex=0;vertex<input_count;++vertex)for(unsigned attr=0;attr<program.attribute_count;++attr){
                std::memcpy(destination,raw.inputs[vertex][program.attributes[attr]],16);destination+=4;}
        }
        append_indices(base,raw.indices,raw.count);
        owned_raw.indices=owned_indices.data();owned_raw.count=uint32_t(owned_indices.size());
        owned_raw.vertex_count=uint32_t(owned_inputs.size()/(program.input_stride/4));
        active_program=&program;active_raw=&owned_raw;
        resident_compact_draws+=raw.compact_inputs!=nullptr;
        resident_input_bytes+=uint64_t(input_count)*(raw.compact_inputs?program.input_stride:256);
        resident_full_input_bytes+=uint64_t(input_count)*256;
        ++resident_draws;resident_vertices+=raw.count;return true;
    }
    void draw(const Nv2aSurface &s,const Nv2aBatch &b,bool prepare_program=false) {
        if(!prepare_program&&active_raw)flush();
        counts.draws++;
        DrawState state{};state.surface=s;state.state=*b.state;state.use_rc=b.combiner!=nullptr;state.textured=b.texture!=nullptr;
        if(b.combiner)state.combiner=*b.combiner;if(b.textures)std::memcpy(state.textures,b.textures,sizeof state.textures);
        else if(b.texture)state.textures[0]=*b.texture;
        state.clip_plane=b.clip_plane_mode;state.fog=b.fog_color;
        if((!queued.empty()||active_raw)&&std::memcmp(&state,&pending,sizeof state))flush();
        Target &rt=target(s);
        ID3D11ShaderResourceView *views[4]{};ID3D11SamplerState *sampler_states[4]{};
        // No guest code executes inside this draw. Do not reuse if sampling any
        // target could read back into a texture/palette alias during this loop.
        bool reuse=stage_reuse;
        if(reuse)for(const auto &tex:state.textures)if(tex.valid&&targets.count(tex.offset))reuse=false;
        for(UINT st=0;st<4;++st){UINT mode=state.use_rc?(state.combiner.stage_program>>(st*5))&31:(st==0&&state.textured?1:0);
            const bool dependent=mode==6||mode==15||mode==16;
            if(dependent){
                UINT input=st<2?0:(state.combiner.other_stage_input>>(16+4*(st-2)))&15;
                if(st==0||input>=st)stop("invalid dependent texture input");
                if(mode==6&&state.textures[st].cube)stop("unsupported bump cubemap");
            }
            if(mode>5 && !dependent) {
                std::fprintf(stderr,"[D3D11 STAGE] stage=%u mode=%u program=%08X color=%X address=%08X dimensions=%ux%u\n",
                    st,mode,state.combiner.stage_program,state.textures[st].color,state.textures[st].offset,state.textures[st].width,state.textures[st].height);
                stop("unsupported texture stage operation");
            }
            if((mode>=1&&mode<=3)||dependent){
                bool found=false;
                if(reuse)for(UINT previous=0;previous<st;++previous)
                    if(views[previous]&&!std::memcmp(&state.textures[previous],&state.textures[st],sizeof(Nv2aTexture))) {
                        views[st]=views[previous];found=true;++counts.reused;break;
                    }
                if(!found)views[st]=sample(state.textures[st],rt,st);
                sampler_states[st]=sampler(state.textures[st],st);}}
        capture_dependent(state,views);
        pending=state;pending_target=&rt;std::memcpy(pending_views,views,sizeof views);std::memcpy(pending_samplers,sampler_states,sizeof sampler_states);
        if(!prepare_program){queued.insert(queued.end(),b.vertices,b.vertices+b.count);if(queued.size()>=65532)flush();}
    }
    void clear(const Nv2aSurface &s,const Nv2aRenderState &original,uint32_t flags,uint32_t argb,uint32_t zstencil) {
        flush();Nv2aSurface area=s;area.clip_x=s.clear_x;area.clip_y=s.clear_y;area.width=s.clear_width;area.height=s.clear_height;
        Nv2aRenderState state=original;state.blend_enable=0;state.blend_src=1;state.blend_dst=0;state.blend_eq=0x8006;
        state.alpha_test_enable=0;state.cull_enable=0;state.zpass_enable=0;
        state.color_mask=((flags&0x10)?0x10000:0)|((flags&0x20)?0x100:0)|((flags&0x40)?1:0)|((flags&0x80)?0x1000000:0);
        state.depth_test_enable=(flags&1)!=0;state.depth_write=(flags&1)!=0;state.depth_func=0x207;
        state.stencil_enable=(flags&2)!=0;state.stencil_func=0x207;state.stencil_func_mask=state.stencil_write_mask=255;
        state.stencil_ref=zstencil&255;state.stencil_fail=state.stencil_zfail=state.stencil_zpass=0x1E01;
        float color[4];unpack(argb,color);float z=((s.format>>4)&15)==1?float(zstencil&65535):float(zstencil>>8);
        Nv2aVertex v[6]{};const UINT ix[6]={0,1,2,0,2,3};
        float x[4]={float(area.clip_x),float(area.clip_x+area.width),float(area.clip_x+area.width),float(area.clip_x)};
        float y[4]={float(area.clip_y),float(area.clip_y),float(area.clip_y+area.height),float(area.clip_y+area.height)};
        for(UINT i=0;i<6;++i){v[i].x=x[ix[i]];v[i].y=y[ix[i]];v[i].z=z;v[i].rhw=1;std::memcpy(v[i].color0,color,sizeof color);}
        Nv2aBatch batch{};batch.vertices=v;batch.count=6;batch.state=&state;draw(area,batch);flush();
    }
    uint32_t zpass(int reset) {
        flush();barrier(3);context->Flush();
        Timer timing(counts.query_ms,profile);
        for(auto &q:occlusion){UINT64 count=0;HRESULT hr;
            while((hr=context->GetData(q.Get(),&count,sizeof count,0))==S_FALSE)SwitchToThread();
            checked(hr,"occlusion result");zpass_total+=count;
        }
        occlusion.clear();uint32_t result=uint32_t(zpass_total/(uint64_t(render_scale_x)*render_scale));if(reset)zpass_total=0;return result;
    }
    resource_alias::Range target_range(const Target &t) const {
        const bool swizzled=((t.surface.format>>8)&15)==2;
        return resource_alias::contiguous(t.surface.color_va,swizzled?
            uint64_t(t.width)*t.height*t.surface.bytes_per_pixel:uint64_t(t.surface.pitch)*t.height);
    }
    bool prepare_copy(unsigned source,unsigned source_bytes,unsigned destination,unsigned destination_bytes) {
        if(!range_copy)return false;
        auto src=resource_alias::contiguous(0x80000000u+source,source_bytes);
        auto dst=resource_alias::contiguous(0x80000000u+destination,destination_bytes);
        // Reject overflow/out-of-window input without suppressing full completion.
        if(source>=0x4000000||destination>=0x4000000||!src.known||!dst.known)return false;
        ++counts.copy_boundaries;flush();
        for(auto &entry:targets) {
            Target &t=entry.second;auto range=target_range(t);
            if(resource_alias::may_overlap(range,src)||resource_alias::may_overlap(range,dst)) {
                if(t.dirty)++counts.copy_reads;
                readback(t);t.host_validated=false;
            } else if(t.dirty)++counts.copy_skipped;
            else t.host_validated=false; // retain reference checks for CPU-owned targets
        }
        return true;
    }
    void note_write(unsigned destination,unsigned bytes) {
        ++write_generation;++counts.tracked_writes;
        auto written=destination<0x4000000?resource_alias::contiguous(0x80000000u+destination,bytes):resource_alias::Range{};
        for(auto &entry:targets)if(resource_alias::may_overlap(target_range(entry.second),written)) {
            entry.second.observed_write_generation=write_generation;
            entry.second.host_validated=false;
        }
        // These are observed image writes only. Arbitrary generated/host stores
        // remain untracked, so texture comparisons are never skipped here.
    }
    // GPU present hand-off: a ring of shared keyed-mutex textures (key 0 as a
    // plain lock). The window reads the newest; this writes the oldest.
    struct SharedFrame {ComPtr<ID3D11Texture2D> texture;ComPtr<IDXGIKeyedMutex> mutex;HANDLE handle=nullptr;};
    std::array<SharedFrame,3> shared_frames;UINT shared_w=0,shared_h=0;unsigned shared_latest=0;
#ifndef _WIN32
#include "window_present_linux.inc"
#endif
    uint64_t handoff_frames=0,handoff_declined=0;
    // PUNISHER_FRAME_DUMP=<path>: write hand-off frame number
    // PUNISHER_FRAME_DUMP_AT (default 1500) at its rendered size, once.
    // Diagnostic: shows the internal resolution without a large window.
    void dump_frame(ID3D11Texture2D *source,UINT w,UINT h) {
        static const char *path=std::getenv("PUNISHER_FRAME_DUMP");
        static const uint64_t at=std::getenv("PUNISHER_FRAME_DUMP_AT")?std::strtoull(std::getenv("PUNISHER_FRAME_DUMP_AT"),nullptr,10):1500;
        // With PUNISHER_FRAME_DUMP_TRIGGER=<file>: the first frame after that
        // file exists (the benchmark's measurement trigger); re-armed when the
        // file is removed, each later dump numbered (<path>.1.bmp, ...).
        static const char *trigger=std::getenv("PUNISHER_FRAME_DUMP_TRIGGER");static bool done=false;static unsigned count=0;
        if(!path)return;
        if(trigger){if(GetFileAttributesA(trigger)==INVALID_FILE_ATTRIBUTES){done=false;return;}}
        else if(handoff_frames!=at)return;
        if(done)return;
        done=true;
        char numbered[1024];
        if(count)std::snprintf(numbered,sizeof numbered,"%s.%u.bmp",path,count);
        ++count;
        D3D11_TEXTURE2D_DESC d{};source->GetDesc(&d);d.Width=w;d.Height=h;
        d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.MiscFlags=0;
        ComPtr<ID3D11Texture2D> staging;checked(device->CreateTexture2D(&d,nullptr,&staging),"frame dump staging");
        D3D11_BOX box{0,0,0,w,h,1};context->CopySubresourceRegion(staging.Get(),0,0,0,0,source,0,&box);
        D3D11_MAPPED_SUBRESOURCE m{};checked(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&m),"frame dump map");
        FILE *f=std::fopen(count>1?numbered:path,"wb");
        if(f){BITMAPFILEHEADER bh{};BITMAPINFOHEADER info{};
            bh.bfType=0x4D42;bh.bfOffBits=sizeof bh+sizeof info;bh.bfSize=bh.bfOffBits+w*h*4;
            info.biSize=sizeof info;info.biWidth=LONG(w);info.biHeight=-LONG(h);info.biPlanes=1;info.biBitCount=32;
            std::fwrite(&bh,sizeof bh,1,f);std::fwrite(&info,sizeof info,1,f);
            for(UINT y=0;y<h;++y)std::fwrite(static_cast<const uint8_t *>(m.pData)+size_t(y)*m.RowPitch,4,w,f);
            std::fclose(f);std::fprintf(stderr,"[GPU PRESENT] dumped %ux%u frame %llu\n",w,h,(unsigned long long)at);}
        context->Unmap(staging.Get(),0);
    }
    int gpu_frame(uint32_t fb_va,uint32_t pitch,uint32_t w,uint32_t h,void **handle) {
        barrier(4);
        auto it=targets.find(fb_va);
        // Only a GPU-owned frame (dirty: the texture is newer than guest
        // memory). Anything the CPU may have written keeps the CPU copy.
        if(it==targets.end()||!it->second.dirty||!it->second.texture||it->second.surface.bytes_per_pixel!=4||
           it->second.surface.pitch!=pitch||it->second.width<w||it->second.height<h||((it->second.surface.format>>8)&15)==2||
           it->second.format!=DXGI_FORMAT_B8G8R8A8_UNORM){++handoff_declined;return 0;}
        const UINT sw=w*render_scale_x,sh=h*render_scale;
        if(shared_w!=sw||shared_h!=sh) {
            for(auto &f:shared_frames)f=SharedFrame{};
            D3D11_TEXTURE2D_DESC d{};d.Width=sw;d.Height=sh;d.MipLevels=1;d.ArraySize=1;d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
            d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
#ifdef _WIN32
            d.MiscFlags=D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX;
#else
            // Linux: the renderer presents these itself (window_present_linux.inc).
            for(auto &f:shared_frames)if(FAILED(device->CreateTexture2D(&d,nullptr,&f.texture))){
                std::fputs("[GPU PRESENT] frame creation failed; CPU frames\n",stderr);
                gpu_present_handoff=false;for(auto &g:shared_frames)g=SharedFrame{};return 0;}
            if(false)
#endif
            for(auto &f:shared_frames) {
                ComPtr<IDXGIResource> resource;
                if(FAILED(device->CreateTexture2D(&d,nullptr,&f.texture))||FAILED(f.texture.As(&f.mutex))||
                   FAILED(f.texture.As(&resource))||FAILED(resource->GetSharedHandle(&f.handle))) {
                    std::fputs("[GPU PRESENT] shared frame creation failed; CPU frames\n",stderr);
                    gpu_present_handoff=false;for(auto &g:shared_frames)g=SharedFrame{};return 0;
                }
            }
            shared_w=sw;shared_h=sh;
        }
        unsigned slot=(shared_latest+1)%shared_frames.size();
        auto &f=shared_frames[slot];
        if(f.mutex&&f.mutex->AcquireSync(0,1000)!=S_OK){++handoff_declined;return 0;}
        D3D11_BOX box{0,0,0,sw,sh,1};
        context->CopySubresourceRegion(f.texture.Get(),0,0,0,0,it->second.texture.Get(),0,&box);
        if(f.mutex)f.mutex->ReleaseSync(0);
        shared_latest=slot;++handoff_frames;*handle=f.handle?f.handle:static_cast<void*>(f.texture.Get());
        dump_frame(it->second.texture.Get(),sw,sh);
        return 1;
    }
    // PUNISHER_TARGET_AUDIT: every 5 s at a present, each colour target with
    // its CPU-visibility state and why it is not protection-tracked.
    void audit_targets() {
        static const bool on=std::getenv("PUNISHER_TARGET_AUDIT")!=nullptr;static ULONGLONG last=0;
        if(!on||GetTickCount64()-last<5000)return;
        last=GetTickCount64();
        for(auto &entry:targets) {
            const Target &t=entry.second;auto range=target_range(t);
            const char *why=t.tracked?"tracked":t.tracking_disabled?"disabled":!range.known?"unknown-range":
                (range.begin%4096||(range.end-range.begin)%4096)?"unaligned":((t.surface.format>>8)&15)==2?"swizzled":"untracked";
            if(t.tracking_disabled)for(const auto &ex:host_exclusions)if(resource_alias::may_overlap(range,ex)){why="host-excluded";break;}
            std::fprintf(stderr,"[TARGET AUDIT] va=%08X %ux%u pitch=%u fmt=%08X bytes=%llu dirty=%d blocked=%d state=%s\n",
                t.surface.color_va,t.width,t.height,t.surface.pitch,t.surface.format,(unsigned long long)(range.end-range.begin),
                int(t.dirty),int(t.blocked),why);
        }
    }
    void sync(bool present=false) {counts.syncs++;if(present)++counts.present_sync;else ++counts.execution_sync;
        if(present)audit_targets();
        if(present&&present_lag&&!reports_issued) {
            Timer timing(counts.sync_ms,profile);
            uint64_t ticket=enqueue_completion();
            if(ticket) {
                ++present_lag_syncs;
                if(present_lag_ticket)poll_completions(true,present_lag_ticket);
                present_lag_ticket=ticket;
                publish_releases(false,1);
                for(auto &entry:targets)if(!(entry.second.tracked&&entry.second.blocked))entry.second.host_validated=false;
                if(present_lag_syncs%1800==0)std::fprintf(stderr,"[D3D11 PRESENT LAG] syncs=%llu fallbacks=%llu\n",present_lag_syncs,present_lag_fallbacks);
                report();return;
            }
            ++present_lag_fallbacks;
        }
        {Timer timing(counts.sync_ms,profile);flush();barrier(5);
        poll_completions(true);publish_releases(true,1);
        // All rendering is submitted before copies; no guest memory is touched
        // until every pending copy is ordered. Keep every resource alive through Map.
        bool pending_completion=false;
        for(auto &entry:targets)if(entry.second.tracked&&entry.second.blocked&&entry.second.dirty){pending_completion=true;++deferred_completions;}
        if(pending_completion&&(completion_reference||completed_work!=submitted_work)) {
            Timer timing(completion_wait_ms,true);++completion_waits;
            // Semaphore completion is still real GPU completion, even though
            // CPU visibility will be provided at its first protected access.
            {PfbPhase pfb(2);context->End(completion.Get());context->Flush();}BOOL ready=FALSE;HRESULT hr;
            PfbPhase pfb(3);unsigned long long first_false=0,last_false=0;
            ULONGLONG begin=GetTickCount64();
            while((hr=context->GetData(completion.Get(),&ready,sizeof ready,D3D11_ASYNC_GETDATA_DONOTFLUSH))==S_FALSE){
                last_false=probe_pfb_ticks();if(!first_false)first_false=last_false;
                if(GetTickCount64()-begin>10000)stop("GPU completion timeout");SwitchToThread();}
            probe_pfb_event(7,first_false);probe_pfb_event(8,last_false);probe_pfb_event(9,probe_pfb_ticks());
            checked(hr,"GPU completion");if(!ready)stop("incomplete GPU event");
            completed_work=submitted_work;
        } else if(pending_completion)++completion_reused;
        if(batch_readback)for(auto &entry:targets)if(!(entry.second.tracked&&entry.second.blocked))queue_readback(entry.second);
        for(auto &entry:targets) {
            if(entry.second.tracked&&entry.second.blocked)continue;
            readback(entry.second,0,batch_readback);
            entry.second.host_validated=false;
        }}report();}
};
std::unique_ptr<Renderer> renderer;
void Renderer::start_publisher() {
    publish_wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);publish_fence_event=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    if(!publish_wake||!publish_fence_event)stop("publisher events");
    publisher=std::thread([this]{
        SetThreadDescription(GetCurrentThread(),L"Release publisher");
        while(!publish_stop) {
            uint64_t want=pending_front_ticket.load(std::memory_order_acquire);
            if(!want){WaitForSingleObject(publish_wake,INFINITE);continue;}
            if(fence->GetCompletedValue()<want) {
#ifdef _WIN32
                checked(fence->SetEventOnCompletion(want,publish_fence_event),"publisher fence wait");
                HANDLE events[2]={publish_fence_event,publish_wake};
                WaitForMultipleObjects(2,events,FALSE,INFINITE);
#else
                // DXVK-native: blocking fence wait (no OS event). The front only
                // advances, so waiting for this one first loses nothing.
                checked(fence->SetEventOnCompletion(want,nullptr),"publisher fence wait");
#endif
                if(fence->GetCompletedValue()<want)continue; // woken for a new front or stop
            }
            if(pending_front_reports.load(std::memory_order_relaxed)>reports_written.load(std::memory_order_acquire)){
                WaitForSingleObject(publish_wake,1);continue;}
            const ULONGLONG done=GetTickCount64(),taken=pending_front_taken.load(std::memory_order_relaxed);
            if(taken&&done>taken&&done-taken>publisher_max_gpu_ms.load())publisher_max_gpu_ms.store(done-taken);
            // try-lock: shutdown joins this thread while holding the lock.
            std::unique_lock<std::recursive_mutex> lock(renderer_mutex,std::defer_lock);
            while(!lock.try_lock()){if(publish_stop)return;SwitchToThread();}
            if(publish_stop)break;
            {const ULONGLONG held=GetTickCount64()-done;if(held>publisher_max_lock_ms.load())publisher_max_lock_ms.store(held);}
            ++publisher_publishes;publish_from(5);
            if(pending_front_ticket.load(std::memory_order_acquire)==want)SwitchToThread();
        }
    });
}
// Render worker: a CPU access the renderer services (protection fault, host
// access, host I/O) first lets the worker finish everything queued, so a
// readback sees every draw the title submitted before the access.
void worker_drain_for_cpu();
LONG CALLBACK deferred_fault(EXCEPTION_POINTERS *e){
    const auto &record=*e->ExceptionRecord;
    if(record.ExceptionCode!=EXCEPTION_ACCESS_VIOLATION||record.NumberParameters<2||record.ExceptionInformation[0]>1)
        return EXCEPTION_CONTINUE_SEARCH;
    uintptr_t address=record.ExceptionInformation[1],base=uintptr_t(xbox_GetMemoryOffset());
    if(address<base||!resource_alias::contiguous(uint32_t(address-base),1).known||address-base>UINT32_MAX)
        return EXCEPTION_CONTINUE_SEARCH;
    worker_drain_for_cpu();
    LONG handled;
    {RendererLock lock;handled=renderer?renderer->access_fault(record):EXCEPTION_CONTINUE_SEARCH;}
    std::atomic_thread_fence(std::memory_order_seq_cst);
    worker_drain_for_cpu(); // draws queued while this fault unguarded its page
    return handled;
}
void host_access(void *buffer,size_t bytes) {
    if(!bytes)return;
    uintptr_t address=reinterpret_cast<uintptr_t>(buffer),base=uintptr_t(xbox_GetMemoryOffset());
    if(address<base||address-base>UINT32_MAX)return;
    auto range=resource_alias::contiguous(uint32_t(address-base),1);
    if(!range.known)return;
    range.end=range.begin+std::min<uint64_t>(bytes,0x4000000-range.begin);
    worker_drain_for_cpu();
    RendererLock lock;
    // Exclude before materializing: recursive renderer accesses must not rearm.
    for(auto it=host_exclusions.begin();it!=host_exclusions.end();) {
        if(it->begin<=range.end&&range.begin<=it->end){range.begin=std::min(range.begin,it->begin);range.end=std::max(range.end,it->end);it=host_exclusions.erase(it);}
        else ++it;
    }
    host_exclusions.push_back(range);
    if(renderer)renderer->retire_host_range(range);
}
void host_io(void *buffer,size_t bytes,int event) {
    if(!bytes)return;
    uintptr_t address=reinterpret_cast<uintptr_t>(buffer),base=uintptr_t(xbox_GetMemoryOffset());
    if(address<base||address-base>UINT32_MAX)return;
    auto range=resource_alias::contiguous(uint32_t(address-base),1);
    if(!range.known)return;
    range.end=range.begin+std::min<uint64_t>(bytes,0x4000000-range.begin);
    size_t first=size_t(range.begin/4096),last=size_t((range.end+4095)/4096);
    worker_drain_for_cpu();
    RendererLock lock;
    if(event==1) {
        for(size_t page=first;page<last;++page){if(host_io_pages[page]==UINT32_MAX)stop("host I/O lease overflow");++host_io_pages[page];}
        if(renderer)renderer->begin_host_io(range);
    } else {
        if(event==-1)host_access(buffer,bytes); // native pending operation may still access memory
        else if(event!=0)stop("unknown host I/O event");
        for(size_t page=first;page<last;++page){if(!host_io_pages[page])stop("unbalanced host I/O lease");--host_io_pages[page];}
    }
}
Renderer &get() {if(!renderer)renderer=std::make_unique<Renderer>();return *renderer;}
void draw_callback(const Nv2aSurface *s,const Nv2aBatch *b){RendererLock lock;get().draw(*s,*b);}
int program_callback(const Nv2aSurface *s,const Nv2aBatch *b,const Nv2aProgramBatch *p){RendererLock lock;return get().draw_program(*s,*b,*p);}
int fixed_callback(const Nv2aSurface *s,const Nv2aBatch *b,const Nv2aFixedBatch *p){RendererLock lock;return get().draw_fixed(*s,*b,*p);}
void clear_callback(const Nv2aSurface *s,const Nv2aRenderState *r,uint32_t f,uint32_t c,uint32_t z){RendererLock lock;get().clear(*s,*r,f,c,z);}
void flip_callback(){RendererLock lock;if(renderer)renderer->capture_boundary();
    frame_benchmark.flip(benchmark_texture_bytes,benchmark_readback_bytes);}
void sync_callback(){RendererLock lock;if(renderer)renderer->sync();}
void present_sync_callback(){RendererLock lock;if(renderer)renderer->sync(true);}
void submit_callback(){RendererLock lock;if(renderer){renderer->flush();if(async_semaphores)renderer->publish_from(2);}}
uint32_t zpass_callback(int reset){RendererLock lock;return renderer?renderer->zpass(reset):0;}
// GET_REPORT / CLEAR_REPORT_VALUE with PUNISHER_ASYNC_REPORT=1; without the
// submit thread and asynchronous releases, the executor's synchronous write.
void report_callback(uint32_t at,uint64_t stamp,int clear){
    RendererLock lock;
    if(renderer&&renderer->async_report_ok()){renderer->report_async(at,stamp,clear);return;}
    if(clear){if(renderer)renderer->zpass(1);return;}
    uint32_t count=renderer?renderer->zpass(0):0,zero=0;uint8_t *mem=guest(at);
    std::memcpy(mem,&stamp,8);std::memcpy(mem+8,&count,4);std::memcpy(mem+12,&zero,4);
}
const Nv2aBackend backend{clear_callback,draw_callback,flip_callback};

// ---- Render worker (PUNISHER_RENDER_WORKER=1, render_worker.h) ----------------
}
namespace {
bool render_worker_enabled=false;
const bool worker_verify=std::getenv("PUNISHER_RENDER_WORKER_VERIFY")&&std::getenv("PUNISHER_RENDER_WORKER_VERIFY")[0]=='1';
render_worker::Ring *worker_ring=nullptr;
thread_local bool on_render_worker=false;
bool decoding_on_worker(){return on_render_worker;}
bool worker_compact_inputs=false,worker_program_batch=false;
std::map<std::string,int> worker_program_status; // walk thread only: 1 drawn, 0 CPU fallback
int worker_fixed_status=-1;
unsigned long long worker_unstable=0,worker_items=0,worker_waits=0,worker_learned=0,worker_kind_waits[16]{};
double worker_wait_ms=0,worker_full_ms=0;
// Walk-thread view of the worker, every 5 s: items, synchronous calls by
// kind and the time spent waiting for them and for ring space.
void worker_report(){
    static ULONGLONG last=0;ULONGLONG now=GetTickCount64();if(now-last<5000)return;last=now;
    std::fprintf(stderr,"[RENDER WORKER] items=%llu waits=%llu learned=%llu unstable=%llu sync=%llu present=%llu zpass=%llu drain=%llu copy=%llu program=%llu fixed=%llu\n",
        worker_items,worker_waits,worker_learned,worker_unstable,worker_kind_waits[render_worker::Sync],worker_kind_waits[render_worker::PresentSync],
        worker_kind_waits[render_worker::Zpass],worker_kind_waits[render_worker::DrainReleases],worker_kind_waits[render_worker::PrepareCopy]+worker_kind_waits[render_worker::NoteWrite],
        worker_kind_waits[render_worker::Program],worker_kind_waits[render_worker::Fixed]);
}

void worker_execute(render_worker::Item &it) {
    using namespace render_worker;
    RendererLock lock;
    switch(it.kind){
    case Draw:get().draw(it.s,it.b);break;
    case Clear:get().clear(it.s,it.rs,it.args[0],it.args[1],it.args[2]);break;
    case Program:case Fixed:{
        if(worker_verify&&it.expect==1&&it.fp[5]){
            uint64_t now[6];get().fingerprint(it.s,it.b,now);
            for(unsigned k=0;k<5;++k)if(now[k]!=it.fp[k]){
                static unsigned shown=0;
                if(++shown<=40){const Nv2aTexture *t=k<4&&it.b.textures?&it.b.textures[k]:it.b.texture;
                    std::fprintf(stderr,"[RENDER WORKER VERIFY] %s draw: %s %u changed (va %08X %ux%u fmt %X) target %08X\n",
                        it.kind==Program?"program":"fixed",k<4?"texture":"target",k,k<4&&t?t->offset:it.s.color_va,k<4&&t?t->width:it.s.width,k<4&&t?t->height:it.s.height,k<4&&t?t->color:it.s.format,it.s.color_va);}
            }
        }
        bool drawn=it.kind==Program?get().draw_program(it.s,it.b,it.p):get().draw_fixed(it.s,it.b,it.f);
        if(it.kind==Fixed&&it.f.owner){nv2a_fixed_release(it.f.owner);it.f.owner=nullptr;} // w_fixed's reference
        if(it.kind==Program&&it.p.owner){nv2a_fixed_release(it.p.owner);it.p.owner=nullptr;} // w_program's
        it.result=drawn?1:0;
        if(it.expect==1&&!drawn)stop("render worker: a predicted draw was rejected");
        break;}
    case Flip:if(renderer)renderer->capture_boundary();break; // frame timing: w_flip
    case Submit:if(renderer){renderer->flush();if(async_semaphores)renderer->publish_from(2);}break;
    case Sync:if(renderer)renderer->sync();break;
    case PresentSync:if(renderer)renderer->sync(true);break;
    case Zpass:it.result=renderer?int(renderer->zpass(int(it.args[0]))):0;break;
    case Release:
        // The walk's synchronous fallback, in order: finish, then write.
        if(!renderer||!renderer->take_release(it.args[0],it.args[1])){
            if(renderer)renderer->sync();
            *reinterpret_cast<volatile uint32_t *>(guest(it.args[0]))=it.args[1];
        }
        break;
    case Event:
        if(!renderer||!renderer->defer_event(it.args[0])){
            if(renderer)renderer->publish_releases(true,0);
            guest_event_signal(it.args[0]);
        }
        break;
    case DrainReleases:if(renderer)renderer->publish_releases(true,0);break;
    case PrepareCopy:it.result=renderer?renderer->prepare_copy(it.args[0],it.args[1],it.args[2],it.args[3]):0;break;
    case NoteWrite:if(renderer){renderer->note_write(it.args[0],it.args[1]);renderer->rearm_written(it.args[0],it.args[1]);}break;
    case Present:
        // The executor's flip present, in this queue's order: present sync,
        // then the window hand-off of the finished buffer.
        if(renderer)renderer->sync(true);
        if(it.args[0]){xbox_FramebufferWindowSet(it.args[0],it.args[1]);xbox_FramebufferWindowSetAA(it.args[2]);
            xbox_FramebufferWindowPresent(it.args[0],it.args[1]);}
        break;
    case Report:
        if(it.args[3]){if(renderer)renderer->zpass(1);break;}
        {   // GET_REPORT: stamp, pixel count, 0 for done -- written together.
            uint32_t count=renderer?renderer->zpass(0):0,zero=0;uint8_t *at=guest(it.args[0]);
            std::memcpy(at,&it.args[1],4);std::memcpy(at+4,&it.args[2],4);std::memcpy(at+8,&count,4);std::memcpy(at+12,&zero,4);
        }
        break;
    }
}
void worker_loop() {
    on_render_worker=true;
    auto idle=[]{
        // The walk thread's idle publication, done here while the queue is empty.
        if(async_semaphores&&pending_release_count.load(std::memory_order_acquire)){RendererLock lock;if(renderer)renderer->publish_from(1);}
    };
    for(;;){
        render_worker::Item *it=worker_ring->next(idle);
        if(!it)continue;
        worker_execute(*it);
        worker_ring->done();
    }
}
render_worker::Item &worker_slot(render_worker::Kind kind) {
    if((worker_items&4095)==0)worker_report();
    auto &it=worker_ring->reserve();
    it.kind=kind;it.expect=0;it.result=0;++worker_items;return it;
}
int worker_call(render_worker::Item &item) {
    ++worker_kind_waits[item.kind&15];
    uint64_t id=worker_ring->publish();++worker_waits;worker_ring->wait_done(id);
    return worker_ring->items[id%render_worker::Ring::N].result;
}
// PUNISHER_RENDER_WORKER_SYNC=1 (diagnostic): every call waits for the worker.
const bool worker_all_sync=std::getenv("PUNISHER_RENDER_WORKER_SYNC")&&std::getenv("PUNISHER_RENDER_WORKER_SYNC")[0]=='1';
// PUNISHER_RENDER_WORKER_SYNC_KINDS=<bitmask of render_worker::Kind> (diagnostic).
const unsigned worker_sync_kinds=std::getenv("PUNISHER_RENDER_WORKER_SYNC_KINDS")?unsigned(std::strtoul(std::getenv("PUNISHER_RENDER_WORKER_SYNC_KINDS"),nullptr,0)):0u;
void worker_post(render_worker::Item &it){if(worker_all_sync||(worker_sync_kinds>>it.kind&1u)){worker_call(it);return;}worker_ring->publish();}
// Every texture the batch can sample is guarded now (Renderer::texture_stable).
bool worker_batch_stable(const Nv2aSurface &s,const Nv2aBatch &b){
    // PUNISHER_RENDER_WORKER_GATE=0: queue every predicted draw (no guard check).
    static const bool gate=!(std::getenv("PUNISHER_RENDER_WORKER_GATE")&&std::getenv("PUNISHER_RENDER_WORKER_GATE")[0]=='0');
    if(!gate)return true;
    // No lock: the page bits are read racily (a fixed array). A fault that
    // unguards a page drains the worker before and after (deferred_fault), and
    // the caller re-checks after queuing, so a draw that saw a page guarded is
    // processed before the guest write that faulted on it proceeds.
    if(!renderer)return false;
    // Results cached against the protection generation: a "stable" answer stays
    // valid until some page loses its protection (which bumps the generation).
    struct Entry{uint64_t generation;uint32_t va,bytes;};
    static Entry surfaces[64],textures[256];
    const uint64_t generation=renderer->protection_generation.load(std::memory_order_seq_cst);
    {Entry &e=surfaces[(s.color_va>>12)&63];uint32_t key=s.pitch^(s.format<<1)^(s.clip_y+s.height);
     if(!(e.generation==generation&&e.va==s.color_va&&e.bytes==key)){
        if(!renderer->surface_stable(s))return false;
        e={generation,s.color_va,key};}}
    auto texture_ok=[&](const Nv2aTexture &t){
        if(!t.valid)return true;
        Entry &e=textures[((t.offset>>8)^t.color)&255];uint32_t key=t.width^(t.height<<12)^(t.color<<24)^t.palette^t.levels;
        if(e.generation==generation&&e.va==t.offset&&e.bytes==key)return true;
        if(!renderer->texture_stable(t))return false;
        e={generation,t.offset,key};return true;};
    if(b.textures){for(unsigned i=0;i<4;++i)if(!texture_ok(b.textures[i]))return false;}
    else if(b.texture&&!texture_ok(*b.texture))return false;
    return true;
    if(b.textures){for(unsigned i=0;i<4;++i)if(!renderer->texture_stable(b.textures[i]))return false;}
    if(b.texture&&!renderer->texture_stable(*b.texture))return false;
    return true;
}
// Queue a predicted draw: asynchronously if its textures are guarded, checked
// again after publishing (a page unguarded in between makes the walk wait).
void worker_queue_draw(render_worker::Item &it,const Nv2aBatch &b){
    if(!worker_batch_stable(it.s,b)){++worker_unstable;worker_call(it);return;}
    if(worker_all_sync||(worker_sync_kinds>>it.kind&1u)){worker_call(it);return;}
    uint64_t id=worker_ring->publish();
    std::atomic_thread_fence(std::memory_order_seq_cst);
    if(!worker_batch_stable(it.s,b)){++worker_unstable;worker_ring->wait_done(id);}
}

void worker_queue_draw(render_worker::Item &it,const Nv2aBatch &b);
void w_draw(const Nv2aSurface *s,const Nv2aBatch *b) {
    auto &it=worker_slot(render_worker::Draw);it.s=*s;render_worker::copy_batch(it,*b);
    size_t bytes=size_t(b->count)*sizeof(Nv2aVertex);
    if(it.blob.size()<bytes)it.blob.resize(bytes);
    if(bytes)std::memcpy(it.blob.data(),b->vertices,bytes);
    it.b.vertices=reinterpret_cast<const Nv2aVertex *>(it.blob.data());
    worker_queue_draw(it,*b);
}
void w_clear(const Nv2aSurface *s,const Nv2aRenderState *r,uint32_t f,uint32_t c,uint32_t z) {
    auto &it=worker_slot(render_worker::Clear);it.s=*s;it.rs=*r;it.args[0]=f;it.args[1]=c;it.args[2]=z;worker_post(it);
}
// Frame timing and the benchmark's CPU capture stay on the walk thread (the
// thread that flips), as without the worker.
void w_flip(){frame_benchmark.flip(benchmark_texture_bytes,benchmark_readback_bytes);worker_post(worker_slot(render_worker::Flip));}
void w_submit(){worker_post(worker_slot(render_worker::Submit));}
void w_sync(){worker_call(worker_slot(render_worker::Sync));}
void w_present_sync(){worker_call(worker_slot(render_worker::PresentSync));}
uint32_t w_zpass(int reset){auto &it=worker_slot(render_worker::Zpass);it.args[0]=uint32_t(reset);return uint32_t(worker_call(it));}
void w_present(uint32_t va,uint32_t pitch,uint32_t aa,int wait){
    auto &it=worker_slot(render_worker::Present);it.args[0]=va;it.args[1]=pitch;it.args[2]=aa;
    if(wait)worker_call(it);else worker_post(it);
}
void w_report(uint32_t at,uint64_t stamp,int clear){
    auto &it=worker_slot(render_worker::Report);it.args[0]=at;it.args[1]=uint32_t(stamp);it.args[2]=uint32_t(stamp>>32);it.args[3]=clear?1u:0u;
    worker_post(it);
}

template<class T> void put(render_worker::Item &it,size_t at,const T *source,size_t bytes){if(bytes)std::memcpy(it.blob.data()+at,source,bytes);}
int w_program(const Nv2aSurface *s,const Nv2aBatch *b,const Nv2aProgramBatch *p) {
    const Nv2aProgramBatch &raw=*p;
    // Draw_program's input checks, exactly; every later rejection depends only
    // on the program and its layout, learned once per key below.
    if(!raw.count||raw.count%3||raw.count>65532||!raw.instructions||raw.instructions>136||!raw.program)return 0;
    if(raw.raw_inputs){if(!worker_compact_inputs||!worker_program_batch||raw.inputs||raw.compact_inputs||raw.input_mask!=7||!raw.indices||!raw.constants)return 0;}
    else if(raw.compact_inputs){if(!worker_compact_inputs||raw.inputs)return 0;}
    else if(!raw.inputs)return 0;
    if(raw.indices&&(!raw.vertex_count||raw.vertex_count>65536))return 0;
    // An owned batch (cache hit, docs/VERTEX_CACHE.md) was built valid; draw_program checks it again.
    if(raw.indices&&!raw.owner)for(unsigned i=0;i<raw.count;++i)if(raw.indices[i]>=raw.vertex_count)return 0;
    std::string key(reinterpret_cast<const char *>(raw.program),size_t(raw.instructions)*16);
    key.push_back(char(raw.raw_inputs?2:raw.compact_inputs?1:0));
    key.append(reinterpret_cast<const char *>(&raw.input_mask),4);
    auto known=worker_program_status.find(key);
    if(known!=worker_program_status.end()&&!known->second)return 0;
    auto &it=worker_slot(render_worker::Program);it.s=*s;render_worker::copy_batch(it,*b);it.p=raw;
    const unsigned inputs=raw.indices?raw.vertex_count:raw.count,lanes=unsigned(__popcnt(raw.input_mask));
    const size_t program_bytes=size_t(raw.instructions)*16,constant_bytes=raw.constants?192*16:0,index_bytes=size_t(raw.count)*4;
    // Owned (cache hit): inputs and indices are kept by reference until the draw, not copied.
    const bool owned=raw.owner&&raw.indices;
    const size_t input_bytes=owned?0:raw.raw_inputs?size_t(inputs)*24:raw.compact_inputs?size_t(inputs)*lanes*16:size_t(inputs)*256;
    render_worker::Layout layout;
    size_t at_program=layout.add(program_bytes),at_constants=layout.add(constant_bytes),at_inputs=layout.add(input_bytes),at_indices=layout.add(raw.indices&&!owned?index_bytes:0);
    if(it.blob.size()<layout.size)it.blob.resize(layout.size);
    put(it,at_program,raw.program,program_bytes);it.p.program=reinterpret_cast<const uint32_t *>(it.blob.data()+at_program);
    if(raw.constants){put(it,at_constants,raw.constants,constant_bytes);it.p.constants=reinterpret_cast<const float (*)[4]>(it.blob.data()+at_constants);}
    if(owned)nv2a_fixed_retain(raw.owner);
    else{it.p.owner=nullptr;
    const void *source=raw.raw_inputs?static_cast<const void *>(raw.raw_inputs):raw.compact_inputs?static_cast<const void *>(raw.compact_inputs):static_cast<const void *>(raw.inputs);
    put(it,at_inputs,static_cast<const unsigned char *>(source),input_bytes);
    unsigned char *inputs_copy=it.blob.data()+at_inputs;
    if(raw.raw_inputs)it.p.raw_inputs=inputs_copy;
    else if(raw.compact_inputs)it.p.compact_inputs=reinterpret_cast<const float *>(inputs_copy);
    else it.p.inputs=reinterpret_cast<const float (*)[16][4]>(inputs_copy);
    if(raw.indices){put(it,at_indices,raw.indices,index_bytes);it.p.indices=reinterpret_cast<const uint32_t *>(it.blob.data()+at_indices);}
    }
    if(known!=worker_program_status.end()){it.expect=1;
        {static unsigned every=0;it.fp[5]=0;if(worker_verify&&(++every&7)==0){RendererLock lock;get().fingerprint(*s,*b,it.fp);it.fp[5]=1;}}
        worker_queue_draw(it,*b);
        return 1;}
    it.expect=-1;int drawn=worker_call(it);++worker_learned;
    worker_program_status.emplace(std::move(key),drawn);return drawn;
}
int w_fixed(const Nv2aSurface *s,const Nv2aBatch *b,const Nv2aFixedBatch *f) {
    const Nv2aFixedBatch &fixed=*f;
    const bool shared=fixed.shared_inputs&&fixed.prepared&&fixed.indices;
    if(!fixed.count||fixed.count%3||fixed.count>65532||!fixed.constants||(!fixed.inputs&&!shared))return 0;
    if(fixed.indices&&(!fixed.vertex_count||fixed.vertex_count>65536))return 0;
    if(fixed.indices&&!shared)for(unsigned i=0;i<fixed.count;++i)if(fixed.indices[i]>=fixed.vertex_count)return 0; // shared: built valid; draw_fixed checks again
    if(indexed_fixed_enabled&&!fixed.indices)return 0;
    if(worker_fixed_status==0)return 0;
    auto &it=worker_slot(render_worker::Fixed);it.s=*s;render_worker::copy_batch(it,*b);it.f=fixed;
    const unsigned inputs=fixed.indices?fixed.vertex_count:fixed.count;
    // Shared form: only position and w (20 bytes a vertex) are copied; the
    // cached lanes are read in place, kept alive by a reference until the draw.
    const size_t constant_bytes=NV2A_FIXED_CONSTANTS*16,input_bytes=fixed.inputs?size_t(inputs)*144:0,index_bytes=fixed.indices&&!shared?size_t(fixed.count)*4:0;
    const size_t prepared_bytes=shared?size_t(inputs)*20:0;
    render_worker::Layout layout;
    size_t at_constants=layout.add(constant_bytes),at_inputs=layout.add(input_bytes),at_indices=layout.add(index_bytes),at_prepared=layout.add(prepared_bytes);
    if(it.blob.size()<layout.size)it.blob.resize(layout.size);
    put(it,at_constants,fixed.constants,constant_bytes);it.f.constants=reinterpret_cast<const float (*)[4]>(it.blob.data()+at_constants);
    if(fixed.inputs){put(it,at_inputs,fixed.inputs,input_bytes);it.f.inputs=reinterpret_cast<const float (*)[9][4]>(it.blob.data()+at_inputs);}
    if(shared){put(it,at_prepared,fixed.prepared,prepared_bytes);it.f.prepared=reinterpret_cast<const float (*)[5]>(it.blob.data()+at_prepared);nv2a_fixed_retain(fixed.owner);}
    else{it.f.shared_inputs=nullptr;it.f.prepared=nullptr;it.f.owner=nullptr;}
    if(fixed.indices&&!shared){put(it,at_indices,fixed.indices,index_bytes);it.f.indices=reinterpret_cast<const uint32_t *>(it.blob.data()+at_indices);}
    if(worker_fixed_status==1){it.expect=1;
        {static unsigned every=0;it.fp[5]=0;if(worker_verify&&(++every&7)==0){RendererLock lock;get().fingerprint(*s,*b,it.fp);it.fp[5]=1;}}
        worker_queue_draw(it,*b);
        return 1;}
    it.expect=-1;worker_fixed_status=worker_call(it);++worker_learned;return worker_fixed_status;
}
const Nv2aBackend worker_backend{w_clear,w_draw,w_flip};
// Entry points the walk thread's hooks call (probe_graphics.c).
bool routed(){return render_worker_enabled&&!on_render_worker;}
void worker_drain_for_cpu(){
    if(!render_worker_enabled||on_render_worker||!worker_ring)return;
    uint64_t queued=worker_ring->head.load(std::memory_order_acquire);
    if(queued)worker_ring->wait_done(queued-1);
}
}
extern "C" void probe_renderer_init(void) {
    const char *mode=std::getenv("PUNISHER_RENDERER");if(!mode||std::strcmp(mode,"d3d11"))return;
    if(!std::getenv("RECOMP_STRIP_ALT_WINDING"))_putenv_s("RECOMP_STRIP_ALT_WINDING","1");
    deferred_enabled=std::getenv("PUNISHER_DEFERRED_READBACK")!=nullptr;
    if(deferred_enabled&&std::getenv("RECOMP_WATCH")){deferred_enabled=false;std::fputs("[D3D11 DEFERRED] disabled for page-watch instrumentation\n",stderr);}
    if(deferred_enabled&&!AddVectoredExceptionHandler(1,deferred_fault))stop("access handler registration");
    if(deferred_enabled)xbox_SetContiguousHostAccess(host_access);
    if(deferred_enabled&&std::getenv("PUNISHER_TEXTURE_WRITE_TRACKING"))xbox_SetContiguousHostIo(host_io);
    frame_benchmark.init();
    async_semaphores=deferred_enabled&&std::getenv("PUNISHER_ASYNC_SEMAPHORE")&&std::strcmp(std::getenv("PUNISHER_ASYNC_SEMAPHORE"),"0");
    // The render worker needs the renderer lock (deferred readback) and the
    // asynchronous release path, whose fallbacks it runs itself.
    if(const char *worker=std::getenv("PUNISHER_RENDER_WORKER");worker&&!std::strcmp(worker,"1")) {
        if(!deferred_enabled||!async_semaphores)stop("PUNISHER_RENDER_WORKER needs PUNISHER_DEFERRED_READBACK and PUNISHER_ASYNC_SEMAPHORE");
        render_worker_enabled=true;worker_ring=new render_worker::Ring();
        worker_compact_inputs=std::getenv("PUNISHER_COMPACT_INPUTS")!=nullptr;
        worker_program_batch=std::getenv("PUNISHER_PROGRAM_BATCH")!=nullptr;
        std::thread(worker_loop).detach();
        std::fputs("[RENDER WORKER] enabled: renderer calls run on their own thread\n",stderr);
    }
    if(render_worker_enabled) {
        nv2a_backend_register_with_present_sync(&worker_backend,w_present_sync);
        nv2a_backend_register_execution_callbacks(w_submit,w_sync,w_zpass);
        // PUNISHER_RENDER_WORKER_DEFER=0 (diagnostic): keep present and
        // reports synchronous.
        const char *defer=std::getenv("PUNISHER_RENDER_WORKER_DEFER");
        if(!(defer&&defer[0]=='0')){nv2a_backend_register_deferred_present(w_present);nv2a_backend_register_report(w_report);}
    } else {
        nv2a_backend_register_with_present_sync(&backend,present_sync_callback);
        nv2a_backend_register_execution_callbacks(submit_callback,sync_callback,zpass_callback);
        if(const char *r=std::getenv("PUNISHER_ASYNC_REPORT");r&&!std::strcmp(r,"1")){
            nv2a_backend_register_report(report_callback);
            std::fputs("[D3D11 ASYNC REPORT] enabled: GET_REPORT is written once its occlusion queries complete\n",stderr);}
    }
    if(const char *scale=std::getenv("PUNISHER_RENDER_SCALE")) {
        int value=std::atoi(scale);
        if(value<1||value>4||std::strlen(scale)!=1)stop("PUNISHER_RENDER_SCALE must be 1-4");
        render_scale=UINT(value);
        render_scale_x=render_scale;
    }
    if(const char *wide=std::getenv("PUNISHER_WIDESCREEN");wide&&!std::strcmp(wide,"32:9")&&
       !(std::getenv("PUNISHER_RENDER_WIDE")&&std::getenv("PUNISHER_RENDER_WIDE")[0]=='0'))render_scale_x=render_scale*2;
    if(render_scale_x>1)std::fprintf(stderr,"[D3D11] render scale %ux%u: targets at %ux the guest width and %ux its height\n",
        render_scale_x,render_scale,render_scale_x,render_scale);
    gpu_present_handoff=std::getenv("PUNISHER_GPU_PRESENT")&&std::strcmp(std::getenv("PUNISHER_GPU_PRESENT"),"0");
    if(gpu_present_handoff)std::fputs("[GPU PRESENT] enabled: GPU-owned front buffers go to the window as shared textures\n",stderr);
#ifndef _WIN32
    // Linux: the renderer presents to the SDL window itself (window_present_linux.inc).
    if(gpu_present_handoff) {
        // Weak: renderer tests link without the framework's window.
        extern int (*g_fb_sdl_gpu_present)(SDL_Window*,const void*,uint32_t,uint32_t,uint32_t,int) __attribute__((weak));
        if(&g_fb_sdl_gpu_present)g_fb_sdl_gpu_present=punisher_renderer_window_present;
    }
#endif
    async_fence=async_semaphores&&std::getenv("PUNISHER_ASYNC_FENCE")&&std::strcmp(std::getenv("PUNISHER_ASYNC_FENCE"),"0");
    if(async_fence)std::fputs("[D3D11 ASYNC FENCE] enabled: method-5 fence signals follow their GPU completion ticket\n",stderr);
    early_release=async_semaphores&&std::getenv("PUNISHER_EARLY_RELEASE")&&!std::strcmp(std::getenv("PUNISHER_EARLY_RELEASE"),"1");
    if(early_release)std::fputs("[D3D11 EARLY RELEASE] enabled: releases publish once the renderer has consumed earlier work\n",stderr);
    if(async_semaphores) {
        std::fputs("[D3D11 ASYNC SEMAPHORE] enabled: releases publish after their GPU completion ticket\n",stderr);
    }
    const char *resident=std::getenv("PUNISHER_RESIDENT_PROGRAMS");
    if(resident&&resident[0]=='1'){
        if(std::getenv("PUNISHER_COMPACT_INPUTS")){
            nv2a_backend_register_compact_program_callback(render_worker_enabled?w_program:program_callback);
            std::fputs("[D3D11 COMPACT] executor compact input capability registered\n",stderr);
        }
        else nv2a_backend_register_program_callback(render_worker_enabled?w_program:program_callback);
    }
    const char *fixed=std::getenv("PUNISHER_RESIDENT_FIXED");
    if(fixed&&fixed[0]=='1'){
        const char *trial=std::getenv("PUNISHER_FIXED_STATE_BATCHES");
        indexed_fixed_enabled=trial&&trial[0]=='1';
        nv2a_backend_register_fixed_callback(render_worker_enabled?w_fixed:fixed_callback,indexed_fixed_enabled?0:256);
        std::fprintf(stderr,"[INDEXED FIXED] enabled=%d capacity=60\n",int(indexed_fixed_enabled));
        // Fixed vertex cache hits hand over their cached lanes in place (docs/VERTEX_CACHE.md);
        // PUNISHER_FIXED_SHARED=0 copies every lane again.
        {const char *v=std::getenv("PUNISHER_FIXED_SHARED");nv2a_backend_register_fixed_shared(!(v&&v[0]=='0'));}
    }
    // PUNISHER_GPU_FOG=1: fogged batches stay on the resident (GPU) paths;
    // resident_geometry.hlsl applies the executor's fog_factor().
    if(const char *fog=std::getenv("PUNISHER_GPU_FOG");fog&&!std::strcmp(fog,"1")){
        nv2a_backend_set_gpu_fog(1);std::fputs("[D3D11 GPU FOG] enabled: fogged batches use the resident paths\n",stderr);}
    std::fputs("[D3D11] experimental hardware renderer registered\n",stderr);
}

extern "C" int probe_renderer_prepare_copy(unsigned source,unsigned source_bytes,unsigned destination,unsigned destination_bytes) {
    if(routed()){auto &it=worker_slot(render_worker::PrepareCopy);it.args[0]=source;it.args[1]=source_bytes;it.args[2]=destination;it.args[3]=destination_bytes;return worker_call(it);}
    RendererLock lock;return renderer?renderer->prepare_copy(source,source_bytes,destination,destination_bytes):0;
}
extern "C" void probe_renderer_note_write(unsigned destination,unsigned bytes) {
    if(routed()){auto &it=worker_slot(render_worker::NoteWrite);it.args[0]=destination;it.args[1]=bytes;worker_call(it);return;}
    RendererLock lock;if(renderer)renderer->note_write(destination,bytes);
}

extern "C" void probe_renderer_shutdown(void){RendererLock lock;if(renderer){renderer->shutdown();renderer.reset();}}

extern "C" void probe_renderer_completion_stats(unsigned long long *waits,unsigned long long *reused,double *ms) {
    RendererLock lock;*waits=*reused=0;*ms=0;if(renderer)renderer->completion_stats(waits,reused,ms);
}

extern "C" void probe_renderer_texture_stats(unsigned long long *skipped,unsigned long long *faults) {
    RendererLock lock;*skipped=*faults=0;if(renderer)renderer->texture_stats(skipped,faults);
}
extern "C" void probe_renderer_upload_stats(unsigned long long *discards,unsigned long long *appends,unsigned long long *bytes) {
    RendererLock lock;*discards=*appends=*bytes=0;if(renderer)renderer->upload_stats(discards,appends,bytes);
}
extern "C" void probe_renderer_constant_stats(unsigned long long *uploads,unsigned long long *reuses,unsigned long long *bytes) {
    RendererLock lock;*uploads=*reuses=*bytes=0;if(renderer)renderer->constant_stats(uploads,reuses,bytes);
}
extern "C" void probe_renderer_geometry_stats(ProbeGeometryStats *out) {
    RendererLock lock;*out={};if(renderer)renderer->geometry_stats(out);
}
extern "C" unsigned long long probe_renderer_enqueue_completion(void) {
    RendererLock lock;return renderer?renderer->enqueue_completion():0;
}
extern "C" int probe_renderer_take_release(uint32_t va,uint32_t value) {
    if(!async_semaphores)return 0;
    if(routed()){auto &it=worker_slot(render_worker::Release);it.args[0]=va;it.args[1]=value;worker_post(it);return 1;}
    RendererLock lock;return renderer?renderer->take_release(va,value):0;
}
extern "C" void probe_renderer_idle(void) {
    ++idle_calls;
    if(routed())return; // the worker publishes while its queue is empty
    if(!async_semaphores||!pending_release_count.load(std::memory_order_acquire))return;
    ++idle_pending;RendererLock lock;if(renderer)renderer->publish_from(1);
}
extern "C" int probe_renderer_async_fence(void) {return async_fence&&guest_event_signal?1:0;}
extern "C" int probe_renderer_gpu_frame(unsigned int fb_va,unsigned int pitch,unsigned int width,unsigned int height,void **handle) {
    if(!gpu_present_handoff)return 0;
    RendererLock lock;return renderer?renderer->gpu_frame(fb_va,pitch,width,height,handle):0;
}
extern "C" void probe_renderer_set_event_signal(int (*signal)(unsigned int)) {guest_event_signal=signal;}
#ifndef _WIN32
// Linux: the SDL window's GPU presenter hook (framework patch sdl-gpu-presenter-hook).
extern "C" int punisher_renderer_window_present(SDL_Window *window,const void *pixels,uint32_t bpp,uint32_t width,uint32_t height,int vsync) {
    RendererLock lock;return renderer?renderer->window_present(window,pixels,bpp,width,height,vsync):0;
}
#endif
extern "C" int probe_renderer_defer_event(unsigned int event) {
    if(!async_fence||!guest_event_signal)return 0;
    if(routed()){auto &it=worker_slot(render_worker::Event);it.args[0]=event;worker_post(it);return 1;}
    RendererLock lock;return renderer?renderer->defer_event(event):0;
}
// Non-blocking publication from inside long pushbuffer scans (the device
// poller's idle hook does not run until a scan returns). At most once per
// millisecond tick; free when nothing is queued.
extern "C" void probe_renderer_poll_releases(void) {
    if(routed())return; // the worker publishes while its queue is empty
    if(!async_semaphores||!pending_release_count.load(std::memory_order_acquire))return;
    static ULONGLONG last=0;ULONGLONG now=GetTickCount64();
    if(now==last)return;
    last=now;RendererLock lock;if(renderer)renderer->publish_from(4);
}
extern "C" void probe_renderer_drain_releases(void) {
    // Releases may still be queued for the worker: drain through it, always.
    if(routed()){worker_call(worker_slot(render_worker::DrainReleases));return;}
    if(!async_semaphores||!pending_release_count.load(std::memory_order_acquire))return;
    RendererLock lock;if(renderer)renderer->publish_releases(true,0);
}
extern "C" unsigned long long probe_renderer_poll_completion(void) {
    RendererLock lock;return renderer?renderer->poll_completions():0;
}
extern "C" void probe_renderer_wait_completion(unsigned long long ticket) {
    RendererLock lock;if(!renderer)stop("completion wait without renderer");renderer->wait_completion(ticket);
}
extern "C" void probe_renderer_queued_completion_stats(unsigned long long *issued,unsigned long long *done,unsigned long long *waits,double *ms) {
    RendererLock lock;*issued=*done=*waits=0;*ms=0;if(renderer)renderer->queued_completion_stats(issued,done,waits,ms);
}

extern "C" void program_batch_stats(unsigned long long *a,unsigned long long *f){RendererLock lock;*a=program_batch_appends;*f=program_batch_flushes;}
