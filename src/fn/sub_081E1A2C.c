#include "global.h"
#include "engine.h"
/* Parameters at 0x020003A0 (meaning unknown). */
struct ScreenParams3A0Params {
    u8 *mBlock;
    u8 *aBlock;
    s32 l;
    s32 F;
    s32 f;
    s32 c;
    s32 b;
};
extern struct ScreenParams3A0Params gGameStartParams;
void ScreenParams3A0_SetFromScript(void)
{
    if (Script_SeekToKeyword('m'))
        gGameStartParams.mBlock = Script_GetPc();
    if (Script_SeekToKeyword('a'))
        gGameStartParams.aBlock = Script_GetPc();
    if (Script_SeekToKeyword('l'))
        gGameStartParams.l = Script_GetValue();
    if (Script_SeekToKeyword('f'))
        gGameStartParams.f = Script_GetValue();
    if (Script_SeekToKeyword('F'))
        gGameStartParams.F = Script_GetValue();
    if (Script_SeekToKeyword('c'))
        gGameStartParams.c = Script_GetValue();
    if (Script_SeekToKeyword('b'))
        gGameStartParams.b = Script_GetValue();
}
