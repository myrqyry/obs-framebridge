#include "reference-image.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <type_traits>
static_assert(std::is_same_v<decltype(std::declval<const ReferenceStore&>().get("")), std::shared_ptr<const RefImage>>, "reference readers must own immutable images");
int main(int argc, char **argv) {
    if (argc != 2) return 1;
    auto path = std::filesystem::path(argv[1]) / "reference-lifetime.bmp";
    // 1x1 24-bit BMP, red pixel, padded row.
    unsigned char bmp[58] = {0x42,0x4d,58,0,0,0,0,0,0,0,54,0,0,0,40,0,0,0,1,0,0,0,1,0,0,0,1,0,24,0};
    bmp[34]=4; bmp[56]=255;
    auto write = [&] { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<char*>(bmp), sizeof bmp); return bool(f); };
    ReferenceStore store;
    if (!write() || !store.load("icon", path.string())) return 2;
    auto first = store.get("icon");
    if (!first || first->rgba != std::vector<uint8_t>{255,0,0,255}) return 3;
    auto scaled=store.get_scaled("icon",32,16);
    if(!scaled || scaled!=store.get_scaled("icon",32,16) || scaled->rgba.size()!=32*16*4) return 7;
    if(store.get_scaled("icon",2147483647,2147483647)) return 8;
    bmp[56]=0; bmp[54]=255;
    if (!write() || !store.load("icon", path.string())) return 4;
    auto second = store.get("icon");
    if (!second || second->rgba != std::vector<uint8_t>{0,0,255,255}) return 5;
    auto scaled2=store.get_scaled("icon",32,16);
    if(!scaled2 || scaled2==scaled || scaled2->rgba[2]!=255 || scaled->rgba[0]!=255) return 9;
    for(int i=1;i<=40;++i) if(!store.get_scaled("icon",i,8)) return 10;
    if(store.get_scaled("icon",32,16)==scaled2) return 11;
    store.unload("icon");
    if(store.get_scaled("icon",32,16)) return 12;
    std::filesystem::remove(path);
    if (store.get("icon") || first->rgba != std::vector<uint8_t>{255,0,0,255}
        || second->rgba != std::vector<uint8_t>{0,0,255,255}) return 6;
    return 0;
}
