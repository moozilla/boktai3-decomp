#include "global.h"
#include "player/player.h"
extern s16 gSineTable[];
static inline void SetPosition(struct ContactPosition *v, s32 x, s32 y, s32 z)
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
void PlayerContact_GetOffsetPosition(s32 slot, struct ContactPosition *out)
{
    struct ContactPosition pos;
    struct Player *p = gPlayers[slot];
    s32 angle, x, z;
    if (!p->statModifierContext.statBOverrideEnabled)
        SetPosition(&pos, p->body.position.x, p->body.position.y + 200, p->body.position.z);
    else
        SetPosition(&pos, p->body.position.x, p->body.position.y + 230, p->body.position.z);
    angle = ((p->facing + 5) & 7) * 32;
    x = gSineTable[(angle + 64) & 255];
    z = gSineTable[angle & 255];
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
