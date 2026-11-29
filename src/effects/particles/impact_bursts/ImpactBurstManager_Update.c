#include "global.h"
#include "effects/particles/animated_particle.h"
#include "engine/engine.h"
#include "engine/video/display_sequence_sprite.h"
static inline int scale8(int a, int b)
{
    int x = a * b;
    if (x >= 0)
        return x >> 8;
    return -((-x) >> 8);
}
static inline int scale12(int a, int b)
{
    int x = a * b;
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}
s32 ImpactBurstManager_Update(struct AnimatedParticleManager *manager)
{
    s32 i;

    for (i = 0; i < 32; i++) {
        struct AnimatedParticle *cursor = &manager->pieces[i];

        if (cursor->active) {
            struct AnimatedParticle *particle = &manager->pieces[i];
            struct DisplaySequenceSprite *sprite = &particle->sprite;

            if (particle->timer >= particle->horizontalStart) {
                particle->horizontalScale =
                    scale8(particle->horizontalScale, particle->horizontalDecay);
                particle->velocity.x = scale12(particle->direction.x, particle->horizontalScale);
                particle->velocity.z = scale12(particle->direction.z, particle->horizontalScale);
            }
            if (particle->timer >= particle->verticalStart) {
                particle->verticalScale = scale8(particle->verticalScale, particle->verticalDecay);
                particle->velocity.y = scale12(particle->direction.y, particle->verticalScale);
            }
            sprite->position.x += particle->velocity.x;
            sprite->position.y += particle->velocity.y;
            if (!(sprite->flags & 16))
                sprite->position.z += particle->velocity.z;
            if (DisplaySequence_StepSprite(sprite, &particle->anim)) {
                particle->active = 0;
                Sprite_Remove(sprite);
                particle->timer++;
            } else {
                particle->timer++;
            }
        }
    }
    manager->timer++;
    return 0;
}
