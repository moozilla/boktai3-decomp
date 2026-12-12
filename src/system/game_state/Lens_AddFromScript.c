#include "global.h"
#include "engine/engine.h"
void Lens_Add(s32);
s32 Lens_AddFromScript(void)
{
    if (Script_SeekToKeyword('w')) {
        Lens_Add(Script_GetValue());
        return 1;
    }
    return 0;
}
