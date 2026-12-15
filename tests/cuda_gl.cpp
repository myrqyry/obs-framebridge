// SPDX-License-Identifier: MIT
// Opt-in physical GPU qualification. No production render callback mapping.
#include <epoxy/gl.h>
#include <cuda.h>
#include <cudaGL.h>
#include <obs.h>
#include "gpu-frame-copy.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do {if (!(x)) {fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1);}} while(0)
#define CU(x) do {auto rc=(x); if(rc!=CUDA_SUCCESS){const char *name=nullptr;cuGetErrorName(rc,&name);fprintf(stderr,"CUDA %d: %s (%d)\n",__LINE__,name?name:"unknown",int(rc));std::exit(1);}} while(0)
constexpr uint32_t W=64,H=48;
static gs_texture_t *producer;
static uint64_t sequence=1;
static unsigned visits=0;
static int visit(void*,synapse_gpu_frame_visitor_v1 visitor,void *ctx)
{
    ++visits;
    synapse_gpu_frame_v1 frame{sizeof(frame),1,producer,W,H,sequence,1};
    return visitor(ctx,&frame);
}
static void *create_source(obs_data_t*,obs_source_t *source)
{
    proc_handler_add(obs_source_get_proc_handler(source),SYNAPSE_GPU_FRAME_DECL_V1,
        [](void*,calldata_t *args){
            auto *provider=static_cast<synapse_gpu_frame_provider_v1*>(calldata_ptr(args,"provider"));
            if(provider && provider->size==sizeof(*provider) && provider->abi==SYNAPSE_GPU_FRAME_ABI_V1)
                provider->visit=visit;
        },nullptr);
    return source;
}
static std::vector<uint8_t> pattern(unsigned revision)
{
    std::vector<uint8_t> bytes(W*H*4);
    for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x){
        size_t p=(y*W+x)*4;
        bytes[p]=(x*3+revision*19)%256;
        bytes[p+1]=(y*5+revision*37)%256;
        bytes[p+2]=(x+y*2+revision*11)%256;
        bytes[p+3]=(x*7+y*3+revision*23)%256;
    }
    return bytes;
}
int main()
{
    CHECK(obs_startup("en-US",nullptr,nullptr));
    obs_video_info v{};v.graphics_module="libobs-opengl";v.fps_num=30;v.fps_den=1;
    v.base_width=v.output_width=W;v.base_height=v.output_height=H;
    v.output_format=VIDEO_FORMAT_BGRA;v.colorspace=VIDEO_CS_709;v.range=VIDEO_RANGE_FULL;
    v.scale_type=OBS_SCALE_BILINEAR;
    CHECK(obs_reset_video(&v)==OBS_VIDEO_SUCCESS);
    obs_enter_graphics();
    unsigned count=0; CUdevice dev{};
    if(cuInit(0)!=CUDA_SUCCESS || cuGLGetDevices(&count,&dev,1,CU_GL_DEVICE_LIST_ALL)!=CUDA_SUCCESS || count!=1){
        obs_leave_graphics();obs_shutdown();puts("SKIP: no single CUDA device matching OBS GL context");return 77;
    }
    char name[128]{};CU(cuDeviceGetName(name,sizeof(name),dev));printf("Matched GL/CUDA device: %s\n",name);
    CUcontext context{};CU(cuDevicePrimaryCtxRetain(&context,dev));CU(cuCtxPushCurrent(context));
    CUstream stream{};CU(cuStreamCreate(&stream,CU_STREAM_NON_BLOCKING));
    CUdeviceptr linear{};CU(cuMemAlloc(&linear,W*H*4));
    producer=gs_texture_create(W,H,GS_RGBA,1,nullptr,GS_DYNAMIC);
    auto *owned=gs_texture_create(W,H,GS_RGBA,1,nullptr,0);
    auto *output=gs_texture_create(W,H,GS_RGBA,1,nullptr,0);
    auto *oracle=gs_stagesurface_create(W,H,GS_RGBA);
    CHECK(producer&&owned&&output&&oracle);
    CUgraphicsResource input{},result{};
    CU(cuGraphicsGLRegisterImage(&input,*static_cast<GLuint*>(gs_texture_get_obj(owned)),GL_TEXTURE_2D,CU_GRAPHICS_REGISTER_FLAGS_READ_ONLY));
    CU(cuGraphicsGLRegisterImage(&result,*static_cast<GLuint*>(gs_texture_get_obj(output)),GL_TEXTURE_2D,CU_GRAPHICS_REGISTER_FLAGS_WRITE_DISCARD));
    CU(cuCtxPopCurrent(nullptr));obs_leave_graphics();
    obs_source_info info{};
    info.id="framebridge_cuda_fixture";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_VIDEO;
    info.get_name=[](void*){return "CUDA frame fixture";};
    info.create=create_source;info.destroy=[](void*){};
    info.get_width=[](void*){return W;};info.get_height=[](void*){return H;};
    info.video_render=[](void*,gs_effect_t *effect){
        gs_effect_set_texture(gs_effect_get_param_by_name(effect,"image"),producer);
        gs_draw_sprite(producer,0,W,H);
    };
    obs_register_source(&info);
    auto *source=obs_source_create(info.id,"CUDA frame fixture",nullptr,nullptr);CHECK(source);
    synapse_gpu_frame_provider_v1 provider{sizeof(provider),SYNAPSE_GPU_FRAME_ABI_V1,nullptr,nullptr};
    calldata_t args;calldata_init(&args);calldata_set_ptr(&args,"provider",&provider);
    CHECK(proc_handler_call(obs_source_get_proc_handler(source),SYNAPSE_GPU_FRAME_PROC_V1,&args));
    calldata_free(&args);CHECK(provider.visit);
    obs_enter_graphics();CU(cuCtxPushCurrent(context));
    auto bad=provider;bad.abi=0;
    CHECK(!FrameBridge::copy_gpu_frame(bad,owned,W,H)&&visits==0);
    CHECK(!FrameBridge::copy_gpu_frame(provider,owned,W+1,H)&&visits==0);
    CHECK(!FrameBridge::copy_gpu_frame(provider,producer,W,H)&&visits==1);
    size_t pixels=0;
    for(unsigned revision=1;revision<=3;++revision){
        auto expected=pattern(revision);
        auto changed=pattern(revision+50);
        gs_texture_set_image(producer,expected.data(),W*4,false);
        sequence=0;CHECK(!FrameBridge::copy_gpu_frame(provider,owned,W,H));
        sequence=revision;CHECK(FrameBridge::copy_gpu_frame(provider,owned,W,H));
        // Producer can overwrite immediately after visitor; the consumer owns its copy.
        gs_texture_set_image(producer,changed.data(),W*4,false);
        CUgraphicsResource resources[]={input,result};
        CU(cuGraphicsMapResources(2,resources,stream));
        CUarray in{},out{};
        CU(cuGraphicsSubResourceGetMappedArray(&in,input,0,0));
        CU(cuGraphicsSubResourceGetMappedArray(&out,result,0,0));
        CUDA_MEMCPY2D copy{};copy.srcMemoryType=CU_MEMORYTYPE_ARRAY;copy.srcArray=in;
        copy.dstMemoryType=CU_MEMORYTYPE_DEVICE;copy.dstDevice=linear;copy.dstPitch=W*4;
        copy.WidthInBytes=W*4;copy.Height=H;
        CU(cuMemcpy2DAsync(&copy,stream));
        copy={};copy.srcMemoryType=CU_MEMORYTYPE_DEVICE;copy.srcDevice=linear;copy.srcPitch=W*4;
        copy.dstMemoryType=CU_MEMORYTYPE_ARRAY;copy.dstArray=out;copy.WidthInBytes=W*4;copy.Height=H;
        CU(cuMemcpy2DAsync(&copy,stream));
        CU(cuGraphicsUnmapResources(2,resources,stream));
        // Explicit synchronization and CPU readback are only the test oracle.
        CU(cuCtxPopCurrent(nullptr));obs_leave_graphics();
        CU(cuCtxPushCurrent(context));CU(cuStreamSynchronize(stream));CU(cuCtxPopCurrent(nullptr));
        obs_enter_graphics();CU(cuCtxPushCurrent(context));
        gs_stage_texture(oracle,output);
        uint8_t *data=nullptr;uint32_t pitch=0;CHECK(gs_stagesurface_map(oracle,&data,&pitch));
        for(unsigned y=0;y<H;++y)CHECK(!memcmp(data+y*pitch,expected.data()+y*W*4,W*4));
        gs_stagesurface_unmap(oracle);pixels+=W*H;
        printf("PASS revision %u: producer overwrite isolated, %u pixels exact\n",revision,W*H);
    }
    CHECK(visits==7);
    CU(cuGraphicsUnregisterResource(result));CU(cuGraphicsUnregisterResource(input));
    CU(cuMemFree(linear));CU(cuStreamDestroy(stream));CU(cuCtxPopCurrent(nullptr));CU(cuDevicePrimaryCtxRelease(dev));
    gs_stagesurface_destroy(oracle);gs_texture_destroy(output);gs_texture_destroy(owned);
    obs_leave_graphics();obs_source_release(source);
    obs_enter_graphics();gs_texture_destroy(producer);obs_leave_graphics();obs_shutdown();
    printf("CUDA_GL_OWNED_COPY_PASS %zu pixels\n",pixels);
}
