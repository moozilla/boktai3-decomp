#include "global.h"
#include "bosses/sabata/sabata.h"

void Sabata_ShakeCamera(struct Sabata *p, u8 v)
{
    p->cameraShakeFrames = v;
}
