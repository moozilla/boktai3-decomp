#include "global.h"
// Wraps Script_GetValueSafe for the text commands that read a string reference (message window and scrolling dialogue and text sequence)

u32 Script_GetValueSafe(void);

u32 Script_GetStringReference(void)
{
    return Script_GetValueSafe();
}
