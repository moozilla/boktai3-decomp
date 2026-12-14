#include "global.h"
#include "engine/math/random.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

#include "engine/engine.h"
#include "player/player.h"
#include "scene/collision/contact_position.h"
#include "scene/terrain/terrain_sampling.h"
#include "engine/math/math_shift.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

// confidence=low: moves a requested player position and eventually restores player control.
void Player_BeginPositionRequest(void *, void *, u32, u32, u32, u32, u32, u32, u32);
void Player_ApplyPositionRequest(void *, void *, u32, u32, u32, u32, s32, u32);
void Hresvelgr_SelectPlayerAnimation(void *, u32);
void Hresvelgr_SetAnimation(void *, void *, void *, u32, u32, u32);
s32 Math_ApproachEighth(s32, s32);
void Camera_RequestShake(u32);
u8 *TerrainModifiers_FindCellOverride(s32, s32);
static inline u8 PlayerCanMove(struct Player *player, u32 mask)
{
    u32 flags = player->statusFlags & mask;
    u8 result = 0;
    if (!flags)
        result = 1;
    return result;
}
static inline u32 PlayerHasFlag(struct Player *player, u32 mask)
{
    return player->statusFlags & mask;
}
static inline void AddVector(struct ContactPosition *out, struct ContactPosition *a,
                             struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}
static inline u8 *CellProperties(s32 cell)
{
    u8 *p = TerrainModifiers_FindCellOverride(cell, 1);
    if (p)
        return p + 4;
    return (cell * 4 + 12) + gTerrainMap->cells;
}
static inline void PolarUnitVector(struct ContactPosition *out, u32 angle)
{
    s32 value;
    s32 magnitude;
    angle &= 255;
    magnitude = 256;
    value = gSineTable[(angle + 64) & 255] * magnitude;
    out->x = Math_ShiftTowardZero(value, 12);
    out->y = 0;
    value = gSineTable[angle & 255] * magnitude;
    out->z = Math_ShiftTowardZero(value, 12);
}
static inline void FindReleaseTarget(void *object, struct ContactPosition *out)
{
    struct HresvelgrTravelActor *actor = object;
    u32 blockedMask = 0x81;
    if (out) {
        s32 cell = Terrain_GetCellIndex(&actor->base.body.position);
        if (!((*((u16 *)(CellProperties(cell) + 2))) & blockedMask)) {
            *out = actor->base.body.position;
            out->x = (out->x & (~255)) + 128;
            out->z = (out->z & (~255)) + 128;
        } else {
            s32 i;
            for (i = 0; i <= 3; i++) {
                s32 neighbor = cell + gTerrainMap->neighborOffsets[i & 3];
                if (!((*((u16 *)(CellProperties(neighbor) + 2))) & blockedMask)) {
                    PolarUnitVector(out, (i << 6) + 192);
                    AddVector(out, &actor->base.body.position, out);
                    out->x = (out->x & (~255)) + 128;
                    out->z = (out->z & (~255)) + 128;
                    return;
                }
            }

            Hresvelgr_SetTravelVector(out, 0xb54, 0, 0xb54);
        }
    }
}

void Hresvelgr_UpdatePlayerRelease(struct HresvelgrTravelActor *actor, u32 tick)
{
    struct HresvelgrTravelActor *saved = actor;
    struct BossActionState *action = &actor->action;
    u32 mask;
    struct ContactPosition *requested;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        if (PlayerCanMove(actor->base.players[0], 0x40000)) {
            Player_BeginPositionRequest(actor->base.players[0], actor->base.playerPositions[0], 0,
                                        0, 0, 0, 1, 0, 64);
            ActionState_Reset(action);
            Sound_PlaySong(0x3dc);
        } else
            ActionState_SetState(action, 6);
    }
    mask = 0x200008;
    saved->base.actionFlags |= mask;
    switch (action->state) {
        case 0:
            if ((++action->frame) > 1) {
                if (PlayerHasFlag(actor->base.players[0], 0x1000))
                    ActionState_AdvanceState(action);
                else
                    ActionState_SetState(action, 6);
            }
            break;

        case 1:
            if (!action->frame) {
                Hresvelgr_SelectPlayerAnimation(actor, 0);
                requested = actor->base.playerPositions[0];
                saved->savedPosition = *requested;
                action->frame = 1;
            }
            if (actor->base.animationFinished)
                ActionState_AdvanceState(action);
            break;

        case 2:
            if (!action->frame) {
                Hresvelgr_SelectPlayerAnimation(actor, 1);
                ContactPosition_Set(&saved->delta, 0, 72, 0);
                FindReleaseTarget(saved, &saved->target);
                action->frame = 1;
            }
            if (saved->delta.y < 0)
                ActionState_AdvanceState(action);
            else {
                struct ContactPosition delta;
                s32 x = (Random_NextSample() >> 3) & 31;
                s32 z = (Random_NextSample() >> 3) & 31;
                ContactPosition_Set(&delta, x - 16, 0, z - 16);
                actor->base.body.motion = saved->delta;
                saved->delta.y--;
                if (tick & 1)
                    HresvelgrMotion_CreateWithDelta(&saved->animation.position, &delta,
                                                    (Random_NextSample() >> 5) % 4, 64);
                actor->base.body.motion.x =
                    Math_ApproachEighth(actor->base.body.position.x, saved->target.x) -
                    actor->base.body.position.x;
                actor->base.body.motion.z =
                    Math_ApproachEighth(actor->base.body.position.z, saved->target.z) -
                    actor->base.body.position.z;
            }
            break;

        case 3: {
            if (!action->frame) {
                Hresvelgr_SelectPlayerAnimation(actor, 2);
                action->frame = 1;
                Sound_PlaySong(0x3dd);
            }
            if (actor->base.body.position.y <=
                (u32)Terrain_SampleHeight(&actor->base.body.position)) {
                actor->base.body.position.y = Terrain_SampleHeight(&actor->base.body.position);
                ActionState_AdvanceState(action);
            } else {
                struct ContactPosition delta;
                s32 x = (Random_NextSample() >> 3) & 31;
                s32 z = (Random_NextSample() >> 3) & 31;
                ContactPosition_Set(&delta, x - 16, 0, z - 16);
                if (tick & 1)
                    HresvelgrMotion_CreateWithDelta(&saved->animation.position, &delta,
                                                    (Random_NextSample() >> 5) % 4, 64);
                actor->base.body.motion = saved->delta;
                saved->delta.y--;
            }
            break;
        }

        case 4: {
            u32 remaining;
            if (!action->frame)
                Sound_PlaySong(0x3df);
            remaining = 30 - action->frame;
            Camera_RequestShake((remaining * remaining) >> 2);
            if ((++action->frame) > 29) {
                Sound_PlaySong(0x4f4);
                ActionState_AdvanceState(action);
            }
            break;
        }

        case 5:
            if (!action->frame) {
                Hresvelgr_SetAnimation(saved, &saved->animation, &saved->animationData, 12, 2, 0);
                Player_ApplyPositionRequest(gPlayers[0], &actor->base.body.position, 1,
                                            actor->base.body.direction, 50, 0, saved->releaseHeight,
                                            0);
                action->frame = 1;
            }
            if (actor->base.animationFinished)
                ActionState_AdvanceState(action);
            break;

        case 6:
            actor->base.actionFinished = 1;
            break;
    }
}
