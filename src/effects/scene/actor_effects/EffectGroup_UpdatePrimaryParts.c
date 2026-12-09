#include "global.h"
#include "engine/video/render.h"
#include "effects/scene/effect_group_layout.h"
// Group callback for kind 1 set by EffectGroup_Spawn: projects the group position and runs the 08E879A8 part handlers then updates part screen positions

// confidence=low: projects the owner's position to the screen, then runs each of four parts'
// state handlers from a table and places the active parts relative to that screen point.
// EffectGroup_UpdateSecondaryParts and EffectGroup_UpdateTertiaryParts are the same update with other handler tables.
struct Vec50 {
    s32 x : 16, y : 16, z : 16;
};
struct ScreenPoint {
    u16 x, y, z, pad;
};
struct EffectGroupEffectPart;
struct EffectGroup;
typedef void (*EffectPartHandler)(void *, struct EffectGroup *, struct EffectGroupEffectPart *);
extern EffectPartHandler const gEffectGroupPrimaryPartHandlers[];
static inline s32 scale50(s32 v)
{
    if (v >= 0)
        v = v >> 5;
    else
        v = -((-v) >> 5);
    return v;
}
void EffectGroup_UpdatePrimaryParts(void *context, struct EffectGroup *group)
{
    struct ScreenPoint screen;
    u16 *dest;
    s16 *coords;
    s32 x, z, sum, vertical, y, depth;
    struct EffectGroupEffectPart *part;
    s32 i;
    EffectPartHandler const *table;
    struct ScreenPoint *point;
    dest = (u16 *)&screen;
    coords = (s16 *)group->position;
    x = coords[0];
    z = coords[2];
    dest[0] = scale50((x - z) * 3);
    sum = scale50((x + z) * 3);
    vertical = scale50(coords[1] * 3);
    y = sum - vertical;
    depth = sum + vertical;
    dest[0] = dest[0] - gCameraOrigin[0] + 120;
    dest[1] = y - gCameraOrigin[1] + 80;
    dest[2] = depth - gCameraOrigin[2];
    table = gEffectGroupPrimaryPartHandlers;
    point = &screen;
    for (i = 0; i < 4; i++) {
        part = &group->parts[i];
        table[part->state](context, group, part);
        if (part->state) {
            part->screenX = point->x + part->x;
            part->screenY = part->y + point->y;
            part->screenZ = point->z + part->z;
            part->timer++;
        }
    }
}
