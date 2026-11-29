#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"

void SceneActors_SetParticleControlMode(struct SabataActorState *p, u8 v)
{
    p->shakeTimer = v;
}
