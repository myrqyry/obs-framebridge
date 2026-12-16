#include "frame-capture.hpp"
#include <obs.h>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::_Exit(1); } } while(0)
int main(){
    CHECK(capture_dimensions_valid(1,1));
    CHECK(capture_dimensions_valid(640,360));
    CHECK(capture_dimensions_valid(4096,4096));          // exactly 16 Mi pixels
    CHECK(!capture_dimensions_valid(0,360));
    CHECK(!capture_dimensions_valid(640,0));
    CHECK(!capture_dimensions_valid(0,0));
    CHECK(!capture_dimensions_valid(4097,4096));         // just over budget
    CHECK(!capture_dimensions_valid(100000,100000));     // overflow-safe rejection

    // Exercise the config path shared by the Lua/dock entry points.
    CHECK(obs_startup("en-US",nullptr,nullptr));
    auto *fc = new FrameCapture();
    fc->set_capture_size(4096,4096);
    CHECK(fc->capture_width()==4096 && fc->capture_height()==4096);
    const auto before=fc->capture_width();
    fc->set_capture_size(4097,4096);                     // rejected, unchanged
    CHECK(fc->capture_width()==before);
    fc->set_capture_size(0,0);                           // clamped to 1x1
    CHECK(fc->capture_width()==1 && fc->capture_height()==1);

    CHECK(fc->configure_uuid("u",640,360,true,10));
    CHECK(!fc->configure_uuid("u",4097,4096,true,10));   // over budget rejected
    CHECK(!fc->configure_uuid("u",640,360,true,61));     // hz > 60 rejected
    CHECK(fc->configure_uuid("u",640,360,true,60));

    fc->destroy_graphics();                              // detach before shutdown
    delete fc;
    obs_shutdown();
    std::printf("CAPTURE_LIMITS_PASS\n");
}
