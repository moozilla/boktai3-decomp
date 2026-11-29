#include "global.h"
#include "engine/ram.h"
#include "effects/sun_discs/sun_disc.h"
void AnimData_Load(u8 *, u32);
void *ScriptProc_Start(u32, u32);
s32 SunDiscPool_Init(struct SunDiscPool *pool)
{
    AnimData_Load(pool->graphics, 0xA5B3);
    pool->sequenceResource = ScriptProc_Start(0x922E, 0x1752);
    pool->used = 0;
    pool->suspended = 0;
    gSunDiscPool = (u8 *)pool;
    return 0;
}
