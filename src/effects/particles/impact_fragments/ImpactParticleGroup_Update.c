#include "global.h"
#include "effects/particles/particle_group.h"
#include "engine/engine.h"

extern u32 ImpactParticle_Tiles[];
void ImpactParticleGroup_Update(struct ParticleGroupManager *manager, struct ParticleGroup *group)
{
    s32 alive = 0;
    s32 i;

    for (i = 0; i < group->count; i++) {
        struct ParticleGroupParticle *particle = &group->particles[i];
        u32 *sprite = &particle->flags;

        if (particle->active) {
            struct ParticleGroupGraphics *graphics;

            if (group->type <= 20)
                graphics = manager->small;
            else
                graphics = manager->large;

            particle->position.x += particle->velocity.x;
            particle->position.z += particle->velocity.z;
            particle->height += particle->velocity.y;
            particle->velocity.y--;
            particle->position.y = particle->height;
            particle->tile = graphics->tileBase + ImpactParticle_Tiles[group->type];
            particle->priority = group->priority;
            if (particle->timer++ >= particle->lifetime) {
                particle->active = 0;
                Effect_Remove(sprite);
            } else {
                alive++;
            }
        }
    }
    if (!alive)
        group->active = 0;
}
