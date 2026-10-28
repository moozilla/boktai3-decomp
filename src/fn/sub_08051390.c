#include "directional_force.h"
#include "ram.h"

void DirectionalForce_Destroy(void)
{
    gForceThreshold = 0;
    gForceMagnitude = 0;
    gForceAngle = 0;
    gDirectionalForce = 0;
}
