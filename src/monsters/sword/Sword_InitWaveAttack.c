#include "global.h"
#include "monsters/sword/sword_task.h"

void ActorPhase_BeginLunge(struct SwordComponent *);

void Sword_InitWaveAttack(struct SwordComponent *component)
{
    component->rotationStep = 0;
    component->waveUpdate = ActorPhase_BeginLunge;
    component->origin.x = component->sprite.position.x;
    component->origin.y = component->sprite.position.y;
    component->origin.z = component->sprite.position.z;
}
