#include "global.h"
#include "engine/ram.h"
// Returns TRUE when the gWeatherState singleton exists; distinct from Weather_IsActive which also checks alternateScroll

bool32 Weather_Exists(void)
{
    if (gWeatherState != 0)
        return TRUE;
    return FALSE;
}
