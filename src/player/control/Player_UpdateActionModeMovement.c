#include "global.h"
#include "engine/engine.h"
#include "player/player_status_flags.h"
// confidence=low: action callback table and nearby interaction routines establish the family.
void Player_AccumulateAction(struct Player *, s32);
s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);
void Player_TickModeParticles(struct Player *);
void Player_RequestNearbyEffectTarget(struct Player *);
void Player_ClampAlternateTerrainPosition(struct Player *);
void Player_EmitPeriodicParticles(struct Player *);
s32 Player_CanUseSceneFeature(struct Player *);
void Player_UpdateTimedScriptEvent(struct Player *);
void Player_UpdateDirectionHistory(struct Player *);
void Player_SelectActionSequence(struct Player *);
void Player_UpdateCameraInput(struct Player *, s32);
void Player_RunPendingCallback(struct Player *);
void Player_ApplyDirectionalForce(struct Player *);
void Player_ApplyControlPresentation(struct Player *);
void Player_BlendCameraTarget(struct Player *);
void Player_ClampPositionToStoredTerrainCell(struct Player *);
void Player_UpdateLockedMovement(struct Player *);
s32 Player_IsStatusBit3ActionActive(u16);
void Player_AddControlFlags(struct Player *, u16);
void Player_EnterState(struct Player *, s32, s32);
void PlayerCue_UpdatePeriodicParticles(struct Player *);
u8 *TerrainModifiers_FindCellOverride(s32, s32);
void Player_BeginVariantAction(struct Player *);
void Player_UpdateMovement(struct Player *);
void Player_UpdateResourceDash(struct Player *);
void Player_InvokeStoredCallback(struct Player *);
void Player_UpdateObjectPush(struct Player *);
void Player_UpdateObjectPushRecovery(struct Player *);
void Player_UpdateTetherMovement(struct Player *);
void Player_UpdateFlaggedResourceRecovery(struct Player *);
void Player_UpdateHeldInteraction(struct Player *);
void Player_UpdateHeldEnergyBurst(struct Player *);
void Player_UpdateFormChangeCue(struct Player *);
void Player_UpdateAlternateFormCue(struct Player *);
void Player_UpdateGrabMotion(struct Player *);
void Player_UpdateSpiralRelease(struct Player *);
void Player_UpdateSpiralAfterglow(struct Player *);
void Player_UpdateChargedBurst(struct Player *);
void Player_UpdateSpiralBurst(struct Player *);
void Player_UpdateActionEighteen(struct Player *);
void PileTrap_UpdatePlacementAction(struct Player *);
void PileTrap_UpdateSolarPileRecovery(struct Player *);
void Player_UpdateChargeMotion(struct Player *);
void Player_ResetIdleMotion(struct Player *);
void Player_UpdateMovementFacing(struct Player *);
void Player_UpdateFallPose(struct Player *);
void Player_UpdateInterpolatedMotion(struct Player *);
void Player_UpdateScaleTransition(struct Player *);
void PlayerCue_UpdateCameraDeparture(struct Player *);
void Player_UpdateCountdownAnimation(struct Player *);
void Player_UpdateTerrainRecoil(struct Player *);
void Player_UpdateContactKnockdown(struct Player *);
void Player_UpdateDefeatSlide(struct Player *);
void Player_UpdateDefeatRecoil(struct Player *);
void Player_UpdateDeathSequence(struct Player *);
void Player_UpdateTimedScreenTransition(struct Player *);
void Player_UpdateTimedCuePhase(struct Player *);
void Player_UpdateAttachmentCue(struct Player *);
void Player_UpdateInputCadenceCue(struct Player *);
void Player_UpdateTargetMotion(struct Player *);
static void (*sPlayerActionMovementHandlers[])(struct Player *) = {
    Player_BeginVariantAction,
    Player_UpdateMovement,
    Player_UpdateResourceDash,
    Player_InvokeStoredCallback,
    Player_UpdateObjectPush,
    Player_UpdateObjectPushRecovery,
    Player_UpdateTetherMovement,
    Player_UpdateFlaggedResourceRecovery,
    Player_UpdateHeldInteraction,
    Player_UpdateHeldEnergyBurst,
    Player_UpdateFormChangeCue,
    Player_UpdateAlternateFormCue,
    Player_UpdateGrabMotion,
    Player_UpdateSpiralRelease,
    Player_UpdateSpiralAfterglow,
    NULL,
    Player_UpdateChargedBurst,
    Player_UpdateSpiralBurst,
    Player_UpdateActionEighteen,
    PileTrap_UpdatePlacementAction,
    PileTrap_UpdateSolarPileRecovery,
    Player_UpdateChargeMotion,
    Player_ResetIdleMotion,
    Player_UpdateMovementFacing,
    Player_UpdateFallPose,
    Player_UpdateInterpolatedMotion,
    Player_UpdateScaleTransition,
    PlayerCue_UpdateCameraDeparture,
    Player_UpdateCountdownAnimation,
    Player_UpdateTerrainRecoil,
    Player_UpdateContactKnockdown,
    Player_UpdateDefeatSlide,
    Player_UpdateDefeatRecoil,
    Player_UpdateDeathSequence,
    Player_UpdateTimedScreenTransition,
    Player_UpdateTimedCuePhase,
    Player_UpdateAttachmentCue,
    Player_UpdateInputCadenceCue,
    Player_UpdateTargetMotion,
};
extern s16 gSineTable[];
union ProbePosition {
    struct ContactPosition point;
    struct {
        u32 x : 16, y : 16, z : 16;
    } words;
};
static inline s32 cellIndex(struct ContactPosition *pos)
{
    s32 x = pos->x >> 8, z = pos->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline u8 *cellProperties(s32 index)
{
    u8 *cell = TerrainModifiers_FindCellOverride(index, 1);
    if (cell)
        return cell + 4;
    return gTerrainMap->cells + 12 + index * 4;
}
static inline s32 groundHeight(struct ContactPosition *position)
{
    s32 index = cellIndex(position), height;
    u8 *cell = cellProperties(index);
    u32 kind = *cell >> 4;
    height = (*cell & 15) << 8;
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
static inline s32 scale(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
static inline u32 specialState(struct Player *p)
{
    u32 active = p->active;
    u32 result = 0;
    if (active && p->sceneMode == 5)
        result = 1;
    return result;
}
static inline u32 terrainFlag(struct ContactPosition *pos)
{
    u32 flags = *(u16 *)(cellProperties(cellIndex(pos)) + 2);
    return flags & 4;
}
void Player_UpdateActionModeMovement(struct Player *p)
{
    union ProbePosition pos;
    Player_AddStatusFlags(p, 0x4000);
    switch (p->kind) {
        case 1:
            Player_EmitPeriodicParticles(p);
            if (p->actionMode == PLAYER_MODE_NORMAL || p->actionMode == PLAYER_MODE_SOL_TRANCE) {
                if (Player_CanUseSceneFeature(p))
                    Player_UpdateTimedScriptEvent(p);
            } else if (p->actionMode == PLAYER_MODE_DARK_TRANCE &&
                       !Player_IsSlotInActionTwelveOrThirtyEight(0)) {
                if (p->statusFlags & 0x10)
                    Player_AccumulateAction(p, gGameState->sunLevel);
                if (Player_CanUseSceneFeature(p)) {
                    Player_UpdateTimedScriptEvent(p);
                    Player_TickModeParticles(p);
                }
            }
            Player_UpdateDirectionHistory(p);
            Player_SelectActionSequence(p);
            Player_UpdateCameraInput(p, p->state);
            if (p->stateEntered == 1)
                Player_RunPendingCallback(p);
            Callback_InvokeActor(p, sPlayerActionMovementHandlers[p->state]);
            if (p->movementVelocityLocked)
                *(struct ContactPosition *)&p->body.motion.x = p->lockedVelocity;
            else
                Player_ApplyDirectionalForce(p);
            Player_ApplyControlPresentation(p);
            if (p->cameraOffsetActive)
                Player_BlendCameraTarget(p);
            Player_ClampPositionToStoredTerrainCell(p);
            if (p->actionMode == PLAYER_MODE_DARK_TRANCE)
                Player_RequestNearbyEffectTarget(p);
            Player_ClampAlternateTerrainPosition(p);
            Player_UpdateLockedMovement(p);
            if (p && specialState(p))
                break;
            if (p->actionMode == PLAYER_MODE_SOL_TRANCE)
                break;
            if (p->actionMode == PLAYER_MODE_DARK_TRANCE)
                break;
            {
                u32 enabled = 0;
                if (!Player_IsStatusBit3ActionActive(p->surface.flags) && p->state == 1 &&
                    (p->surface.blocked & 1))
                    if (p->facing & 1)
                        enabled = 1;
                if (enabled) {
                    if (++p->unk4A6 == 5) {
                        s32 angle;
                        pos.point = p->body.position;
                        angle = ((p->facing + 5) & 7) << 5;
                        pos.words.x += scale(gSineTable[(angle + 64) & 255] * 50);
                        pos.words.z += scale(gSineTable[angle] * 50);
                        if ((u32)groundHeight(&pos.point) < (u32)(p->body.position.y + 200) ||
                            terrainFlag(&pos.point))
                            break;
                        p->coordinateAxis = p->facing;
                        p->actionFourEnabled = 0;
                        Player_EnterState(p, 4, 0);
                    }
                } else
                    p->unk4A6 = enabled;
            }
            break;
        case 4:
            p->statusFlags |= 0x40000;
            Player_AddControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER);
            if ((u8)(p->state - 0x1F) > 5) {
                if (p->contactSpecial)
                    Player_EnterState(p, 0x20, 0);
                else
                    Player_EnterState(p, 0x1F, 0);
            }
            if (p->stateEntered == 1)
                Player_RunPendingCallback(p);
            Callback_InvokeActor(p, sPlayerActionMovementHandlers[p->state]);
            Player_ApplyControlPresentation(p);
            break;
        case 2:
            p->statusFlags |= 0x40000;
            Player_AddControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER);
            if (p->stateEntered == 1)
                Player_RunPendingCallback(p);
            Callback_InvokeActor(p, p->triggerAnimationCallback);
            Player_ApplyControlPresentation(p);
            PlayerCue_UpdatePeriodicParticles(p);
            break;
    }
}
