#include "global.h"
#include "scene/motion/scene_facing.h"
#include "player/player.h"
#include "engine/engine.h"
#include "npc/story_character/scene_character.h"

s32 Math_Atan2(s32, s32);
void Actor_SetAttachmentEffect(void *, u32, s32, s32);

struct ContactPosition *TetherActor_GetPosition(void);
s32 SceneCharacter_IsTargetNearAndFacing(struct SceneActorManager *, struct SceneActor *,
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
        case SCENE_CHARACTER_ITEM_SHOP_CLERK:
        case SCENE_CHARACTER_ZAZIE:
        case SCENE_CHARACTER_SWORD_SHOP_CLERK:
        case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
        case SCENE_CHARACTER_LADY:
        case SCENE_CHARACTER_CARMILLA:
        case SCENE_CHARACTER_CARMILLA_MEMORY:
        case SCENE_CHARACTER_OLD_MAN:
        case SCENE_CHARACTER_OLD_WOMAN:
        case SCENE_CHARACTER_OLDER_GIRL:
        case SCENE_CHARACTER_UNPLACED_E2FE:
        case SCENE_CHARACTER_SMITH:
        case SCENE_CHARACTER_MARCELLO:
            r = 0;
            break;
        case SCENE_CHARACTER_UNPLACED_DFCE:
        case SCENE_CHARACTER_YOUNG_MAN:
        case SCENE_CHARACTER_VIOLET:
        case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
        case SCENE_CHARACTER_UNPLACED_DFFE:
        case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
        case SCENE_CHARACTER_UNPLACED_E03E:
        case SCENE_CHARACTER_COACH:
        case SCENE_CHARACTER_ENNIO:
        case SCENE_CHARACTER_LUIS:
        case SCENE_CHARACTER_TRINITY:
        case SCENE_CHARACTER_TRINITY_BOUND:
            r = 0;
            break;
        case SCENE_CHARACTER_PHANTOM_SABATA:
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
void SceneCharacter_IdleFaceTarget(struct SceneActorManager *ctx, struct SceneActor *p)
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
        SceneCharacter_IsTargetNearAndFacing(ctx, p, 0)) {
        SetDisplayFlag(p, 0x800);
    }
}
