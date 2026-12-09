#include "global.h"
#include "player/player.h"
extern const s16 gUnk_086149C4[];
static inline void SetPosition(struct SceneVec *v, s32 x, s32 y, s32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->pad = 0;
}
static inline s32 Scale(s32 value)
{
    value = 180 * value;
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}
void PlayerContact_GetOffsetPosition(s32 slot, struct SceneVec *out)
{
    struct SceneVec pos;
    struct Player *p = gPlayers[slot];
    s32 angle, x, z;
    if (!p->statModifierContext.statBOverrideEnabled)
        SetPosition(&pos, p->position.x, p->position.y + 200, p->position.z);
    else
        SetPosition(&pos, p->position.x, p->position.y + 230, p->position.z);
    angle = ((p->facing + 5) & 7) * 32;
    x = gUnk_086149C4[(angle + 64) & 255];
    z = gUnk_086149C4[angle & 255];
    // concession-ok(duplicate-branches): the ROM at 08159308 tests the side byte and keeps both arms (08159312 and 08159342) instruction for instruction, so the original had separate per-side offsets that compute the same
    if (p->side) {
        pos.x += Scale(x);
        pos.z += Scale(z);
    } else {
        pos.x += Scale(x);
        pos.z += Scale(z);
    }
    *out = pos;
}
