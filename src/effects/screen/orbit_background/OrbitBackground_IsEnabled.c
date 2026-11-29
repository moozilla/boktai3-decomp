#include "effects/screen/orbit_background.h"
u32 OrbitBackground_IsEnabled(void)
{
    if (!OrbitBackground_IsSpecialMode() && gOrbitBackground)
        return gOrbitBackground->enabled;
    return 0;
}
