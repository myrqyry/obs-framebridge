#include "frame-capture.hpp"
#include "gpu_frame_v1.h"
#include <graphics/vec4.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::_Exit(1); } } while(0)
static gs_texture_t *texture;
static unsigned draws, visits, filtered;
static bool available=true, malformed=false;
static const char *name(void*) {return "Borrowed frame fixture";}
static uint32_t dim(void*){return 64;}
static int visit(void*,synapse_gpu_frame_visitor_v1 fn,void *ctx){
    ++visits;
    if(!available)return 0;
    synapse_gpu_frame_v1 frame{sizeof(frame),1,texture,64,64,malformed?0u:1u,1};
    return fn(ctx,&frame);
}
static void *create(obs_data_t*,obs_source_t *source){
    proc_handler_add(obs_source_get_proc_handler(source),SYNAPSE_GPU_FRAME_DECL_V1,
        [](void*,calldata_t *a){
            auto *p=static_cast<synapse_gpu_frame_provider_v1*>(calldata_ptr(a,"provider"));
            if(p && p->size==sizeof(*p) && p->abi==1)p->visit=visit;
        },nullptr);
    return source;
}
static void render(void*,gs_effect_t *effect){
    ++draws;
    gs_effect_set_texture(gs_effect_get_param_by_name(effect,"image"),texture);
    gs_draw_sprite(texture,0,64,64);
}
static void filter_render(void*,gs_effect_t*){
    ++filtered;
    vec4 c;vec4_set(&c,0,1,0,1);
    auto *e=obs_get_base_effect(OBS_EFFECT_SOLID);
    gs_effect_set_vec4(gs_effect_get_param_by_name(e,"color"),&c);
    while(gs_effect_loop(e,"Solid"))gs_draw_sprite(nullptr,0,64,64);
}
int main(){
    CHECK(obs_startup("en-US",nullptr,nullptr));
    obs_video_info v{};v.graphics_module="libobs-opengl";v.fps_num=30;v.fps_den=1;
    v.base_width=v.output_width=64;v.base_height=v.output_height=64;
    v.output_format=VIDEO_FORMAT_BGRA;v.colorspace=VIDEO_CS_709;v.range=VIDEO_RANGE_FULL;
    v.scale_type=OBS_SCALE_BILINEAR;CHECK(obs_reset_video(&v)==OBS_VIDEO_SUCCESS);
    std::vector<uint8_t> rgba(64*64*4);
    for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x){
        auto p=(y*64+x)*4;rgba[p]=x*4;rgba[p+1]=y*4;rgba[p+2]=(x+y)*2;rgba[p+3]=255;
    }
    const uint8_t *data=rgba.data();
    obs_enter_graphics();texture=gs_texture_create(64,64,GS_RGBA,1,&data,0);obs_leave_graphics();CHECK(texture);
    obs_source_info i{};i.id="framebridge_gpu_fixture";i.type=OBS_SOURCE_TYPE_INPUT;
    i.output_flags=OBS_SOURCE_VIDEO;i.get_name=name;i.create=create;i.destroy=[](void*){};
    i.get_width=dim;i.get_height=dim;i.video_render=render;obs_register_source(&i);
    obs_source_info fi=i;fi.id="framebridge_gpu_filter";fi.type=OBS_SOURCE_TYPE_FILTER;
    fi.output_flags=OBS_SOURCE_VIDEO|OBS_SOURCE_CUSTOM_DRAW;fi.create=[](obs_data_t*,obs_source_t *s)->void*{return s;};
    fi.video_render=filter_render;obs_register_source(&fi);
    auto *s=obs_source_create(i.id,"borrowed",nullptr,nullptr);CHECK(s);
    auto *filter=obs_source_create_private(fi.id,"green",nullptr);CHECK(filter);
    auto start=obs_get_total_frames();
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(obs_get_total_frames()-start<5 && std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    CHECK(obs_get_total_frames()-start>=5);
    FrameCapture f;f.set_capture_size(64,64);f.set_source_name("borrowed");
    auto ticks=[&](int n){for(int j=0;j<n;++j)f.tick();};
    std::vector<uint8_t> direct,normal;uint32_t w,h;
    ticks(4);CHECK(f.get_buffer(direct,w,h)&&w==64&&h==64);
    CHECK(visits==4 && draws==0);
    available=false;ticks(4);CHECK(f.get_buffer(normal,w,h)&&direct==normal&&draws==4);
    available=true;malformed=true;auto old_draws=draws;
    ticks(4);CHECK(draws==old_draws+4&&f.get_buffer(normal,w,h)&&normal==direct);
    malformed=false;ticks(3);auto old=visits;
    obs_source_filter_add(s,filter);
    ticks(1);CHECK(!f.get_buffer(normal,w,h));
    obs_source_filter_remove(s,filter);ticks(4);CHECK(f.get_buffer(normal,w,h)&&normal==direct);
    old=visits;
    f.set_capture_size(32,32);ticks(4);CHECK(visits==old&&f.get_buffer(normal,w,h)&&w==32&&h==32);
    f.set_capture_size(64,64);obs_source_filter_add(s,filter);ticks(4);
    CHECK(visits==old&&filtered>=2);uint8_t r,g,b,a;CHECK(f.get_pixel(32,32,r,g,b,a)&&g>240&&r<10&&b<10);
    obs_source_filter_remove(s,filter);ticks(4);CHECK(visits>old&&f.get_buffer(normal,w,h)&&normal==direct);
    f.destroy_graphics();obs_source_release(filter);obs_source_release(s);
    obs_enter_graphics();gs_texture_destroy(texture);obs_leave_graphics();obs_shutdown();
    std::puts("BORROWED_GPU_FRAME_PASS");
}
