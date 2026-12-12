#include "global.h"
#include "engine/video/bg_visibility.h"
u32 Script_GetValue(void);
void Background_ClearVisibilityFlagFromScript(void)
{
    Bg_HideLayer((u16)Script_GetValue());
}
