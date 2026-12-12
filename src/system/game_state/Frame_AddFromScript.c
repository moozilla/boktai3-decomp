#include "global.h"
#include "engine/engine.h"
void Frame_Add(s32);
s32 Frame_AddFromScript(void)
{
    if (Script_SeekToKeyword('w')) {
        Frame_Add(Script_GetValue());
        return 1;
    }
    return 0;
}
