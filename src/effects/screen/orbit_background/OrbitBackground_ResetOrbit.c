#include "effects/screen/orbit_background.h"
void OrbitBackground_ResetOrbit(struct OrbitBackground *background)
{
    background->angle = gGameState->savedHeading;
    background->radius = 300;
    background->blendFrame = 0;
}
