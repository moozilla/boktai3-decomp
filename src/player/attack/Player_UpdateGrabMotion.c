#include "global.h"
#include "player/attack/player_grab.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "player/player.h"
#include "player/core/player_core.h"
#include "objects/scene_object.h"
#include "player/player_status_flags.h"
#include "player/player_slot_status.h"
#include "engine/math/scene_vec_polar.h"

s32 Player_ConsumeStateEntry(struct Player *);
void Sound_PlaySong(u32);
void Player_SetPendingCallback(struct Player *, void *);
void Player_OnGrabMotionExit(struct Player *);
void *ParticlePool_Create(void);
void WirelessGame_ResetCyclingItemLatch(void);
void Player_EmitQueuedEffects(struct Player *);
void Player_NotifyActionCategories(struct Player *);
void Player_AddControlFlags(struct Player *, u32);
void Player_SetActionPhase(struct Player *, u8);
s32 ActorVariant_GetTableValue(u32, u32);
s32 PlayerAnimation_SelectSecondaryKeyframes(struct Player *, s32, s32);
s32 Math_Atan2(s32, s32);
void Player_UpdateFacingSide(struct Player *);
void ParticlePool_EmitTriple(void *, void *, u32, u32);
void SceneParticle_CreateDefaultPriority(void *, void *, u32, u32, u32);
void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, u32);
void TemporaryAnimationPool_CreateEntry(void *, u32, u32, u32, u32);
void PlayerCue_InitAttackCollider(struct Player *, void *, u32, u32);
void ActorSequence_Begin(struct Player *, u32, u32);
u32 Sqrt(u32);
s32 Div(s32, s32);
s32 Player_ScaleLevelValue(s32, s32);

static inline u16 PlayerGrab_GetFrame(struct Player *p)
{
    return p->tetherFrame;
}

static inline s32 PlayerGrab_Fx4(s32 value)
{
    return value >= 0 ? value >> 4 : -((-value) >> 4);
}

static inline void PlayerGrab_SetFacing(struct Player *p, s32 quarter)
{
    if (quarter > 1) {
        p->heading = 3 - quarter;
        p->side = 1;
    } else {
        p->heading = quarter;
        p->side = 0;
    }
}

static inline void PlayerGrab_CopyPosition(struct Player *p)
{
    p->secondaryAnimation.position = *(struct ContactPosition *)&p->position;
}

static inline void PlayerGrab_StartFlash(struct Player *p)
{
    p->actionEighteenParameter = PLAYER_CHARGE_FLASH_PALETTE;
    p->actionEighteenDuration = 32;
}

/* Dark Fang reaches for a target, drains it and returns to the player. */
void Player_UpdateGrabMotion(struct Player *p)
{
    if (Player_ConsumeStateEntry(p)) {
        gPlayerGrabDrainCount = 0;
        gPlayerGrabRepeatQueued = 0;
        gPlayerGrabReleasePending = 0;
        Player_SetPositionResetDuration(p, 0);
        gPlayerGrabTarget = NULL;
        PlayerGrab_StartFlash(p);
        Sound_PlaySong(0x39E);
        AnimSprite_Show(&p->secondaryAnimation);
        p->secondaryAnimation.position = p->animation.position;
        p->secondaryAnimation.paletteBank = p->animation.paletteBank;
        p->secondaryAnimation.palette = p->animation.palette;
        p->movementStart = p->position;
        Player_SetPendingCallback(p, Player_OnGrabMotionExit);
        if (p->unkA88[0] == 0)
            p->unkA88[0] = (u32)ParticlePool_Create();
        if (gEngineFlags & 0x1000)
            WirelessGame_ResetCyclingItemLatch();
        Player_EmitQueuedEffects(p);
        Player_NotifyActionCategories(p);
    }
    Player_AddControlFlags(p, 9);
    p->statusFlags = Player_ReadStatusBits(&p->statusFlags, ~0x4000) | 0x60000;
    switch (p->tetherPhase) {
        case 0: {
            if ((p->tetherFrame & 7) < 7 - (p->tetherFrame >> 3))
                PlayerAnimation_SelectSecondaryKeyframes(
                    p, ActorVariant_GetTableValue(p->actionMode, 0), 0x40);
            else
                PlayerAnimation_SelectSecondaryKeyframes(p, 0xE9, 0x40);
            PlayerGrab_CopyPosition(p);
            gPlayerGrabTarget = Player_FindNearestVisibleTarget(p);
            if (!gPlayerGrabTarget) {
                Player_AddStatusFlags(p, 0x4000);
            } else {
                Player_SetActionPhase(p, 1);
                Sound_PlaySong(0x53C);
            }
            p->tetherFrame++;
            if (p->tetherFrame <= 0x1D)
                return;
            gPlayerGrabTarget = Player_FindNearestVisibleTarget(p);
            if (gPlayerGrabTarget)
                return;
            Player_SetActionPhase(p, 5);
            return;
        }
        case 1: {
            s32 dx =
                MotionTarget_GetPosition(gPlayerGrabTarget)->x - p->secondaryAnimation.position.x;
            s32 dy;
            s32 dz;
            s32 angle;
            dy = MotionTarget_GetPosition(gPlayerGrabTarget)->y - p->secondaryAnimation.position.y;
            dz = MotionTarget_GetPosition(gPlayerGrabTarget)->z - p->secondaryAnimation.position.z;
            angle = Math_Atan2(dx, dz);
            if (dx * dx + dz * dz + dy * dy <= 0x8FF) {
                if (gPlayerGrabTarget->flags & 1) {
                    gPlayerGrabTarget = NULL;
                    Player_SetActionPhase(p, 5);
                } else {
                    s32 accepted = PlayerGrab_Hit(gPlayerGrabTarget, PLAYER_GRAB_BITE, 0);
                    gGameState->unk600 += 8;
                    gPlayerGrabReleasePending = 1;
                    if (accepted == 0) {
                        gPlayerGrabTarget = NULL;
                        Player_SetActionPhase(p, 5);
                    } else {
                        p->facing = (((angle + 0x20) & 0xFF) >> 6) * 2 + 3 & 7;
                        if (!(gPlayerGrabTarget->flags & MOTION_TARGET_COLLIDER))
                            gPlayerGrabTarget->target.actor->direction = ((p->facing + 5) & 7) << 5;
                        PlayerGrab_SetFacing(p, ((angle + 0x60) & 0xFF) >> 6);
                        PlayerAnimation_SelectSecondaryKeyframes(p, 0xF0, 0x40);
                        Player_SetActionPhase(p, 2);
                    }
                }
            } else {
                if (dy > 0x18)
                    p->secondaryAnimation.position.y += 0x18;
                else if (dy < -0x18)
                    p->secondaryAnimation.position.y -= 0x18;
                p->secondaryAnimation.position.x +=
                    SceneVec_TruncateComponent(gSineTable[(angle + 0x40) & 255] * 24);
                p->secondaryAnimation.position.z +=
                    SceneVec_TruncateComponent(gSineTable[angle & 255] * 24);
                p->facing = ((((angle + 0x20) & 0xFF) >> 6) * 2 + 3) & 7;
                PlayerGrab_SetFacing(p, ((angle + 0x60) & 0xFF) >> 6);
                PlayerAnimation_SelectSecondaryKeyframes(p, 0xEE, 0x40);
                p->tetherFrame++;
                if (p->tetherFrame > 0x59)
                    Player_SetActionPhase(p, 6);
            }
            ParticlePool_EmitTriple((void *)p->unkA88[0], &p->secondaryAnimation.position,
                                    (angle + 0x80) & 0xFF, 1);
            return;
        }
        case 2: {
            s32 animationDone;
            s32 damage;
            if (gPlayerGrabTarget->flags & 1) {
                PlayerGrab_Hit(gPlayerGrabTarget, PLAYER_GRAB_RELEASE, 60);
                gPlayerGrabTarget = NULL;
                Player_UpdateFacingSide(p);
                PlayerAnimation_SelectSecondaryKeyframes(p, 0xE9, 0x40);
                Player_SetActionPhase(p, 6);
                return;
            }
            if (gPlayerGrabDrainCount <= 3 && p->statusValue) {
                if ((p->inputKeys[1] & 2) ||
                    ((p->inputKeys[1] & 1) && p->historyDirectionMode == 1))
                    gPlayerGrabRepeatQueued = 1;
            }
            animationDone = PlayerAnimation_SelectSecondaryKeyframes(p, 0xF0, 0x40);
            if (p->secondaryAnimation.frameIndex == 5 && p->secondaryAnimation.elapsed == 0) {
                s32 amount;
                s32 base;
                s32 hitResult;
                struct SceneExtent vec;
                if (gEngineFlags & 0x1000)
                    amount = 30;
                else
                    amount = Player_ScaleLevelValue(2, 0x60);
                hitResult = PlayerGrab_Hit(gPlayerGrabTarget, PLAYER_GRAB_BITE, amount);
                if (hitResult != 1) {
                    gPlayerGrabTarget = NULL;
                    Player_UpdateFacingSide(p);
                    Player_SetActionPhase(p, 6);
                    return;
                }
                Sound_PlaySong(0x39F);
                base = ((p->facing + 5) & 7) << 5;
                vec.x = SceneVec_TruncateComponent(gSineTable[(base + 0x40) & 255] * 64);
                vec.y = 0xE6;
                vec.z = SceneVec_TruncateComponent(gSineTable[base & 255] * 64);
                SceneParticle_CreateDefaultPriority(&p->secondaryAnimation.position, &vec, 0, 0, 1);
                {
                    u32 link = gEngineFlags & 0x1000;
                    damage = amount;
                    if (link)
                        damage = 10;
                }
                p->currentStatA += damage;
                if (p->currentStatA >= p->maximumStatA) {
                    damage = p->maximumStatA - p->currentStatA;
                    p->currentStatA = p->maximumStatA;
                }
                if (damage > 0)
                    DamageNumberDisplay_Show(&p->collider, damage, 1,
                                             &p->secondaryAnimation.position,
                                             &p->movementRequestTarget, 0);
                gPlayerGrabDrainCount++;
                return;
            }
            if (animationDone == 0)
                return;
            if (gPlayerGrabRepeatQueued) {
                Player_SetActionPhase(p, 2);
            } else {
                Player_AddControlFlags(p, 8);
                PlayerGrab_Hit(gPlayerGrabTarget, PLAYER_GRAB_RELEASE, 60);
                gPlayerGrabTarget = NULL;
                Player_SetActionPhase(p, 6);
            }
            gPlayerGrabRepeatQueued = 0;
            return;
        }
        case 3: {
            u16 frame = PlayerGrab_GetFrame(p);
            struct SceneVec vec;
            if (frame == 0) {
                p->targetOrbitAngle = p->unk2D;
                Sound_PlaySong(0x4F6);
                Sound_PlaySong(0x576);
            }
            frame = PlayerGrab_GetFrame(p);
            if (frame > 5) {
                u32 radius;
                p->targetOrbitAngle += 0x12 + (frame >> 1);
                radius = PlayerGrab_GetFrame(p) + 0x4B;
                SceneVec_SetPolarXZ(&vec, p->targetOrbitAngle, radius * 2);
            } else if (frame == 5) {
                p->targetOrbitAngle += 0x40;
                SceneVec_SetPolarXZ(&vec, p->targetOrbitAngle,
                                    (PlayerGrab_GetFrame(p) >> 1) + 0x14);
            } else {
                SceneVec_SetPolarXZ(&vec, p->targetOrbitAngle, (frame >> 1) + 0x28);
            }
            p->secondaryAnimation.position.x += vec.x;
            p->secondaryAnimation.position.z += vec.z;
            p->secondaryAnimation.position.x += p->lockedVelocity.x;
            p->secondaryAnimation.position.z += p->lockedVelocity.z;
            ParticlePool_EmitTriple((void *)p->unkA88[0], &p->secondaryAnimation.position,
                                    (p->targetOrbitAngle + 0xA0) & 0xFF, 1);
            {
                s32 quarter;

                /* During the orbit the game writes the full angle before folding it. */
                p->heading = p->targetOrbitAngle;
                quarter = ((p->targetOrbitAngle + 0x60) >> 6) & 3;
                if (quarter > 1) {
                    p->heading = 3 - quarter;
                    p->side = 1;
                } else {
                    p->heading = quarter;
                    p->side = 0;
                }
            }
            PlayerAnimation_SelectSecondaryKeyframes(p, 0xEE, 0x40);
            if ((p->tetherFrame & 3) == 0)
                TemporaryAnimationPool_CreateEntry(&p->secondaryAnimation, 0x10, 0x200,
                                                   p->menuStatusValues[0], 0);
            PlayerCue_InitAttackCollider(p, &p->secondaryAnimation.position, 2, 0x20);
            p->tetherFrame++;
            if (p->tetherFrame > 0x23)
                Player_SetActionPhase(p, 4);
            return;
        }
        case 4:
            ActorSequence_Begin(p, 0, 0);
            return;
        case 5:
            PlayerGrab_StartFlash(p);
            Player_UpdateFacingSide(p);
            PlayerAnimation_SelectSecondaryKeyframes(p, 0xE9, 0x40);
            p->tetherFrame++;
            if (p->tetherFrame > 0x1F)
                ActorSequence_Begin(p, 0, 0);
            PlayerGrab_CopyPosition(p);
            Player_AddStatusFlags(p, 0x4000);
            return;
        case 6: {
            s32 angle;
            Player_AddControlFlags(p, 8);
            if (p->tetherFrame == 0) {
                s32 dx = p->movementStart.x - p->secondaryAnimation.position.x;
                s32 dz = p->movementStart.z - p->secondaryAnimation.position.z;
                s32 speed = Div((u32)((u16)Sqrt(dx * dx + dz * dz)) << 4, 12);
                speed = PlayerGrab_Fx4(speed);
                p->cueSpeed = speed;
                PlayerGrab_StartFlash(p);
            }
            Player_UpdateFacingSide(p);
            PlayerAnimation_SelectSecondaryKeyframes(p, 0xE9, 0x40);
            angle = Math_Atan2(p->movementStart.x - p->secondaryAnimation.position.x,
                               p->movementStart.z - p->secondaryAnimation.position.z);
            p->secondaryAnimation.position.x +=
                SceneVec_TruncateComponent(gSineTable[(angle + 0x40) & 255] * p->cueSpeed);
            p->secondaryAnimation.position.z +=
                SceneVec_TruncateComponent(gSineTable[angle & 255] * p->cueSpeed);
            p->terrainRecoveryCounter =
                SceneVec_TruncateComponent(gSineTable[((p->tetherFrame + 4) << 3) & 255] << 6);
            p->tetherFrame++;
            if (p->tetherFrame > 0xB) {
                p->terrainRecoveryCounter = 0;
                Sound_PlaySong(0x1B0);
                Player_SetActionPhase(p, 7);
            }
            return;
        }
        case 7:
            if (PlayerAnimation_SelectSecondaryKeyframes(p, 0xDA, 0x40))
                ActorSequence_Begin(p, 0, 0);
            return;
    }
}
