#include "bosses/nidhoggr/nidhoggr_animation.h"

extern const u8 gUnk_0824F2BC[];
extern const u8 gUnk_0824F2C4[];

void SceneAnimation_InitTimedCollider(struct Nidhoggr *boss)
{
    boss->flags[1] = 30;
    Collider_Init(&boss->timedCollider, (u16)boss->actorId, 0x2001, 0, 0x10, gUnk_0824F2BC,
                  gUnk_0824F2C4);
    Collider_SetAttackProperties(&boss->timedCollider, 0x7FFF, 200, 0, 0x40000, 30);
    Collider_SetCallback(&boss->timedCollider, 0, 0);
    Sound_PlaySongChecked(0x1bc);
}
