#include "global.h"
#include "engine.h"
#include "ram.h"
/* Parameters at 0x020002A0 (meaning unknown). */
struct ScreenParams2A0Params {
    s32 g;
    s32 o;
    s32 s;
    s32 c;
    s32 r;
    s32 l;
    s32 d;
    s32 f;
};
void ScreenParams2A0_SetFromScript(void)
{
    if (Script_SeekToKeyword('g'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).g = Script_GetValue();
    if (Script_SeekToKeyword('o'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).o = Script_GetValue();
    if (Script_SeekToKeyword('s'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).s = Script_GetValue();
    if (Script_SeekToKeyword('c'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).c = Script_GetValue();
    if (Script_SeekToKeyword('r'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).r = Script_GetValue();
    if (Script_SeekToKeyword('l'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).l = Script_GetValue();
    if (Script_SeekToKeyword('d'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).d = Script_GetValue();
    if (Script_SeekToKeyword('f'))
        (*(struct ScreenParams2A0Params *)gOptionMenuParams).f = Script_GetValue();
}
