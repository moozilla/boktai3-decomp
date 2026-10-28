#include "global.h"
#include "engine.h"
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
extern struct ScreenParams2A0Params gOptionMenuParams;
void ScreenParams2A0_SetFromScript(void)
{
    if (Script_SeekToKeyword('g'))
        gOptionMenuParams.g = Script_GetValue();
    if (Script_SeekToKeyword('o'))
        gOptionMenuParams.o = Script_GetValue();
    if (Script_SeekToKeyword('s'))
        gOptionMenuParams.s = Script_GetValue();
    if (Script_SeekToKeyword('c'))
        gOptionMenuParams.c = Script_GetValue();
    if (Script_SeekToKeyword('r'))
        gOptionMenuParams.r = Script_GetValue();
    if (Script_SeekToKeyword('l'))
        gOptionMenuParams.l = Script_GetValue();
    if (Script_SeekToKeyword('d'))
        gOptionMenuParams.d = Script_GetValue();
    if (Script_SeekToKeyword('f'))
        gOptionMenuParams.f = Script_GetValue();
}
