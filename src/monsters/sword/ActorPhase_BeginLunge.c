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
    struct SwordTask *parent = component->motion.parent;
    if (!(parent->ticks & 3))
        --component->motion.rotationStep;
    component->sprite.attribute += component->motion.rotationStep;
    if (abs(component->motion.rotationStep) > 9) {
        component->motion.origin.x = component->sprite.position.x;
        component->motion.origin.y = component->sprite.position.y;
        component->motion.origin.z = component->sprite.position.z;
        component->motion.destination.x = parent->target->body.position.x;
        component->motion.destination.y = parent->target->body.position.y + 220;
        component->motion.destination.z = parent->target->body.position.z;
        component->motion.delta.x = component->motion.destination.x - component->motion.origin.x;
        component->motion.delta.y = component->motion.destination.y - component->motion.origin.y;
        component->motion.delta.z = component->motion.destination.z - component->motion.origin.z;
        component->motion.timer = 0;
        component->motion.orbitDirection =
            ParticleRandom_ReadSample((const u16 *)RANDOM_TABLE_ADDR) & 1 ? -1 : 1;
        if (abs(component->motion.delta.x) < abs(component->motion.delta.z))
            component->motion.waveUpdate = Sword_UpdateHorizontalWaveFlight;
        else
            component->motion.waveUpdate = Sword_UpdateDepthWaveFlight;
    }
}
