#ifndef GUARD_BG_VISIBILITY_H
#define GUARD_BG_VISIBILITY_H

#include "engine/video/render.h"
#include "gba/io_reg.h"

/* These are layer numbers. Bg_EnableDisplay and Bg_DisableDisplay take display control masks. */
enum BgLayerId { BG_LAYER_0, BG_LAYER_1, BG_LAYER_2, BG_LAYER_3 };

static inline void Bg_ShowLayer(enum BgLayerId layer)
{
    u16 mask = (u32)DISPCNT_BG0_ON << layer;
    gDispCntShadow |= mask;
}

static inline void Bg_HideLayer(enum BgLayerId layer)
{
    u16 mask = (u32)DISPCNT_BG0_ON << layer;
    gDispCntShadow &= ~mask;
}

#endif
