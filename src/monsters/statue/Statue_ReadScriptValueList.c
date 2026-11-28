#include "monsters/statue.h"
void Script_SetPc(u8 *);
u8 *Script_GetPc(void);
s32 Script_GetValue(void);
void Statue_ReadScriptValueList(struct Statue *statue)
{
    s32 i;

    Script_SetPc((u8 *)statue->scriptValues);
    i = 0;
    if (Script_GetPc() != 0) {
        statue->intervalCount = Script_GetValue();
        if (statue->intervalCount > 8)
            statue->intervalCount = 8;
        if (statue->intervalCount != 0) {
            for (; i < statue->intervalCount; i++)
                statue->intervals[i] = Script_GetValue();
        }
    }
}
