#include "monsters/sword/sword_task.h"
#include "global.h"
#include "player/player.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"

int abs(int);

void Sword_UpdateHorizontalWaveFlight(struct SwordComponent *);
void Sword_UpdateDepthWaveFlight(struct SwordComponent *);
void ActorPhase_BeginLunge(struct SwordComponent *component)
{
    struct SwordTask *parent = component->parent;
    if (!(parent->ticks & 3))
        --component->rotationStep;
    component->sprite.attribute += (u8)component->rotationStep;
    if (abs(component->rotationStep) > 9) {
        component->origin.x = component->sprite.position.x;
        component->origin.y = component->sprite.position.y;
        component->origin.z = component->sprite.position.z;
        component->destination.x = parent->target->position.x;
        component->destination.y = parent->target->position.y + 220;
        component->destination.z = parent->target->position.z;
        component->delta.x = component->destination.x - component->origin.x;
        component->delta.y = component->destination.y - component->origin.y;
        component->delta.z = component->destination.z - component->origin.z;
        component->timer = 0;
        component->orbitDirection =
            ParticleRandom_ReadSample((const u16 *)RANDOM_TABLE_ADDR) & 1 ? -1 : 1;
        if (abs(component->delta.x) < abs(component->delta.z))
            component->waveUpdate = Sword_UpdateHorizontalWaveFlight;
        else
            component->waveUpdate = Sword_UpdateDepthWaveFlight;
    }
}
