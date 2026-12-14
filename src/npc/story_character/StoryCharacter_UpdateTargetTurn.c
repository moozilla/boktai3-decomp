#include "global.h"
#include "scene/motion/scene_facing.h"
#include "player/player.h"
#include "engine/engine.h"
#include "npc/story_character/scene_character.h"

s32 Math_Atan2(s32, s32);
void Actor_SetAttachmentEffect(void *, u32, s32, s32);

struct ContactPosition *TetherActor_GetPosition(void);
s32 StoryCharacter_IsTargetNearAndFacing(struct SceneActorManager *, struct SceneActor *,
                                         s32);
static inline u32 Flag(u32 *p, u32 mask)
{
    return *p & mask;
}

static inline s32 PlayerAllowsFacing(struct Player *p)
{
    if ((u8)(p->actionMode - 3) <= 2)
        return 0;
    if (Flag(&p->statusFlags, 0x100000))
        return 0;
    if (p->active && (u16)(p->sceneMode - 5) <= 1)
        return 0;
    {
        u8 mode = p->tetherMode;
        u8 allow = 1;
        if (mode > 1 && mode != 7)
            allow = 0;
        return allow;
    }
}

static inline void SetHeading(struct SceneActor *p, s32 heading)
{
    p->body.direction = heading;
    p->facing8 = SceneFacing_EightWay(heading);
    p->facing4 = SceneFacing_FourWay(heading);
}

static inline u32 PlayerIsTethered(struct SceneActorManager *ctx)
{
    if (ctx->player->tetherMode == 6) {
        void *position = TetherActor_GetPosition();
        if (position)
            return 1;
    }
    return 0;
}

static inline u32 HasPlayerEvent(u32 mask)
{
    return gPlayerSlotStatus[0] & mask;
}

static inline u32 TurnAnimation(u8 kind)
{
    u32 r;
    switch (kind) {
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
            r = 0;
            break;
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
            r = 0;
            break;
        case 29:
            r = 0xb;
            break;
        default:
            r = 0;
            break;
    }
    return r;
}

static inline void SetDisplayFlag(struct SceneActor *p, u32 mask)
{
    p->flags = mask | p->flags;
}

/* Turn toward the tracked player and select the attachment on state entry. */
void StoryCharacter_UpdateTargetTurn(struct SceneActorManager *ctx, struct SceneActor *p)
{
    if (ctx->target) {
        struct ContactPosition *position = &p->body.position;
        s32 desired = Math_Atan2(ctx->target->x - position->x, ctx->target->z - position->z);
        if (p->animationEntries->kind) {
            s32 diff = (s8)(desired - p->body.direction);
            if (diff > 8)
                SetHeading(p, p->body.direction + 8);
            else if (diff < -8)
                SetHeading(p, p->body.direction - 8);
            else
                SetHeading(p, p->body.direction + diff);
        }
    }
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        Actor_PlayAnimationEntry(p, TurnAnimation(p->kind), 1, 0, 4);
        p->routeProgress = 1;
        p->savedAnimationAngle = p->body.direction;
        if (ctx->player && !PlayerAllowsFacing(ctx->player) &&
            !(gEngineFlags & 0x200) && p->enabled) {
            if (PlayerIsTethered(ctx) || HasPlayerEvent(4))
                Actor_SetAttachmentEffect(p, 0, 0, 0);
            else
                Actor_SetAttachmentEffect(p, 3, 0, 0);
        }
    } else {
        Actor_PlayAnimationEntry(p, TurnAnimation(p->kind), 1, 0, 1);
    }
    SetDisplayFlag(p, 0x1000);
    if ((u8)Callback_InvokeActor(p, p->query) != 1 &&
        StoryCharacter_IsTargetNearAndFacing(ctx, p, 0)) {
        SetDisplayFlag(p, 0x800);
    }
}
