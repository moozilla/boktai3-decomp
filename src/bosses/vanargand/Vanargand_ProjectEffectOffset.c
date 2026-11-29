#include "global.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/collision/contact_position.h"

union PackedXY {
    u32 packed;
    s16 xy[3];
};
void Vanargand_ProjectEffectOffset(struct ContactPosition *out, s16 x, s16 y, s32 height)
{
    union PackedXY in;
    s32 screenX, screenY;
    s16 *coordinates;
    u32 low, high;
    low = x << 16;
    high = y << 16;
    screenY = (low >> 16) | high;
    in.packed = screenY;
    coordinates = in.xy;
    screenX = in.xy[0];
    screenY = coordinates[1];
    out->x = MonsterInit_Half((screenX + screenY) * 32 / 3 + height);
    out->y = height;
    out->z = MonsterInit_Half((screenY - screenX) * 32 / 3 + height);
}
