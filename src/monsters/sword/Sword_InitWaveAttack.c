#include "global.h"
#include "monsters/sword/sword_task.h"

void ActorPhase_BeginLunge(struct SwordComponent *);

void Sword_InitWaveAttack(struct SwordComponent *component)
{
    component->motion.rotationStep = 0;
    component->motion.waveUpdate = ActorPhase_BeginLunge;
    component->motion.origin.x = component->sprite.position.x;
    component->motion.origin.y = component->sprite.position.y;
    component->motion.origin.z = component->sprite.position.z;
}
