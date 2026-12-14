#include "global.h"
#include "npc/story_character/scene_character.h"
#include "player/player.h"
// returns 1 when the target is near and (if checkAngle) the target faces the actor within 63 and the actor faces the target within 31

s32 Math_Atan2(s32 x, s32 z); // include/objects/directional_controller.h

static inline s32 near(struct SceneActor *p, struct ContactPosition *a, struct ContactPosition *b)
{
    s32 limit = p->interactionRange;
    s32 x, y, z;
    x = b->x - a->x;
    if (x < 0)
        x = -x;
    if (x < limit) {
        y = b->y - a->y;
        if (y < 0)
            y = -y;
        if (y <= 255) {
            z = b->z - a->z;
            if (z < 0)
                z = -z;
            if (z < limit)
                return 1;
        }
    }
    return 0;
}

s32 SceneCharacter_IsTargetNearAndFacing(struct SceneActorManager *ctx, struct SceneActor *p,
                                         s32 checkAngle)
{
    s32 facing;
    if (ctx->target)
        facing = (u8)ctx->player->body.direction;
    else
        facing = 0;
    if (near(p, &p->body.position, ctx->target)) {
        if (checkAngle) {
            struct ContactPosition *a = &p->body.position;
            struct ContactPosition *target = ctx->target;
            u16 diff1;
            u8 diff2;
            s32 d1, d2, behind;
            diff1 = facing - ((s8)Math_Atan2(a->x - target->x, a->z - target->z));
            behind = p->body.direction + 0x80;
            diff2 = facing - behind;
            d1 = __builtin_abs((s8)diff1);
            if (d1 > 0x3f)
                return 0;
            d2 = __builtin_abs((s8)diff2);
            if (d2 > 0x1f)
                return 0;
        }
        return 1;
    }
    return 0;
}
