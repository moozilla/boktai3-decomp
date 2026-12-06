#include "global.h"
// Returns 10 when PlayerLink_IsActionModeAllowed else 0; no callers so the meaning is tentative
bool32 PlayerLink_IsActionModeAllowed(void);
s32 LinkPlayer_GetActionModeBonus(void)
{
    if (PlayerLink_IsActionModeAllowed() != FALSE)
        return 10;
    return 0;
}
