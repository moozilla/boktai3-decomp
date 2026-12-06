#include "player/effects/recoil_puff_sprite.h"
#include "engine/ram.h"
s32 RecoilPuffPool_Init(struct RecoilPuffPool *s)
{
    RecoilPuffPool_InitEntries(s);
    s->next = 0;
    gRisingSpritePool = s;
    return 0;
}
