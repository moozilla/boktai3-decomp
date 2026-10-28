#include "directional_force.h"
void DirectionalForce_SetThresholdFromScript(void)
{
    if (gDirectionalForce && Script_SeekToKeyword('H'))
        gForceThreshold = Script_GetValue();
}
