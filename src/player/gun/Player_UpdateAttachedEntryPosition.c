#include "global.h"
#include "player/player.h"
#include "engine/math/scene_vec.h"
void Projectile_SetEntryDirection(s8 direction, s32 index);
void PlayerContact_GetOffsetPosition(s32, struct ContactPosition *);
void SceneEntry_SetPosition(s32, struct ContactPosition *);
void Player_UpdateAttachedEntryPosition(struct Player *p)
{
    struct ContactPosition position;

    if (p->statModifierContext.attachedEntry >= 0) {
        Projectile_SetEntryDirection(p->body.direction, p->statModifierContext.attachedEntry);
        PlayerContact_GetOffsetPosition(0, &position);
        SceneEntry_SetPosition(p->statModifierContext.attachedEntry, &position);
    }
}
