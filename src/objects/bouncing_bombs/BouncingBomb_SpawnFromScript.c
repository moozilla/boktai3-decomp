#include "global.h"
#include "engine/engine.h"

#include "gba/macro.h"
#include "gba/syscall.h"
#include "objects/bouncing_bombs/bouncing_object.h"

static inline void BouncingBomb_ClearVector(struct ContactPosition *vector)
{
    CpuFill32(0, vector, sizeof(*vector));
}
// confidence=low: spawns a bouncing object from script keywords p (position), a (shot,
// category), v (velocity), l and n, and sets flag 1 at 0x134.
void BouncingBomb_SpawnFromScript(void)
{
    struct ContactPosition pos;
    struct ContactPosition vel;
    struct ContactPosition target;
    s32 shot;
    s32 strength;
    s32 id;
    s32 category;
    struct BouncingObject *object;
    category = 0;
    shot = 0;
    if (Script_SeekToKeyword('p')) {
        pos.x = Script_GetPc() ? Script_GetValue() : 0;
        pos.y = Script_GetPc() ? Script_GetValue() : 0;
        pos.z = Script_GetPc() ? Script_GetValue() : 0;
    }
    if (Script_SeekToKeyword('a')) {
        shot = Script_GetPc() ? Script_GetValue() : 0;
        category = Script_GetPc() ? Script_GetValue() : 0;
    }
    if (Script_SeekToKeyword('v')) {
        vel.x = Script_GetPc() ? Script_GetValue() : 0;
        vel.y = Script_GetPc() ? Script_GetValue() : 0;
        vel.z = Script_GetPc() ? Script_GetValue() : 0;
    } else {
        vel.x = 0;
        vel.y = 0;
        vel.z = 0;
    }
    strength = Script_GetKeywordValue('l', 0);
    id = Script_GetKeywordValue('n', 0);
    BouncingBomb_ClearVector(&target);
    object = BouncingBomb_Spawn(&pos, &vel, &target, shot, category, strength, id);
    if (object)
        object->flags |= 1;
}
