#include "bosses/vanargand/sprite_particles.h"
#include "engine/video/display_sprite_playback.h"

void VanargandParticle_RemoveSlot(struct VanargandParticlePool *, struct VanargandParticle *, s32);

s32 VanargandParticle_UpdateManager(struct VanargandParticlePool *pool)
{
    struct VanargandParticle *particle = pool->entries, *current;
    s32 i;
    for (i = 0, current = particle; i < 32; i++, current++, particle++) {
        if (pool->activeMask & (1 << i)) {
            struct ContactSwarmSprite *sprite = &particle->sprite;
            u32 ended = 0;
            if (current->params.update(particle, i) == 1) {
                VanargandParticle_RemoveSlot(pool, particle, i);
                continue;
            }
            current->x += current->params.velocityX;
            current->y += current->params.velocityY;
            current->z += current->params.velocityZ;
            sprite->position.x = current->x >> 12;
            sprite->position.y = current->y >> 12;
            sprite->position.z = current->z >> 12;
            if (current->params.script) {
                struct ContactSwarmSprite *target = sprite;
                struct DisplaySequenceState *sequence = &particle->animation;
                const u16 *command = current->animation.commands + current->animation.index;
                ended = PlayerCue_AdvanceCommand(target, sequence, command, 1);
            }
            if (current->timer > current->params.lifetime || ended == 1)
                VanargandParticle_RemoveSlot(pool, particle, i);
            current->timer++;
        }
    }
    return 0;
}
