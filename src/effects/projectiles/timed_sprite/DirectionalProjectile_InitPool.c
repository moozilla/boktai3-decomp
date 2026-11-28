#include "effects/projectiles/timed_sprite.h"
#include "engine/ram.h"

void AnimData_Load(void *, u32);
void *ScriptProc_Start(u32, u32);

s32 DirectionalProjectile_InitPool(struct TimedSpritePool *pool)
{
    AnimData_Load(&pool->graphics, 0x0000D45E);
    pool->sequenceData = ScriptProc_Start(0x0000922E, 0x00001DC3);
    pool->allocated = 0;
    gMovingSpritePool = (u32)pool;
    return 0;
}
