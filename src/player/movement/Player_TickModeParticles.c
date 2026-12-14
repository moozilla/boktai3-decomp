#include "global.h"
#include "player/player.h"
#include "objects/scene_object.h"
s32 Player_IsInActionTwelveOrThirtyEight(struct Player *);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void Player_TickModeParticles(struct Player *p)
{
    struct SceneExtent extent;
    struct ContactPosition position;
    if (Player_IsInActionTwelveOrThirtyEight(p))
        return;
    if (++p->particleIntervalCounter <= 14)
        return;
    if ((u8)(p->actionMode - 3) <= 1) {
        position = p->colliderPosition;
        extent.x = 32;
        extent.y = 32;
        extent.z = 32;
    } else {
        position = p->body.position;
        position.y += 160;
        extent.x = 64;
        extent.y = 60;
        extent.z = 64;
    }
    SparkParticle_Spawn(&position, 1, &extent, 0, 0, 12, 2, 2);
    p->pendingDamage++;
    p->particleIntervalCounter = 0;
}
