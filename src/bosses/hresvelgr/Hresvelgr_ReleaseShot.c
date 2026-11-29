#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_shot.h"
void Hresvelgr_ReleaseShot(struct HresvelgrShot *shot)
{
    struct HresvelgrShotPool *pool = gDirectionBurstEmitter;
    if (shot) {
        pool->activeCount--;
        shot->sprite.flags |= 1;
        shot->lifetime = 0;
        shot->sprite.flags &= ~0x600;
    }
}
