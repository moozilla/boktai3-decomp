#include "global.h"
#include "engine/engine.h"
s32 Frame_GetAction(s32 index);
/* Script: 1 if -w is one of the twelve entries read by Frame_GetAction (the
   list reset by Frame_LoadFromScript), else 0. */
s32 Frame_HasActionFromScript(void)
{
    s32 value, i;
    if (!Script_SeekToKeyword('w'))
        return 0;
    value = Script_GetValue();
    for (i = 0; i <= 11; i++) {
        if (Frame_GetAction(i) == value)
            return 1;
    }
    return 0;
}
