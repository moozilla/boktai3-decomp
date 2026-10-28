#include "global.h"
#include "engine.h"
#include "ram.h"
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
void ScreenParams3A0_SetFromScript(void)
{
    if (Script_SeekToKeyword('m'))
        (*(struct ScreenParams3A0Params *)gGameStartParams).mBlock = Script_GetPc();
    if (Script_SeekToKeyword('a'))
        (*(struct ScreenParams3A0Params *)gGameStartParams).aBlock = Script_GetPc();
    if (Script_SeekToKeyword('l'))
        (*(struct ScreenParams3A0Params *)gGameStartParams).l = Script_GetValue();
    if (Script_SeekToKeyword('f'))
        (*(struct ScreenParams3A0Params *)gGameStartParams).f = Script_GetValue();
    if (Script_SeekToKeyword('F'))
        (*(struct ScreenParams3A0Params *)gGameStartParams).F = Script_GetValue();
    if (Script_SeekToKeyword('c'))
        (*(struct ScreenParams3A0Params *)gGameStartParams).c = Script_GetValue();
    if (Script_SeekToKeyword('b'))
        (*(struct ScreenParams3A0Params *)gGameStartParams).b = Script_GetValue();
}
