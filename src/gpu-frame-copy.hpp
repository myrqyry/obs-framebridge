// SPDX-License-Identifier: MIT
#pragma once
#include "gpu_frame_v1.h"

namespace FrameBridge {
// Caller owns dst and holds graphics ownership and a strong source reference.
// The caller checks direct-source topology and SDR context before borrowing.
// No CUDA mapping, waiting, or retention is performed inside the visitor.
inline bool copy_gpu_frame(const synapse_gpu_frame_provider_v1 &provider, gs_texture_t *dst,
                           uint32_t width, uint32_t height)
{
    if(provider.size!=sizeof(provider) || provider.abi!=SYNAPSE_GPU_FRAME_ABI_V1 ||
       !provider.visit || !dst || !width || !height ||
       gs_texture_get_width(dst)!=width || gs_texture_get_height(dst)!=height ||
       gs_texture_get_color_format(dst)!=GS_RGBA || gs_get_effect() ||
       gs_get_color_space()!=GS_CS_SRGB) return false;
    struct Copy {gs_texture_t *dst;uint32_t w,h;bool copied;};
    Copy copy{dst,width,height,false};
    int result=provider.visit(provider.context,[](void *ctx,const synapse_gpu_frame_v1 *f)->int{
        auto &c=*static_cast<Copy*>(ctx);
        if(c.copied || !f || f->size!=sizeof(*f) || f->abi!=SYNAPSE_GPU_FRAME_ABI_V1 ||
           !f->texture || f->texture==c.dst || !f->sequence || !f->published_ns ||
           f->width!=c.w || f->height!=c.h || gs_texture_get_width(f->texture)!=c.w ||
           gs_texture_get_height(f->texture)!=c.h || gs_texture_get_color_format(f->texture)!=GS_RGBA)
            return 0;
        gs_copy_texture(c.dst,f->texture);
        c.copied=true;
        return 1;
    },&copy);
    return result==1 && copy.copied;
}
}
