// Linux (DXVK-native) window presenter, included inside class Renderer.
//
// Windows presents on a second D3D11 device in the framework's gpu_present.c,
// which opens the renderer's frames as shared textures. DXVK-native has no
// cross-device sharing on Linux, so here the renderer presents itself, on its
// own device: a swap chain on the SDL window (DXVK's SDL2 WSI treats the
// HWND as the SDL_Window), the frame drawn letterboxed to the display shape
// (RECOMP_DISPLAY_ASPECT, as gpu_present.c does), the F1 menu drawn over it
// through the overlay hooks, then Present. It runs as a submit-thread task,
// the thread that owns the device context, and restores every pipeline state
// it touches. Frames are the hand-off ring (gpu_frame, plain textures here)
// or CPU pixels the window passes (boot screens, movies).
ComPtr<IDXGISwapChain1> window_chain;ComPtr<ID3D11RenderTargetView> window_rtv;UINT window_bw=0,window_bh=0;
ComPtr<ID3D11Texture2D> window_cpu_frame;ComPtr<ID3D11ShaderResourceView> window_cpu_srv;UINT window_cpu_bpp=0,window_cpu_w=0,window_cpu_h=0;
ID3D11Texture2D *window_frame_texture=nullptr;ComPtr<ID3D11ShaderResourceView> window_frame_srv;
ComPtr<ID3D11VertexShader> window_vs;ComPtr<ID3D11PixelShader> window_ps;ComPtr<ID3D11SamplerState> window_sampler;
ComPtr<ID3D11RasterizerState> window_raster;ComPtr<ID3D11DepthStencilState> window_depth;ComPtr<ID3D11BlendState> window_blend;
bool window_overlay_ready=false,window_failed=false;std::atomic<int> window_overlay_busy{0};
unsigned long long window_presents=0;

bool window_init(SDL_Window *win) {
    ComPtr<IDXGIDevice> dxgi;ComPtr<IDXGIAdapter> adapter;ComPtr<IDXGIFactory2> factory;
    if(FAILED(device.As(&dxgi))||FAILED(dxgi->GetAdapter(&adapter))||FAILED(adapter->GetParent(IID_PPV_ARGS(&factory))))return false;
    DXGI_SWAP_CHAIN_DESC1 d{};d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.SampleDesc.Count=1;d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount=2;d.Scaling=DXGI_SCALING_STRETCH;d.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if(FAILED(factory->CreateSwapChainForHwnd(device.Get(),reinterpret_cast<HWND>(win),&d,nullptr,nullptr,&window_chain)))return false;
    static const char hlsl[]=
        "Texture2D t : register(t0); SamplerState s : register(s0);\n"
        "struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };\n"
        "V vs(uint i : SV_VertexID) { V o; float2 q = float2((i << 1) & 2, i & 2);\n"
        "  o.uv = q; o.p = float4(q * float2(2, -2) + float2(-1, 1), 0, 1); return o; }\n"
        "float4 ps(V i) : SV_Target { return float4(t.Sample(s, i.uv).rgb, 1); }\n";
    ComPtr<ID3DBlob> vcode,pcode,error;
    if(FAILED(shader_cache.compile(hlsl,sizeof hlsl-1,"present",nullptr,"vs","vs_4_0",0,&vcode,&error))||
       FAILED(shader_cache.compile(hlsl,sizeof hlsl-1,"present",nullptr,"ps","ps_4_0",0,&pcode,&error))||
       FAILED(device->CreateVertexShader(vcode->GetBufferPointer(),vcode->GetBufferSize(),nullptr,&window_vs))||
       FAILED(device->CreatePixelShader(pcode->GetBufferPointer(),pcode->GetBufferSize(),nullptr,&window_ps)))return false;
    const char *filter=std::getenv("RECOMP_PRESENT_FILTER");
    D3D11_SAMPLER_DESC s{};s.Filter=(filter&&(filter[0]=='p'||filter[0]=='P'))?D3D11_FILTER_MIN_MAG_MIP_POINT:D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;s.MaxLOD=D3D11_FLOAT32_MAX;
    D3D11_RASTERIZER_DESC r{};r.FillMode=D3D11_FILL_SOLID;r.CullMode=D3D11_CULL_NONE;r.DepthClipEnable=TRUE;
    D3D11_DEPTH_STENCIL_DESC z{};D3D11_BLEND_DESC b{};b.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    if(FAILED(device->CreateSamplerState(&s,&window_sampler))||FAILED(device->CreateRasterizerState(&r,&window_raster))||
       FAILED(device->CreateDepthStencilState(&z,&window_depth))||FAILED(device->CreateBlendState(&b,&window_blend)))return false;
    std::fprintf(stderr,"[GPU PRESENT] window presenter on the renderer's device (swap chain on the SDL window, %s filter)\n",
        s.Filter==D3D11_FILTER_MIN_MAG_MIP_POINT?"point":"linear");
    return true;
}

// Submit thread. pixels empty: the latest hand-off frame.
void window_present_task(SDL_Window *win,const std::vector<uint8_t> &pixels,uint32_t bpp,uint32_t w,uint32_t h,
                         uint32_t bw,uint32_t bh,int vsync) {
    if(window_failed)return;
    if(!window_chain&&!window_init(win)){window_failed=true;std::fputs("[GPU PRESENT] window presenter failed; no picture\n",stderr);return;}
    if(!window_rtv||bw!=window_bw||bh!=window_bh) {
        window_rtv.Reset();ID3D11RenderTargetView *none=nullptr;context->OMSetRenderTargets(1,&none,nullptr);
        ComPtr<ID3D11Texture2D> back;
        if(FAILED(window_chain->ResizeBuffers(0,bw,bh,DXGI_FORMAT_UNKNOWN,0))||FAILED(window_chain->GetBuffer(0,IID_PPV_ARGS(&back)))||
           FAILED(device->CreateRenderTargetView(back.Get(),nullptr,&window_rtv)))return;
        window_bw=bw;window_bh=bh;
    }
    ID3D11ShaderResourceView *source=nullptr;UINT fw=w,fh=h;
    if(!pixels.empty()) {
        if(!window_cpu_frame||window_cpu_bpp!=bpp||window_cpu_w!=w||window_cpu_h!=h) {
            window_cpu_srv.Reset();window_cpu_frame.Reset();
            D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.MipLevels=1;d.ArraySize=1;d.SampleDesc.Count=1;
            d.Format=bpp==2?DXGI_FORMAT_B5G6R5_UNORM:DXGI_FORMAT_B8G8R8A8_UNORM;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            if(FAILED(device->CreateTexture2D(&d,nullptr,&window_cpu_frame))||
               FAILED(device->CreateShaderResourceView(window_cpu_frame.Get(),nullptr,&window_cpu_srv)))return;
            window_cpu_bpp=bpp;window_cpu_w=w;window_cpu_h=h;
        }
        context->UpdateSubresource(window_cpu_frame.Get(),0,nullptr,pixels.data(),w*bpp,0);
        source=window_cpu_srv.Get();
    } else {
        ID3D11Texture2D *frame=shared_frames[shared_latest].texture.Get();
        if(!frame)return;
        if(frame!=window_frame_texture) {
            window_frame_srv.Reset();
            if(FAILED(device->CreateShaderResourceView(frame,nullptr,&window_frame_srv)))return;
            window_frame_texture=frame;
        }
        source=window_frame_srv.Get();fw=shared_w/render_scale_x;fh=shared_h/render_scale;
    }
    // The pipeline state this touches, restored afterwards (as blit()).
    ComPtr<ID3D11VertexShader> old_vs;ComPtr<ID3D11PixelShader> old_ps;ComPtr<ID3D11GeometryShader> old_gs;
    ComPtr<ID3D11InputLayout> old_layout;D3D11_PRIMITIVE_TOPOLOGY old_topology;
    ComPtr<ID3D11RasterizerState> old_raster;ComPtr<ID3D11DepthStencilState> old_depth;UINT old_ref=0;
    ComPtr<ID3D11BlendState> old_blend;float old_factor[4];UINT old_mask=0;
    ComPtr<ID3D11RenderTargetView> old_rtv;ComPtr<ID3D11DepthStencilView> old_dsv;
    D3D11_VIEWPORT old_vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];UINT vps=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_RECT old_sc[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];UINT scs=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ComPtr<ID3D11ShaderResourceView> old_srv;ComPtr<ID3D11SamplerState> old_sampler;
    context->VSGetShader(&old_vs,nullptr,nullptr);context->PSGetShader(&old_ps,nullptr,nullptr);context->GSGetShader(&old_gs,nullptr,nullptr);
    context->IAGetInputLayout(&old_layout);context->IAGetPrimitiveTopology(&old_topology);
    context->RSGetState(&old_raster);context->OMGetDepthStencilState(&old_depth,&old_ref);context->OMGetBlendState(&old_blend,old_factor,&old_mask);
    context->OMGetRenderTargets(1,&old_rtv,&old_dsv);context->RSGetViewports(&vps,old_vp);context->RSGetScissorRects(&scs,old_sc);
    context->PSGetShaderResources(0,1,&old_srv);context->PSGetSamplers(0,1,&old_sampler);
    static const float black[4]={0,0,0,1};
    ID3D11RenderTargetView *rtv=window_rtv.Get();context->OMSetRenderTargets(1,&rtv,nullptr);context->ClearRenderTargetView(rtv,black);
    {   // The largest rectangle of the display shape that fits, centred (gpu_present.c).
        const float dw=float(xbox_display_width(fw,fh)),sx=float(window_bw)/dw,sy=float(window_bh)/float(fh),k=sx<sy?sx:sy;
        D3D11_VIEWPORT vp{(float(window_bw)-dw*k)*0.5f,(float(window_bh)-float(fh)*k)*0.5f,dw*k,float(fh)*k,0,1};
        context->RSSetViewports(1,&vp);
    }
    context->VSSetShader(window_vs.Get(),nullptr,0);context->PSSetShader(window_ps.Get(),nullptr,0);context->GSSetShader(nullptr,nullptr,0);
    context->IASetInputLayout(nullptr);context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->RSSetState(window_raster.Get());context->OMSetDepthStencilState(window_depth.Get(),0);context->OMSetBlendState(window_blend.Get(),nullptr,0xFFFFFFFF);
    context->PSSetShaderResources(0,1,&source);ID3D11SamplerState *sampler=window_sampler.Get();context->PSSetSamplers(0,1,&sampler);
    context->Draw(3,0);
    ID3D11ShaderResourceView *none=nullptr;context->PSSetShaderResources(0,1,&none);
    if(punisher_gpu_overlay_draw) {   // The F1 menu (platform/linux/f1_menu_sdl.cpp), as gpu_present.c's overlay.
        if(!window_overlay_ready&&punisher_gpu_overlay_init){punisher_gpu_overlay_init(win,device.Get(),context.Get());window_overlay_ready=true;}
        D3D11_VIEWPORT full{0,0,float(window_bw),float(window_bh),0,1};context->RSSetViewports(1,&full);
        window_overlay_busy=punisher_gpu_overlay_draw(rtv,window_bw,window_bh);
    }
    context->VSSetShader(old_vs.Get(),nullptr,0);context->PSSetShader(old_ps.Get(),nullptr,0);context->GSSetShader(old_gs.Get(),nullptr,0);
    context->IASetInputLayout(old_layout.Get());context->IASetPrimitiveTopology(old_topology);
    context->RSSetState(old_raster.Get());context->OMSetDepthStencilState(old_depth.Get(),old_ref);context->OMSetBlendState(old_blend.Get(),old_factor,old_mask);
    ID3D11RenderTargetView *ort=old_rtv.Get();context->OMSetRenderTargets(1,&ort,old_dsv.Get());
    if(vps)context->RSSetViewports(vps,old_vp);if(scs)context->RSSetScissorRects(scs,old_sc);
    ID3D11ShaderResourceView *osrv=old_srv.Get();context->PSSetShaderResources(0,1,&osrv);
    ID3D11SamplerState *osmp=old_sampler.Get();context->PSSetSamplers(0,1,&osmp);
    window_chain->Present(vsync?1:0,0);++window_presents;
}

// Window thread, renderer lock held: queue one present.
int window_present(SDL_Window *win,const void *px,uint32_t bpp,uint32_t w,uint32_t h,int vsync) {
    if(window_failed)return 0;
    if(!px&&!shared_frames[shared_latest].texture)return 0;
    int bw=0,bh=0;SDL_Vulkan_GetDrawableSize(win,&bw,&bh);if(bw<1)bw=1;if(bh<1)bh=1;
    std::vector<uint8_t> pixels;if(px)pixels.assign(static_cast<const uint8_t*>(px),static_cast<const uint8_t*>(px)+size_t(w)*h*bpp);
    submit([this,win,pixels=std::move(pixels),bpp,w,h,bw,bh,vsync]{window_present_task(win,pixels,bpp,w,h,UINT(bw),UINT(bh),vsync);});
    return 1|(window_overlay_busy.load()?2:0);
}
