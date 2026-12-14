#include "player/player.h"
#include "global.h"
#include "scene/collision/contact_actor.h"
#include "effects/bat_flock.h"
#include "player/player_slot_status.h"
extern s16 gSineTable[];
void SceneParticleBurst_CreateWhilePaused(void *, void *, void *, u32, u32, u32);
u32 Player_ConsumeStateEntry(void *);
s32 ActorVariant_GetTableValue(u32, s32);
s32 Player_SetAnimation(void *, s32, s32, s32);
void Player_SetActionPhase(void *, u8);
void Player_UpdateAttackFacing(void *);
void Sound_PlaySong(u32);
u8 *Player_GetSpecialAttackDescriptor(s32);
s32 ActorResponse_Apply(void *, s32);
s32 Player_SpawnSelectedAttackProjectile(void *);
void Projectile_SetEntryDirection(s32, s32);
void Player_EnterState(void *, s32, s32);
s32 Player_GetAttackEffectType(u32);

static inline void FireCharge(struct Player *p)
{
    if (Player_SpawnSelectedAttackProjectile(p))
        Sound_PlaySong(0x1F6);
    Player_SetActionPhase(p, 5);
}
static inline void FaceCharge(struct Player *p)
{
    Player_UpdateAttackFacing(p);
    Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0x27), 64, 1);
}
void Player_ReleaseActionEffectOnExit(void *);
void Player_SetPendingCallback(void *, void (*)(void *));
void Player_UpdateAttachedEntryPosition(void *);
s32 ProjectileTask_GetKind7Value(s32);
// confidence=low: attached task tiers and buffered restart define this charge handler.
void Player_UpdateAttachedAttackCharge(struct Player *p)
{
    struct ContactPackedVector origin;
    struct ContactPackedVector spread;
    if (Player_ConsumeStateEntry(p)) {
        p->statModifierContext.contactTimer = 0;
        p->statModifierContext.attachedEntry = -1;
        Player_SetPendingCallback(p, Player_ReleaseActionEffectOnExit);
    }
    switch (p->statePhase) {
        case 0:
            if (Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0x26), 64, 1)) {
                p->statModifierContext.chargeDuration = 60;
                p->contactCounted = 0;
                Player_SetActionPhase(p, 1);
            }
            break;
        case 1:
            if (!p->stateFrame)
                Sound_PlaySong(0x1F7);
            if (p->inputKeys->held & B_BUTTON) {
                Player_UpdateAttackFacing(p);
                Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0x27), 64, 1);
            }
            if (++p->stateFrame > 6) {
                p->statModifierContext.chargeTier = 0;
                p->contactMagnitude = 0;
                if (p->energy <= 2) {
                    Sound_PlaySong(0xD5);
                    Player_SetActionPhase(p, 5);
                    Player_UpdateAttachedEntryPosition(p);
                    break;
                }
                if (p && Player_ReadStatusBits(&p->statBonusFlags, 0x10000000))
                    Player_SetActionPhase(p, 4);
                else
                    Player_SetActionPhase(p, 2);
                if (!(p && Player_ReadStatusBits(&p->statBonusFlags, 0x10000000)))
                    Player_SetActionPhase(p, 4);
                else {
                    if (!Player_SpawnSelectedAttackProjectile(p))
                        Player_SetActionPhase(p, 5);
                    else
                        Player_SetActionPhase(p, 2);
                }
            }
            Player_UpdateAttachedEntryPosition(p);
            break;
        case 2:
            if (++p->stateFrame == 6)
                Sound_PlaySong(0x1F4);
            if (!(p->inputKeys->held & B_BUTTON))
                FireCharge(p);
            else {
                if (ProjectileTask_GetKind7Value(p->statModifierContext.attachedEntry) > 1) {
                    p->statModifierContext.chargeTier = 1;
                    p->contactMagnitude = 30;
                    p->actionEighteenParameter = 0x16E;
                    p->actionEighteenDuration = 36;
                    Player_SetActionPhase(p, 3);
                }
                FaceCharge(p);
            }
            Player_UpdateAttachedEntryPosition(p);
            break;
        case 3:
            if (!(p->inputKeys->held & B_BUTTON))
                FireCharge(p);
            else {
                if (ProjectileTask_GetKind7Value(p->statModifierContext.attachedEntry) > 2) {
                    p->statModifierContext.chargeTier = 1;
                    p->contactMagnitude = 30;
                    p->actionEighteenParameter = 0x16E;
                    p->actionEighteenDuration = 36;
                    Sound_PlaySong(0x1F5);
                    Player_SetActionPhase(p, 4);
                }
                FaceCharge(p);
            }
            Player_UpdateAttachedEntryPosition(p);
            break;
        case 4:
            if (!(p->inputKeys->held & B_BUTTON)) {
                if (Player_SpawnSelectedAttackProjectile(p))
                    Sound_PlaySong(0x1F6);
                Player_SetActionPhase(p, 5);
            } else {
                FaceCharge(p);
            }
            Player_UpdateAttachedEntryPosition(p);
            break;
        case 5:
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0x28), 64, 1);
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            if (p->contactMagnitude) {
                s32 ang, n;
                if (p->contactMagnitude > 5) {
                    origin.x = 0;
                    origin.y = 0;
                    origin.z = 0;
                    spread.x = 32;
                    spread.y = 32;
                    spread.z = 32;
                    SceneParticleBurst_CreateWhilePaused(&p->body.position, &origin, &spread, 1, 3,
                                                         4);
                }
                ang = ((p->facing + 5) & 7) << 5;
                n = p->contactMagnitude;
                p->body.motion.x = -scale(gSineTable[(ang + 64) & 255] * n);
                p->body.motion.z = -scale(p->contactMagnitude * gSineTable[ang]);
                p->contactMagnitude = p->contactMagnitude * 3 >> 2;
            } else if (++p->stateFrame > 4)
                Player_SetActionPhase(p, 6);
            break;
        case 6:
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0x27), 64, 1);
            if (p->inputKeys->pressed & B_BUTTON)
                p->statModifierContext.bufferedAttack = 1;
            if (p->statModifierContext.bufferedAttack) {
                p->statModifierContext.attachedEntry = -1;
                p->statModifierContext.bufferedAttack = 0;
                p->statePhase = 1;
            } else if (++p->stateFrame > 14) {
                p->statModifierContext.bufferedAttack = 0;
                Player_SetActionPhase(p, 7);
            }
            break;
        case 7:
            Player_SetAnimation(p, ActorVariant_GetTableValue(p->actionMode, 0x26), 64, 1);
            if (++p->stateFrame > 4)
                Player_EnterState(p, 0, 0);
            break;
    }
    p->actionVariant = 4;
}
