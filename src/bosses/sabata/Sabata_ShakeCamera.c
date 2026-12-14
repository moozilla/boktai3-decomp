#include "global.h"
#include "bosses/sabata/sabata.h"

/* Shake the camera for FRAMES frames (counted down in Sabata_UpdatePresentation). */
void Sabata_ShakeCamera(struct Sabata *sabata, u8 frames)
{
    sabata->cameraShakeFrames = frames;
}
