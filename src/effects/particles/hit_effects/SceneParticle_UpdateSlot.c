#include "effects/particles/scene_particle_pool.h"
#include "effects/scene_particle_step.h"
void SceneParticle_UpdateSlot(struct SceneParticlePool *pool, struct SceneParticleSlot *slot)
{
    struct SceneParticleEffect *sprite = &pool->effects[slot->index];
    const u16 *graphics;
    s32 index;

    if (slot->delay > 0) {
        slot->delay--;
        return;
    }
    sprite->flags &= ~1;
    sprite->position.x = slot->anchor->x + slot->offset.x;
    sprite->position.y = slot->anchor->y + slot->offset.y;
    sprite->position.z = slot->anchor->z + slot->offset.z;
    index = slot->index;
    graphics = pool->graphicsResource;
    if (SceneParticle_StepSprite(&pool->sequences[index], sprite, graphics))
        slot->state = 2;
    slot->frame++;
}
