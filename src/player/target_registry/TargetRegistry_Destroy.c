#include "global.h"
#include "engine/ram.h"
#include "player/target_registry/target_registry.h"

void TargetRegistry_Destroy(void)
{
    gMotionTargetRegistry.active = NULL;
}
