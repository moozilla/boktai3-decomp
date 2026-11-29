#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_shot.h"
void Sprite_Remove(void *);
void Collider_Remove(void *);

s32 Hresvelgr_DestroyShotPool(struct HresvelgrShotPool *pool)
{
    s32 i;
    struct HresvelgrShot *shot = pool->shots;
    for (i = 0; i < 32; shot++, i++) {
        if (shot->sprite.unknown4[0]) {
            Sprite_Remove(shot);
            Collider_Remove(&shot->collider);
        }
    }
    gDirectionBurstEmitter = 0;
    return 0;
}
