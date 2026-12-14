#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/math/scene_vec.h"
#include "player/player.h"
#include "player/attack/player_tether.h"
#include "scene/collision/contact_position.h"
#include "engine/math/random.h"
#include "player/player_status_flags.h"
#include "player/player_slot_status.h"
#include "player/target_registry/target_selection.h"

u32 Player_ConsumeStateEntry(void *);
void *ParticlePool_Create(void);
void Player_OnTargetMotionExit(struct Player *);
void Player_SetPendingCallback(void *, void *);
void WirelessGame_ResetCyclingItemLatch(void);
void Player_EmitQueuedEffects(void *);
void Player_NotifyActionCategories(void *);
void Player_AddControlFlags(void *, u32);
void Player_SetActionPhase(void *, u8);
void Player_SetFacingFromAngle(void *, s32);
s32 Math_Atan2(s32, s32);
void Anim_SetKeyframes(struct AnimSprite *, struct AnimSpriteResource *, u16, u16, u16);
s32 Anim_Step(struct AnimSprite *, void *);
void ParticlePool_EmitTriple(void *, void *, s32, s32);
u32 DebrisMote_Create(void *, void *, s32, s32);
void PlayerCue_InitAttackCollider(void *, void *, s32, s32);
s32 Div(s32, s32);
void *TemporaryAnimationPool_CreateEntry(void *, u32, u32, s32, const void *);
void Player_UpdateFacingSide(void *);
void Player_EnterState(void *, s32, s32);

static inline void PlayerMotion_SetPolar(struct ContactPosition *out, u16 angle, s32 magnitude)
{
    out->x = SceneVec_TruncateComponent(gSineTable[(angle + 64) & 255] * magnitude);
    out->y = 0;
    out->z = SceneVec_TruncateComponent(gSineTable[angle & 255] * magnitude);
}

static inline void PlayerMotion_AddOrigin(struct ContactPosition *offset,
                                          const struct ContactPosition *origin)
{
    offset->x += origin->x;
    offset->y += origin->y;
    offset->z += origin->z;
}

#define PLAYER_START_ANIM(A0, A1, N, F)                                                            \
    {                                                                                              \
        if (p->heading == 0) {                                                                     \
            struct AnimSprite *channel = &p->secondaryAnimation;                                   \
            void *data = p->animationData;                                                         \
            Anim_SetKeyframes(channel, data, A0, N, F);                                            \
        } else {                                                                                   \
            struct AnimSprite *channel = &p->secondaryAnimation;                                   \
            void *data = p->animationData;                                                         \
            Anim_SetKeyframes(channel, data, A1, N, F);                                            \
        }                                                                                          \
        {                                                                                          \
            struct AnimSprite *flagChannel = &p->secondaryAnimation;                               \
            if (p->side)                                                                           \
                flagChannel->flags |= 4;                                                           \
            else                                                                                   \
                flagChannel->flags &= ~4;                                                          \
        }                                                                                          \
    }

#define PLAYER_START_ANIM_SHARED(A0, A1, N, F)                                                     \
    {                                                                                              \
        if (p->heading == 0) {                                                                     \
            animation = &p->secondaryAnimation;                                                    \
            data = p->animationData;                                                               \
            Anim_SetKeyframes(animation, data, A0, N, F);                                          \
        } else {                                                                                   \
            animation = &p->secondaryAnimation;                                                    \
            data = p->animationData;                                                               \
            Anim_SetKeyframes(animation, data, A1, N, F);                                          \
        }                                                                                          \
        if (p->side)                                                                               \
            animation->flags |= 4;                                                                 \
        else                                                                                       \
            animation->flags &= ~4;                                                                \
    }

union PlayerMotionPosition {
    struct ContactPosition value;
    s16 coordinates[3];
};
struct PlayerMotionCounter {
    u16 value : 16;
};

/* Dash to a selected target, chain strikes while requested and return. */
void Player_UpdateTargetMotion(struct Player *p)
{
    union PlayerMotionPosition vel, particlePosition, vel2, particlePosition2;

    if (Player_ConsumeStateEntry(p)) {
        if (p->unkA88[0] == 0)
            p->unkA88[0] = (u32)ParticlePool_Create();
        p->cueSpeed = 50;
        gPlayerMotionTarget = Player_SelectNearestMotionTarget(p, 1000000, 0);
        gPlayerChainStrikeQueued = 0;
        gPlayerChainInputEarly = 0;
        p->movementStart = p->body.position;
        p->secondaryAnimation.position = p->animation.position;
        AnimSprite_Show(&p->secondaryAnimation);
        Player_SetPendingCallback(p, Player_OnTargetMotionExit);
        if (gEngineFlags & 0x1000)
            WirelessGame_ResetCyclingItemLatch();
        Player_EmitQueuedEffects(p);
        Player_NotifyActionCategories(p);
    }

    p->secondaryAnimation.paletteBank = p->animation.paletteBank;
    p->secondaryAnimation.palette = p->animation.palette;
    Player_AddControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE | PLAYER_CONTROL_SUSPEND_COLLIDER);
    p->statusFlags = Player_ReadStatusBits(&p->statusFlags, ~0x4000) | 0x60000;

    switch (p->statePhase) {
        case 0: {
            s32 dx, dy;
            s32 frame;
            if (gPlayerMotionTarget == 0) {
                Sound_PlaySong(0x124);
                Player_SetActionPhase(p, 5);
                break;
            }
            frame = p->stateFrame;
            if (frame == 0) {
                dx = MotionTarget_GetPosition(gPlayerMotionTarget)->x -
                     p->secondaryAnimation.position.x;
                dy = MotionTarget_GetPosition(gPlayerMotionTarget)->z -
                     p->secondaryAnimation.position.z;
                Player_SetFacingFromAngle(p, Math_Atan2(dx, dy));
                if (p->heading == 0) {
                    struct AnimSprite *channel = &p->secondaryAnimation;
                    Anim_SetKeyframes(channel, p->animationData, 0x1A1, 1, 0);
                } else {
                    struct AnimSprite *channel = &p->secondaryAnimation;
                    Anim_SetKeyframes(channel, p->animationData, 0x1A6, 1, 0);
                }
                {
                    struct AnimSprite *channel = &p->secondaryAnimation;
                    if (p->side)
                        channel->flags |= 4;
                    else
                        channel->flags &= ~4;
                }
            }
            Anim_Step(&p->secondaryAnimation, p->animationData);
            p->stateFrame++;
            if (p->stateFrame > 10)
                Player_SetActionPhase(p, 1);
            break;
        }
        case 1: {
            s32 dx, dy, ang, q, r0, r1;
            struct PlayerMotionCounter count;
            u16 frame;
            struct AnimSprite *animation;
            dx =
                MotionTarget_GetPosition(gPlayerMotionTarget)->x - p->secondaryAnimation.position.x;
            dy =
                MotionTarget_GetPosition(gPlayerMotionTarget)->z - p->secondaryAnimation.position.z;
            ang = Math_Atan2(dx, dy);
            ParticlePool_EmitTriple((void *)p->unkA88[0], &p->secondaryAnimation.position,
                                    (ang + 0x80) & 0xFF, 0);
            count.value = p->stateFrame;
            frame = count.value;
            animation = &p->secondaryAnimation;
            if (frame == 0) {
                Player_SetFacingFromAngle(p, ang);
                Sound_PlaySong(0x4F5);
                if (p->heading == 0)
                    Anim_SetKeyframes(animation, p->animationData, 0x1A2, 1, 0);
                else
                    Anim_SetKeyframes(animation, p->animationData, 0x1A7, 1, 0);
                if (p->side)
                    animation->flags |= 4;
                else
                    animation->flags &= ~4;
            }
            Anim_Step(animation, p->animationData);
            if (dx * dx + dy * dy < p->cueSpeed * p->cueSpeed) {
                p->facing = (((ang + 0x20) & 0xFF) >> 6) * 2 + 3 & 7;
                p->secondaryAnimation.position.y = MotionTarget_GetPosition(gPlayerMotionTarget)->y;
                Player_SetFacingFromAngle(p, ang);
                Player_SetActionPhase(p, 2);
                {
                    struct ContactPosition *velocity;
                    r0 = Random_NextSample() & 0xFF;
                    {
                        s32 raw = Random_NextSample();
                        raw &= 31;
                        velocity = &vel.value;
                        r1 = raw - 16;
                    }
                    {
                        s32 x = SceneVec_TruncateComponent(gSineTable[(r0 + 0x40) & 0xFF] * r1);
                        velocity->x = x;
                        velocity->y = 0;
                        velocity->z = SceneVec_TruncateComponent(gSineTable[r0] * r1);
                    }
                }
                {
                    s32 verticalSpeed = (Random_NextSample() & 0x3F) * 2 - 0x30;
                    vel.value.y = verticalSpeed;
                }
                {
                    particlePosition.value = *MotionTarget_GetPosition(gPlayerMotionTarget);
                    particlePosition.value.y += 30;
                    DebrisMote_Create(&particlePosition.value, &vel.value, 60, 1);
                }
            } else {
                p->secondaryAnimation.position.x +=
                    SceneVec_TruncateComponent(gSineTable[(ang + 0x40) & 0xFF] * p->cueSpeed);
                {
                    u16 speed = p->cueSpeed;
                    p->secondaryAnimation.position.z +=
                        SceneVec_TruncateComponent(gSineTable[ang & 0xFF] * speed);
                }
                p->facing = (((ang + 0x20) & 0xFF) >> 6) * 2 + 3 & 7;
                if (Div(p->movementDuration, 2) < p->stateFrame) {
                    p->secondaryAnimation.position.y -= 0x50;
                    if (p->secondaryAnimation.position.y <
                        MotionTarget_GetPosition(gPlayerMotionTarget)->y)
                        p->secondaryAnimation.position.y =
                            MotionTarget_GetPosition(gPlayerMotionTarget)->y;
                } else {
                    p->secondaryAnimation.position.y += 0x50;
                    if (p->secondaryAnimation.position.y >
                        MotionTarget_GetPosition(gPlayerMotionTarget)->y + 1000)
                        p->secondaryAnimation.position.y =
                            MotionTarget_GetPosition(gPlayerMotionTarget)->y + 1000;
                }
                q = ((ang + 0x60) & 0xFF) >> 6;
                if (q > 1) {
                    p->heading = 3 - q;
                    p->side = 1;
                } else {
                    p->heading = q;
                    p->side = 0;
                }
                p->stateFrame++;
                if (p->stateFrame > 0x59)
                    Player_SetActionPhase(p, 6);
            }
            if (p->inputKeys->pressed & B_BUTTON)
                gPlayerChainInputEarly = 1;
            if (p->historyDirectionMode == 1 && (p->inputKeys->pressed & A_BUTTON))
                gPlayerChainInputEarly = 1;
            PlayerCue_InitAttackCollider(p, &p->secondaryAnimation.position, 1, 0x60);
            break;
        }
        case 2: {
            s32 dx, dy, ang, r0, r1;
            if (p->stateFrame == 0) {
                Sound_PlaySong(0x4FB);
                dx = MotionTarget_GetPosition(gPlayerMotionTarget)->x -
                     p->secondaryAnimation.position.x;
                dy = MotionTarget_GetPosition(gPlayerMotionTarget)->z -
                     p->secondaryAnimation.position.z;
                if (dx * dx + dy * dy > 0x9C4) {
                    ang = Math_Atan2(dx, dy);
                    Player_SetFacingFromAngle(p, ang);
                    p->secondaryAnimation.position.x =
                        MotionTarget_GetPosition(gPlayerMotionTarget)->x +
                        SceneVec_TruncateComponent(gSineTable[(ang + 0x40) & 0xFF] * 0x32);
                    p->secondaryAnimation.position.z =
                        MotionTarget_GetPosition(gPlayerMotionTarget)->z +
                        SceneVec_TruncateComponent(gSineTable[ang & 0xFF] * 0x32);
                }
                gPlayerChainStrikeQueued = 0;
            }
            if (p->stateFrame == 5)
                PLAYER_START_ANIM(0x1A3, 0x1A8, 2, 0);
            if ((p->stateFrame & 1) == 0) {
                struct ContactPosition *velocity;
                r0 = Random_NextSample() & 0xFF;
                {
                    s32 raw = Random_NextSample() & 0x1F;
                    velocity = &vel2.value;
                    r1 = raw - 16;
                }
                {
                    s32 rawX = gSineTable[(r0 + 0x40) & 0xFF] * r1;
                    velocity->x = SceneVec_TruncateComponent(rawX);
                }
                velocity->y = 0;
                velocity->z = SceneVec_TruncateComponent(gSineTable[r0] * r1);
                vel2.value.y = (Random_NextSample() & 0x3F) * 2 - 0x30;
                {
                    particlePosition2.value = *MotionTarget_GetPosition(gPlayerMotionTarget);
                    particlePosition2.value.y += 30;
                    DebrisMote_Create(&particlePosition2.value, &vel2.value, 60, 1);
                }
            }
            p->stateFrame++;
            if (p->stateFrame > 0x19) {
                if (gPlayerChainStrikeQueued != 0 && gPlayerChainInputEarly == 0 &&
                    p->tranceTime != 0) {
                    gPlayerMotionTarget = Player_SelectNearestMotionTarget(p, 1000000, 0);
                    if (gPlayerMotionTarget != 0) {
                        p->cueSpeed += 0x32;
                        if (p->cueSpeed > 0xC8)
                            p->cueSpeed = 0xC8;
                        Player_SetActionPhase(p, 1);
                        break;
                    }
                }
                Player_SetActionPhase(p, 6);
                break;
            }
            if (p->inputKeys->pressed & B_BUTTON)
                gPlayerChainStrikeQueued = 1;
            if (p->historyDirectionMode == 1 && (p->inputKeys->pressed & A_BUTTON))
                gPlayerChainStrikeQueued = 1;
            break;
        }
        case 3: {
            struct AnimSprite *animation;
            void *data;
            struct ContactPosition vec;
            u16 frame = PlayerTether_BeginOrbit(p, PLAYER_TETHER_DASH);
            if (frame > PLAYER_TETHER_PIVOT_FRAME) {
                p->targetOrbitAngle += 18 + (frame >> 1);
                SceneVec_SetPolarXZ(&vec, p->targetOrbitAngle, PlayerTether_ExtendedRadius(p));
            } else if (frame == PLAYER_TETHER_PIVOT_FRAME) {
                p->targetOrbitAngle += 64;
                SceneVec_SetPolarXZ(&vec, p->targetOrbitAngle, PlayerTether_PivotRadius(p));
            } else {
                SceneVec_SetPolarXZ(&vec, p->targetOrbitAngle, (frame >> 1) + 40);
            }
            p->secondaryAnimation.position.x += vec.x;
            p->secondaryAnimation.position.z += vec.z;
            p->secondaryAnimation.position.x += p->lockedVelocity.x;
            p->secondaryAnimation.position.z += p->lockedVelocity.z;
            ParticlePool_EmitTriple((void *)p->unkA88[0], &p->secondaryAnimation.position,
                                    (p->targetOrbitAngle + 0xA0) & 0xFF, PLAYER_TETHER_DASH);
            Player_SetFacingFromAngle(p, p->targetOrbitAngle);
            PLAYER_START_ANIM_SHARED(0x1A2, 0x1A7, 1, 1);
            Anim_Step(animation, data);
            if ((p->stateFrame & 3) == 0)
                TemporaryAnimationPool_CreateEntry(animation, 0x10, 0x200, p->menuStatusValues[0],
                                                   0);
            PlayerCue_InitAttackCollider(p, &p->secondaryAnimation.position, 1, 0x20);
            p->stateFrame++;
            if (p->stateFrame > 0x1D)
                Player_SetActionPhase(p, 4);
            break;
        }
        case 4: {
            s32 dx, dy, ang;
            if (p->stateFrame == 0) {
                p->targetOrbitAngle = PlayerTether_RoundToQuarter(p->body.direction);
                ang = (p->targetOrbitAngle - 0x80) & 0xFF;
                PlayerMotion_SetPolar(&p->secondaryAnimation.position, ang, 0x100);
                PlayerMotion_AddOrigin(&p->secondaryAnimation.position, &p->body.position);
            }
            dx = p->body.position.x - p->secondaryAnimation.position.x;
            dy = p->body.position.z - p->secondaryAnimation.position.z;
            ang = Math_Atan2(dx, dy);
            if (dx * dx + dy * dy <= 0xE0F) {
                p->secondaryAnimation.position = p->body.position;
                Player_SetActionPhase(p, 7);
            } else {
                p->secondaryAnimation.position.x +=
                    SceneVec_TruncateComponent(gSineTable[(ang + 0x40) & 0xFF] * 20);
                p->secondaryAnimation.position.z +=
                    SceneVec_TruncateComponent(gSineTable[ang & 0xFF] * 20);
                p->stateFrame++;
                if (p->stateFrame > 0x59)
                    Player_SetActionPhase(p, 7);
            }
            if (p->stateFrame == 0)
                PLAYER_START_ANIM(0x1A4, 0x1A9, 2, 0);
            Anim_Step(&p->secondaryAnimation, p->animationData);
            p->stateFrame++;
            break;
        }
        case 5: {
            struct AnimSprite *animation;
            void *data;
            PLAYER_START_ANIM_SHARED(0x1A1, 0x1A6, 1, 0);
            Anim_Step(animation, data);
            Player_UpdateFacingSide(p);
            p->stateFrame++;
            if (p->stateFrame > 0x1F)
                Player_EnterState(p, 0, 0);
            p->secondaryAnimation.position = p->body.position;
            Player_AddStatusFlags(p, 0x4000);
            break;
        }
        case 6: {
            s32 dx, dy, ang;
            dx = p->body.position.x - p->secondaryAnimation.position.x;
            dy = p->body.position.z - p->secondaryAnimation.position.z;
            ang = Math_Atan2(dx, dy);
            if (dx * dx + dy * dy <= 0xE0F) {
                p->secondaryAnimation.position = p->body.position;
                Player_SetActionPhase(p, 7);
            } else {
                p->secondaryAnimation.position.x +=
                    SceneVec_TruncateComponent(gSineTable[(ang + 0x40) & 0xFF] * 0x32);
                p->secondaryAnimation.position.z +=
                    SceneVec_TruncateComponent(gSineTable[ang & 0xFF] * 0x32);
                p->stateFrame++;
                if (p->stateFrame > 0x59)
                    Player_SetActionPhase(p, 7);
            }
            if (p->stateFrame == 0)
                PLAYER_START_ANIM(0x1A4, 0x1A9, 2, 0);
            Anim_Step(&p->secondaryAnimation, p->animationData);
            p->stateFrame++;
            break;
        }
        case 7: {
            struct AnimSprite *animation;
            u16 frame;
            frame = p->stateFrame;
            animation = &p->secondaryAnimation;
            if (frame == 0) {
                animation = &p->secondaryAnimation;
                if (p->heading == 0)
                    Anim_SetKeyframes(animation, p->animationData, 0x1A4, 1, 0);
                else
                    Anim_SetKeyframes(animation, p->animationData, 0x1A9, 1, 0);
                if (p->side)
                    animation->flags |= 4;
                else
                    animation->flags &= ~4;
            }
            Anim_Step(animation, p->animationData);
            if (p->stateFrame > 10)
                Player_EnterState(p, 0, 0);
            p->stateFrame++;
            break;
        }
    }
}
