#include "scene/actor/actor_attachment_state.h"
#include "engine/math/monster_particle_random.h"
void ActorAttachment_TickWideShake(void *unused, struct ActorAttachmentSlotView *slot)
{
    struct ContactSwarmSprite *sprite = &slot->sprite;

    if (slot->timer <= 0) {
        u32 shaking = 1;
        if (ActorAttachment_TestByteFlags(&slot->status[0], shaking)) {
            s32 mask = ~1;
            slot->status[0] &= mask;
        }
    } else {
        u32 shaking = 1;
        if (ActorAttachment_TestByteFlags(&slot->status[0], shaking)) {
            sprite->position.x +=
                Mod(ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR), 20) - 10;
        }
        slot->timer--;
    }
}
