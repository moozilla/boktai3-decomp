#include "global.h"
#include "engine/engine.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "npc/story_character/state_actor.h"
#include "scene/collision/contact_position.h"
#include "scene/terrain/terrain_sampling.h"
#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"
// Reaction state installed on lethal damage: plays the death animation sequence (phases 0-7) with sparks and bursts, retreats from blocked terrain, unlo

u32 SceneActorGraphics_GetResourceId(void *);
void SceneActors_StopBackgroundFlash(void *);
void RouteSpritePool_RequestFinishAll(void);
void WirelessGame_NotifyOpponentDefeated(void);
void SceneActors_SpawnSparkBurst(void *, s32);
void SceneActors_SpawnRadialBurst(void *);
void Bestiary_UnlockEntry(s32);
u8 *TerrainModifiers_FindCellOverride(s32, s32);

struct __attribute__((packed)) DeathState {
    u8 value;
};

static inline s32 sub_08027214_Scale(s32 n)
{
    return n >= 0 ? n >> 12 : -((-n) >> 12);
}

static inline u32 Death_GetTerrainHeight(struct Pos16 *position)
{
    struct TerrainCell *data = cellProps(cellIndexAt(position));
    u32 kind = data->shapeAndHeight >> 4;
    u32 height = (data->shapeAndHeight & 15) << 8;
    switch (kind) {
        case 1:
            height -= (u8)position->z;
            break;
        case 2:
            height -= (u8)position->x;
            break;
    }
    return height;
}

static inline s32 Death_CellBlocks(struct Pos16 *position)
{
    struct TerrainCell *data = cellProps(cellIndexAt(position));
    u16 flags = data->flags;
    flags &= 1;
    return flags;
}

static inline void Death_SetVelocity(struct ContactPosition *vector, s32 angle, s32 speed)
{
    {
        s32 x = sub_08027214_Scale(gSineTable[(angle + 0x40) & 0xff] * speed);
        vector->x = x;
        vector->y = 0;
    }
    vector->z = sub_08027214_Scale(gSineTable[angle & 0xff] * speed);
}

static inline u32 Death_GetMode(struct Count *count)
{
    return count->formFlags;
}

static inline void Death_SetState(struct DeathState *out, struct DeathState state)
{
    *out = state;
}

void SceneActors_UpdateDeathReaction(struct StateActor *base, s32 tick)
{
    struct Count *count = (struct Count *)base;
    u8 *pos;
    s32 direction;
    u32 mask;
    u32 resource;
    u32 mode;
    u32 step;
    s16 *origin;
    s32 angle;

    if (base->actionChanged) {
        base->actionChanged = 0;
        SceneActors_RunFirstEventScript(base, &count->animation.position);
        if (count->fightKind == 1) {
            s32 angle = count->hitAngle + 0x80;
            struct DeathState state;
            s32 sequence;
            base->bodyDirection = angle;
            direction = (base->bodyDirection + 0x60) >> 6;
            mask = 3;
            mask &= direction;
            base->animationFacing4 = mask;
            {
                s32 direction = (base->bodyDirection + 0x70) >> 5;
                state.value = 7;
                base->animationFacing8 = direction & state.value;
            }
            sequence = (count->formFlags & 1) ? 0xB : 0x31;
            SceneActors_StartDirectionalAnimation(base, &count->animation,
                                                  &count->animationResource, sequence, 2, 1, 4);
            Death_SetState((struct DeathState *)&base->reactionPhase, state);
            base->reactionTimer = 0;
            Sound_PlaySongChecked(0x359);
        } else {
            u32 flash = Death_GetMode(count) & 1;
            s32 sequence = flash ? 0x20 : 0x46;
            SceneActors_StartUnmirroredAnimation(base, &count->animation, &count->animationResource,
                                                 sequence, 1, 0);
            count->hoverMin = 0;
            count->hoverMax = 0;
            count->floating = 0;
            if (count->formFlags & 1) {
                SceneActorState_EnterReactionPhase(base, 1);
                Sound_PlaySongChecked(0x1C5);
            } else {
                SceneActorState_EnterReactionPhase(base, 0);
                Sound_PlaySongChecked(0x359);
            }
        }
        resource = SceneActorGraphics_GetResourceId(count);
        mode = 2;
        step = 1;
        count->blend.resource = resource;
        count->blend.mode = mode;
        count->blend.shift = step;
        if (count->blend.mode == 2) {
            count->blend.amount = 2;
        } else if (count->blend.mode == 1) {
            count->blend.amount = 0;
        }
        count->retreatFrames = 0;
        RouteSpritePool_RequestFinishAll();
        SceneActors_StopBackgroundFlash(count);
        if (gEngineFlags & 0x1000) {
            WirelessGame_NotifyOpponentDefeated();
        }
    }

    if (Death_GetTerrainHeight((struct Pos16 *)&base->target) <
            count->groundHeight ||
        Death_CellBlocks((struct Pos16 *)&base->target)) {
        count->retreatFrames = 8;
    }

    pos = (u8 *)&base->target;
    if (count->retreatFrames) {
        count->retreatFrames--;
        origin = &count->motion.center.x;
        angle = Math_Atan2(origin[0] - *(s16 *)(pos + 0), origin[2] - *(s16 *)(pos + 4));
        Death_SetVelocity((struct ContactPosition *)base->motion, angle, 20);
    }

    switch (base->reactionPhase) {
        case 0:
            count->reactionDelay = 8;
            if (base->animationCompletions > 4) {
                SceneActorState_EnterReactionPhase(base, 2);
                SceneActors_StartUnmirroredAnimation(base, &count->animation,
                                                     &count->animationResource, 0x21, 2, 0);
                Sound_PlaySongChecked(0x350);
            }
            break;
        case 1:
            if ((tick & 3) == 0) {
                SceneActors_SpawnSparkBurst(count, 1);
            }
            count->reactionDelay = 8;
            if (base->animationCompletions > 4) {
                SceneActorState_EnterReactionPhase(base, 2);
                SceneActors_StartUnmirroredAnimation(base, &count->animation,
                                                     &count->animationResource, 0x21, 2, 0);
                count->formFlags &= ~1;
                Sound_PlaySongChecked(0x359);
            }
            break;
        case 2:
            if (count->animation.frameIndex == 1 && count->animation.elapsed == 0) {
                Sound_PlaySongChecked(0x350);
            }
            if (count->animation.status & 2) {
                SceneActorState_EnterReactionPhase(base, 3);
                SceneActors_StartUnmirroredAnimation(base, &count->animation,
                                                     &count->animationResource, 0x22, 2, 0);
                SceneActors_SpawnRadialBurst(&count->animation.position);
            }
            break;
        case 3:
            if (count->animation.status & 2) {
                SceneActorState_EnterReactionPhase(base, 4);
                SceneActors_StartUnmirroredAnimation(base, &count->animation,
                                                     &count->animationResource, 0x23, 2, 0);
            }
            break;
        case 4:
            if (count->animation.frameIndex == 0xA && count->animation.elapsed == 0) {
                Sound_PlaySongChecked(0x354);
            }
            if (count->animation.status & 2) {
                SceneActorState_EnterReactionPhase(base, 5);
                SceneActors_StartUnmirroredAnimation(base, &count->animation,
                                                     &count->animationResource, 0x24, 2, 0);
            }
            break;
        case 5:
            if (count->animation.status & 2) {
                SceneActorState_EnterReactionPhase(base, 6);
                Bestiary_UnlockEntry(0x4D);
                SceneActors_RunSecondEventScript(base, &count->animation.position);
            }
            break;
        case 6:
        default:
            break;
        case 7:
            count->reactionDelay = 8;
            if (base->reactionTimer > 0xEF) {
                SceneActorState_EnterReactionPhase(base, 5);
            }
            break;
    }
    base->reactionTimer += 1;
    SceneActorState_SetFlags(base, 0xD);
}
