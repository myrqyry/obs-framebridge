#include "pixel-snapshot.hpp"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::abort();}}while(0)
int main(){
    PixelSnapshots store;
    std::atomic<uint64_t> epoch{1};
    auto put=[&](uint8_t value){
        auto slot=store.acquire(16,8);
        CHECK(slot && slot->pixels.size()==16*8*4);
        std::fill(slot->pixels.begin(),slot->pixels.end(),value);
        CHECK(store.publish(slot,epoch,epoch.load()));
    };
    CHECK(!store.read());
    put(11);auto a=store.read();CHECK(a&&a->pixels.front()==11);
    put(22);auto b=store.read();CHECK(b&&b->pixels.front()==22);
    put(33);auto c=store.read();CHECK(c&&c->pixels.front()==33);
    CHECK(!store.acquire(16,8));
    CHECK(a->pixels.back()==11&&b->pixels.back()==22&&c->pixels.back()==33);
    a.reset();put(44);CHECK(store.read()->pixels.back()==44);
    CHECK(b->pixels.back()==22&&c->pixels.back()==33);
    b.reset();c.reset();
    auto stale=store.acquire(16,8);CHECK(stale);
    ++epoch;store.clear();CHECK(!store.read());
    CHECK(!store.publish(stale,epoch,1));stale.reset();
    put(55);
    CHECK(!store.acquire(0,8));
    // Reader may keep an immutable generation while capture publishes many
    // replacements. Two free slots suffice without waiting for that reader.
    auto pinned=store.read();CHECK(pinned);
    std::atomic<bool> done{false};
    std::atomic<unsigned> checked{0};
    std::thread reader([&]{
        while(!done.load()){
            auto current=store.read();
            if(current){CHECK(current->width==16&&current->height==8);
                for(auto p:current->pixels)CHECK(p==current->pixels[0]);++checked;}
        }
    });
    while(!checked.load())std::this_thread::yield();
    unsigned published=0;
    for(unsigned i=0;i<10000;++i){
        auto slot=store.acquire(16,8);
        if(!slot){std::this_thread::yield();continue;}
        std::fill(slot->pixels.begin(),slot->pixels.end(),uint8_t(i));
        CHECK(store.publish(slot,epoch,2));++published;
    }
    done=true;reader.join();
    CHECK(checked>0&&published>0&&pinned->pixels.front()==55&&pinned->pixels.back()==55);
    store.clear();CHECK(!store.read()&&pinned->pixels.front()==55);
    std::printf("PIXEL_SNAPSHOT_PASS publications=%u bounded_slots=3\n",published);
}
