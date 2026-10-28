#include "global.h"
#include "engine.h"
#include "ram.h"
/* Parameters at 0x020002E8 (meaning unknown). */
struct ScreenParams2E8 {
    u8 *lBlock;
    s32 o, c, f;
};
void ScreenParams2E8_SetFromScript(void)
{
    struct ScreenParams2E8 *p = &gScreenParams2E8;
    p->c = 0;
    p->f = 0;
    if (Script_SeekToKeyword('l'))
        p->lBlock = Script_GetPc();
    if (Script_SeekToKeyword('o'))
        p->o = Script_GetValue();
    if (Script_SeekToKeyword('c'))
        p->c = Script_GetValue();
    if (Script_SeekToKeyword('f'))
        p->f = Script_GetValue();
}
