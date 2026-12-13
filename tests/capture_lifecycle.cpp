#include "frame-capture.hpp"
#include <graphics/vec4.h>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <limits>
#include <vector>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::fflush(stderr); std::_Exit(1); } } while(0)
static const char *name(void*) {return "FrameBridge test";}
static void *create(obs_data_t*,obs_source_t *s){return s;}
static uint32_t dimension(void*){return 64;}
static std::atomic<unsigned> draws{0};
static void render(void *p,gs_effect_t*) {
    ++draws;
    auto *s=static_cast<obs_source_t*>(p);
    auto *settings=obs_source_get_settings(s);
    bool blue=obs_data_get_bool(settings,"blue");
    obs_data_release(settings);
    vec4 c; vec4_set(&c,blue?0.f:1.f,0.f,blue?1.f:0.f,1.f);
    auto *e=obs_get_base_effect(OBS_EFFECT_SOLID);
    gs_effect_set_vec4(gs_effect_get_param_by_name(e,"color"),&c);
    while(gs_effect_loop(e,"Solid")) gs_draw_sprite(nullptr,0,64,64);
}
static obs_source_t *source(const char *n,bool blue){
    auto *d=obs_data_create();obs_data_set_bool(d,"blue",blue);
    auto *s=obs_source_create("framebridge_fixture",n,d,nullptr);
    obs_data_release(d);CHECK(s);return s;
}
int main(){
    CHECK(obs_startup("en-US",nullptr,nullptr));
    obs_video_info v{};v.graphics_module="libobs-opengl";v.fps_num=30;v.fps_den=1;
    v.base_width=v.output_width=64;v.base_height=v.output_height=64;
    v.output_format=VIDEO_FORMAT_BGRA;v.colorspace=VIDEO_CS_709;v.range=VIDEO_RANGE_FULL;
    v.scale_type=OBS_SCALE_BILINEAR;CHECK(obs_reset_video(&v)==OBS_VIDEO_SUCCESS);
    obs_source_info i{};i.id="framebridge_fixture";i.type=OBS_SOURCE_TYPE_INPUT;
    i.output_flags=OBS_SOURCE_VIDEO|OBS_SOURCE_CUSTOM_DRAW|OBS_SOURCE_SRGB;
    i.get_name=name;i.create=create;i.destroy=[](void*){};i.get_width=dimension;i.get_height=dimension;i.video_render=render;
    obs_register_source(&i);
    auto *red=source("red",false), *blue=source("blue",true);
    // Match the production module's five-video-tick startup warmup.
    auto start=obs_get_total_frames();
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while (obs_get_total_frames()-start<5 && std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    CHECK(obs_get_total_frames()-start>=5);
    FrameCapture f;f.set_capture_size(64,64);f.set_source_name("red");
    uint8_t r,g,b,a;uint32_t w,h;
    auto pixel=[&](bool want_blue){return f.get_pixel(32,32,r,g,b,a)&& (want_blue?b>240&&r<10:r>240&&b<10);};
    f.tick();f.tick();CHECK(pixel(false));
    std::vector<uint8_t> frame;
    CHECK(f.get_buffer(frame,w,h)&&w==64&&h==64&&frame.size()==64*64*4);
    CHECK(f.avg_color(0,0,64,64,r,g,b)&&r>240&&g<10&&b<10);
    CHECK(f.region_matches_color(0,0,64,64,255,0,0,5));
    CHECK(f.compare_region_mae(0,0,64,64,frame.data(),64,64)==1.f);
    const uint8_t mask[]={255,0,0,255,0,0,255,0};
    CHECK(f.compare_region_mae(0,0,2,1,mask,2,1)<1.f);
    CHECK(f.compare_region_masked_mae(0,0,2,1,mask,2,1)==1.f);
    const uint8_t empty[]={255,0,0,0,0,0,255,127};
    CHECK(f.compare_region_masked_mae(0,0,2,1,empty,2,1)==-1.f);
    CHECK(f.compare_region_masked_mae(63,63,2,1,mask,2,1)==-1.f);
    CHECK(f.compare_region_masked_mae(0,0,2,1,mask,1,1)==-1.f);
    CHECK(!f.avg_color(std::numeric_limits<int>::max(),0,64,64,r,g,b));
    CHECK(!f.region_matches_color(0,std::numeric_limits<int>::max(),64,64,255,0,0,5));
    CHECK(f.compare_region_mae(0,std::numeric_limits<int>::max(),64,64,frame.data(),64,64)==0.f);
    f.set_source_name("blue");CHECK(!f.get_size(w,h));
    f.tick();CHECK(!f.get_size(w,h));f.tick();CHECK(pixel(true));
    f.set_capture_size(32,32);CHECK(!f.get_size(w,h));
    f.tick();CHECK(!f.get_size(w,h));f.tick();CHECK(f.get_size(w,h)&&w==32&&h==32);
    f.set_enabled(false);CHECK(!f.get_size(w,h));f.set_enabled(true);
    f.tick();CHECK(!f.get_size(w,h));f.tick();CHECK(f.get_size(w,h));
    obs_source_remove(blue);f.tick();CHECK(!f.get_size(w,h));
    obs_source_release(blue);
    auto *replacement=source("blue",false);
    f.tick();CHECK(!f.get_size(w,h));f.tick();CHECK(f.get_pixel(16,16,r,g,b,a)&&r>240&&b<10);
    // Replace the object under the same name without a missing-source tick.
    obs_source_remove(replacement);obs_source_release(replacement);
    replacement=source("blue",true);
    f.tick();CHECK(!f.get_size(w,h));f.tick();
    CHECK(f.get_pixel(16,16,r,g,b,a)&&b>240&&r<10);
    f.set_source_name("blue");f.set_capture_size(32,32);f.set_enabled(true);
    CHECK(f.get_size(w,h)&&w==32&&h==32);
    f.set_capture_hz(5);
    auto prior=draws.load();
    f.tick();f.tick();CHECK(f.get_size(w,h));
    for(int i=0;i<10;++i)f.tick();
    CHECK(draws.load()==prior+1);
    std::this_thread::sleep_for(std::chrono::milliseconds(220));
    f.tick();f.tick();CHECK(draws.load()==prior+2);
    f.set_source_name("red");CHECK(!f.get_size(w,h));
    f.tick();f.tick();CHECK(f.get_pixel(16,16,r,g,b,a)&&r>240&&b<10);
    f.set_capture_hz(0);prior=draws.load();
    f.tick();f.tick();CHECK(draws.load()==prior+2);
    const std::string uuid=obs_source_get_uuid(red);
    f.configure_uuid(uuid,32,32,true,10);
    f.tick();f.tick();CHECK(f.get_pixel(16,16,r,g,b,a)&&r>240&&b<10);
    auto pinned=f.snapshot();CHECK(pinned && pinned->width==32);
    obs_source_set_name(red,"renamed red");
    f.tick();CHECK(f.get_size(w,h));
    obs_source_remove(red);
    auto *decoy=source("renamed red",true);
    f.tick();CHECK(!f.get_size(w,h));
    CHECK(pinned->pixels[0]>240);
    obs_source_release(decoy);
    f.destroy_graphics();obs_source_release(red);obs_source_release(replacement);
    obs_shutdown();std::puts("CAPTURE_LIFECYCLE_PASS");
}
