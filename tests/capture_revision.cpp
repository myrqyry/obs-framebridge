#include "frame-capture.hpp"
#include <graphics/vec4.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::fflush(stderr); std::_Exit(1); } } while(0)
// Wire-level fixture for Renderloom's documented revision ABI v1.
using Provider = renderloom_revision_provider_v1;
static unsigned draws=0, filter_draws=0;
static uint64_t revision=1;
static bool blue=false, certified=true, mutate_on_render=false;
static int read(void*,uint64_t *g,uint64_t *r) {
    if(!certified) return 0;
    *g=1; *r=revision; return 1;
}
static const char *name(void*) {return "FrameBridge revision fixture";}
static void *create(obs_data_t*,obs_source_t *s){
    proc_handler_add(obs_source_get_proc_handler(s),"void renderloom_revision_provider_v1(in ptr provider)",
        [](void*,calldata_t *a){
            auto *p=static_cast<Provider*>(calldata_ptr(a,"provider"));
            if(p && p->size==sizeof(Provider) && p->abi==1) p->read=read;
        },nullptr);
    return s;
}
static uint32_t dimension(void*){return 64;}
static void solid(float r,float g,float b) {
    vec4 c;vec4_set(&c,r,g,b,1.f);
    auto *e=obs_get_base_effect(OBS_EFFECT_SOLID);
    gs_effect_set_vec4(gs_effect_get_param_by_name(e,"color"),&c);
    while(gs_effect_loop(e,"Solid")) gs_draw_sprite(nullptr,0,64,64);
}
static void render(void*,gs_effect_t*){
    ++draws;
    if (mutate_on_render) ++revision;
    solid(blue?0.f:1.f,0.f,blue?1.f:0.f);
}
static void render_filter(void*,gs_effect_t*){++filter_draws;solid(0.f,1.f,0.f);}
int main(){
    CHECK(obs_startup("en-US",nullptr,nullptr));
    obs_video_info v{};v.graphics_module="libobs-opengl";v.fps_num=30;v.fps_den=1;
    v.base_width=v.output_width=64;v.base_height=v.output_height=64;
    v.output_format=VIDEO_FORMAT_BGRA;v.colorspace=VIDEO_CS_709;v.range=VIDEO_RANGE_FULL;
    v.scale_type=OBS_SCALE_BILINEAR;CHECK(obs_reset_video(&v)==OBS_VIDEO_SUCCESS);
    obs_source_info i{};i.id="framebridge_revision_fixture";i.type=OBS_SOURCE_TYPE_INPUT;
    i.output_flags=OBS_SOURCE_VIDEO|OBS_SOURCE_CUSTOM_DRAW|OBS_SOURCE_SRGB;
    i.get_name=name;i.create=create;i.destroy=[](void*){};i.get_width=dimension;i.get_height=dimension;i.video_render=render;
    obs_register_source(&i);
    obs_source_info fi=i;fi.id="framebridge_revision_filter";fi.type=OBS_SOURCE_TYPE_FILTER;
    fi.create=[](obs_data_t*,obs_source_t *s)->void*{return s;};fi.video_render=render_filter;
    obs_register_source(&fi);
    auto *s=obs_source_create(i.id,"certified",nullptr,nullptr);CHECK(s);
    auto *filter=obs_source_create_private(fi.id,"green",nullptr);CHECK(filter);
    auto start=obs_get_total_frames();
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(obs_get_total_frames()-start<5 && std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    CHECK(obs_get_total_frames()-start>=5);
    FrameCapture f;f.set_capture_size(64,64);f.set_source_name("certified");
    auto pixel=[&](unsigned channel){uint8_t r,g,b,a;return f.get_pixel(32,32,r,g,b,a)&&
        (channel==0?r>240&&g<10&&b<10:channel==1?g>240&&r<10&&b<10:b>240&&r<10&&g<10);};
    auto ticks=[&](int n){for(int j=0;j<n;++j)f.tick();};
    ticks(3);CHECK(pixel(0));
    auto before=draws;ticks(12);CHECK(draws==before && pixel(0));
    blue=true;++revision;ticks(3);CHECK(pixel(2)&&draws>before);
    before=draws;ticks(8);CHECK(draws==before);
    certified=false;blue=false;ticks(3);CHECK(pixel(0)&&draws>=before+2);
    certified=true;++revision;ticks(3);before=draws;ticks(8);CHECK(draws==before);
    obs_source_filter_add(s,filter);ticks(4);CHECK(pixel(1)&&filter_draws>=2);
    auto filtered=filter_draws;ticks(8);CHECK(filter_draws>=filtered+8&&pixel(1));
    obs_source_filter_remove(s,filter);ticks(4);CHECK(pixel(0));
    before=draws;ticks(8);CHECK(draws==before);
    // Even an add/remove cycle between capture calls invalidates reuse.
    obs_source_filter_add(s,filter);
    obs_source_filter_remove(s,filter);
    before=draws;ticks(3);CHECK(draws>before&&pixel(0));
    before=draws;ticks(8);CHECK(draws==before);
    // A deliberately misbehaving provider must not certify a stage when
    // its revision changes between the before/after reads.
    ++revision;mutate_on_render=true;
    before=draws;ticks(8);CHECK(draws==before+8);
    mutate_on_render=false;ticks(3);before=draws;ticks(8);CHECK(draws==before);
    std::printf("CERTIFIED_REUSE stable_extra_draws=%u filtered_draws=%u\n",
        draws-before,filter_draws);
    f.destroy_graphics();obs_source_release(filter);obs_source_release(s);obs_shutdown();
    std::puts("CAPTURE_REVISION_PASS");
}
