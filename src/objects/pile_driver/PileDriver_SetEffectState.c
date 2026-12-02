#include "objects/pile_driver/pile_driver_effects.h"
void PileDriver_SetEffectState(struct PileDriver *panel, u16 state)
{
    panel->effectState = state;
    panel->effectFrame = 0;
}
