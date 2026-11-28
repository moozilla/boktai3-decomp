#include "global.h"
#include "minigames/coffin_bike/coffin_bike.h"

void MotionActor_ParsePosition(void *actor)
{
    struct CoffinBike *bike = actor;
    struct ScenePoolVec32 position;
    struct CoffinBikeMotion *motion;
    s32 zero;

    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetPc() ? Script_GetValue() : 0;
        position.y = Script_GetPc() ? Script_GetValue() : 0;
        position.z = Script_GetPc() ? Script_GetValue() : 0;
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    motion = &bike->motion;
    zero = 0;
    motion->position.y = position.y << 12;
    motion->position.z = position.z << 12;
    motion->x = zero;
    motion->position.x = position.x << 12;
    bike->motion.x = Script_GetKeywordValue('l', 0x20) << 12;
}
