#include "player/cues/player_cue_coordinates.h"
#include "global.h"
#include "effects/particles/scene_particle_burst_api.h"
#include "player/player.h"
// confidence=low: charge phases and orbiting attack collider identify a spinning attack.
extern s16 gSineTable[];
void Player_SetTetherMode(void *, u32, u32);
u32 ActorVariant_GetTableValue(u32, u32);
u32 Player_SetAnimationIndex(void *, u32, u32);
u32 Player_UpdateFacingFromInputHistory(void *);

void Player_PlayLocalSong(u32, u32);
void Player_StopLocalSong(u32, u32);
u32 Player_GetConfiguredActionPower(void *);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
void Collider_SetPosition(void *, void *, u32);
void Collider_Refresh(void *);

void LinkPlayer_SetScaledDirectionalVelocity(void *, u32);
void Player_UpdateActionFacingSide(void *);
void DirectionalEffect_PlaceSprite(void *, u32, void *);
static inline s32 scale(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
void Player_UpdateChargedSpinAttack(struct Player *p)
{
    if (p->tetherMode != 3)
        Player_SetTetherMode(p, 3, 0);
    switch (p->tetherPhase) {
        case 0:
            if (Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x23),
                                         0x40)) {
                Player_SetTetherMode(p, 3, 1);
            }
            break;
        case 1:
            Player_UpdateFacingFromInputHistory(p);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x24), 0x40);
            if (++p->tetherFrame > 6) {
                p->statModifierContext.chargeTier = 0;
                if (p->energy <= 9) {
                    Player_PlayLocalSong(p->slot, 0xD5);
                    Player_SetTetherMode(p, 3, 5);
                } else if (p->inputKeys->held & 2) {
                    Player_SetTetherMode(p, 3, 2);
                } else {
                    Player_PlayLocalSong(p->slot, 0x203);
                    Player_SetTetherMode(p, 3, 5);
                }
            }
            break;
        case 2:
            Player_UpdateFacingFromInputHistory(p);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x24), 0x40);
            if (p->tetherFrame == 6)
                Player_PlayLocalSong(p->slot, 0x1F8);
            if (!(p->inputKeys->held & 2)) {
                Player_PlayLocalSong(p->slot, 0x203);
                Player_SetTetherMode(p, 3, 5);
            } else if (++p->tetherFrame > 29) {
                p->statModifierContext.chargeTier = 1;
                p->actionEighteenParameter = 0x16F;
                p->actionEighteenDuration = 0x24;
                Player_PlayLocalSong(p->slot, 0x1F9);
                Player_SetTetherMode(p, 3, 4);
            }
            break;
        case 4:
            Player_UpdateFacingFromInputHistory(p);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x24), 0x40);
            if (!(p->inputKeys->held & 2)) {
                u32 power;
                Player_PlayLocalSong(p->slot, 0x2E9);
                p->statModifierContext.contactTimer = ((8 - p->facing) & 7) << 5;
                power = Player_GetConfiguredActionPower(p);
                Collider_SetAttackProperties(&p->statModifierContext.attackCollider, power, 0x20,
                                             0x10, 2, 30);
                Player_PlayLocalSong(p->slot, 0x202);
                Player_SetTetherMode(p, 3, 8);
            }
            break;
        case 5:
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x25), 0x40);
            if (p->inputKeys->pressed & 2)
                p->statModifierContext.bufferedAttack = 1;
            if (++p->tetherFrame > 4)
                Player_SetTetherMode(p, 3, 6);
            break;
        case 6:
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x24), 0x40);
            if (p->inputKeys->pressed & 2)
                p->statModifierContext.bufferedAttack = 1;
            if (p->statModifierContext.bufferedAttack) {
                p->statModifierContext.bufferedAttack = 0;
                p->tetherPhase = 1;
            } else if (++p->tetherFrame > 14) {
                p->statModifierContext.bufferedAttack = 0;
                Player_SetTetherMode(p, 3, 7);
            }
            break;
        case 7:
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x23), 0x40);
            if (++p->tetherFrame > 4)
                Player_SetTetherMode(p, 0, 0);
            break;
        case 8: {
            struct ContactPosition offset, size;
            struct ContactPosition pos;
            s32 angle;
            p->cameraInputProcessed = 0;
            if (Player_UpdateFacingFromInputHistory(p))
                LinkPlayer_SetScaledDirectionalVelocity(p, 6);
            if (!(p->tetherFrame & 3)) {
                offset.x = 0;
                offset.y = 0;
                offset.z = 0;
                size.x = 32;
                size.y = 0;
                size.z = 32;
                SceneParticleBurst_CreateWithPause(&PlayerCue_Coordinates(p)->position, &offset,
                                                   &size, 1, 2, 4);
            }
            p->statModifierContext.contactTimer = (p->statModifierContext.contactTimer + 16) & 255;
            DirectionalEffect_PlaceSprite(p, p->statModifierContext.contactTimer,
                                          &p->body.position);
            pos = PlayerCue_Coordinates(p)->position;
            angle = (0x1A0 - p->statModifierContext.contactTimer) & 255;
            pos.x += scale(170 * gSineTable[(angle + 64) & 255]);
            pos.y += 230;
            pos.z += scale(170 * gSineTable[angle]);
            Collider_SetPosition(&p->statModifierContext.attackCollider, &pos, 0);
            p->statModifierContext.attackCollider.direction = angle;
            Collider_Refresh(&p->statModifierContext.attackCollider);
            p->facing = ((0x10F - p->statModifierContext.contactTimer) & 255) >> 5;
            Player_UpdateActionFacingSide(p);
            Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0x25), 0x40);
            if (!(p->tetherFrame & 15))
                Player_PlayLocalSong(p->slot, 0x204);
            if (++p->tetherFrame >= (p->statModifierContext.chargeTier << 5)) {
                Player_StopLocalSong(p->slot, 0x202);
                Player_SetTetherMode(p, 3, 6);
            }
            break;
        }
    }
    p->actionVariant = 9;
}
