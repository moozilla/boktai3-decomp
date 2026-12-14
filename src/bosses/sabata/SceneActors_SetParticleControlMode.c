#include "global.h"
#include "bosses/sabata/sabata.h"

void SceneActors_SetParticleControlMode(struct Sabata *p, u8 v)
{
    p->cameraShakeFrames = v;
}
