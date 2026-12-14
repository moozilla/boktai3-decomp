#include "global.h"
#include "system/game_state/game_state.h"
#include "bosses/state_actor_action_entry.h"
#include "bosses/sabata/sabata.h"

struct Packed {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
u32 Sabata_ClearPendingHit(void *);
s32 Sabata_GetSunlight(void *);
void Sabata_SpawnHitSparks(void *);
void Sound_PlaySong(u32);
s32 Sabata_ClampDamageToStage(void *, s32);
s32 Sabata_IsBelowStageHealth(void *, s32);
void DamageNumberDisplay_Show(void *, int, int, void *, void *, int);
void SabataMove_Defeat(void *);

int Sabata_ApplyPendingDamage(struct Sabata *sabata)
{
    struct StateActor *base = (struct StateActor *)sabata;
    u32 special;
    struct SceneActorBody *body = &sabata->base.body;
    struct ContactCollider *collider = &sabata->bodyCollider;
    u32 flagsActive;
    s32 damage;
    u32 flags;
    u32 sound;
    damage = (s16)sabata->lastDamage;
    special = sabata->lightHit;
    flags = sabata->hitAttributes;
    Sabata_ClearPendingHit(base);
    sabata->lightHit = 0;
    flagsActive = SceneActorState_TestFlags(base, 0x100000);
    if (flagsActive) {
        damage = damage >= 0 ? damage >> 1 : -(-damage >> 1);
    }
    if (flags & 0x40) {
        special = 0;
        sound = 0x211;
    } else
        sound = 0x13e;
    if (sabata->sunDamageCooldown == 0) {
        if (sabata->contactHoldoff == 0 && !flagsActive && Sabata_GetSunlight(sabata)) {
            damage = gGameState->sunLevel * 5;
            Sabata_SpawnHitSparks(&sabata->graphics.position);
            sound = 0x12a;
            Sound_PlaySong(0x57a);
            sabata->sunDamageCooldown = 60;
            SceneActorState_SetFlags(base, 1);
        }
    } else
        sabata->sunDamageCooldown--;
    if (damage > 0 || (flags & 0x40)) {
        s32 knockback = 0;
        struct Packed size;
        damage = Sabata_ClampDamageToStage(base, damage);
        base->health -= damage;
        Sound_PlaySong(sound);
        if (damage > 0 && base->actionState != SABATA_MOVE_BITTEN) {
            sabata->framesSinceHit = 0;
            sabata->recentHitCount++;
        }
        if (sabata->recentHitCount > 2) {
            sabata->recentHitCount = 0;
            knockback = 1;
        }
        if (Sabata_IsBelowStageHealth(sabata, base->health))
            knockback = 1;
        sabata->paletteRestoreTimer = 10;
        if (special) {
            sabata->graphics.palette = sabata->lightHitPalette;
            Sabata_SpawnHitSparks(&sabata->graphics.position);
        } else
            sabata->graphics.palette = sabata->hitPalette;
        size.x = 16;
        size.y = 0;
        size.z = 16;
        DamageNumberDisplay_Show(collider, damage, 0, &body->position, &size, 1);
        if (base->health <= 0) {
            base->health = 0;
            SceneActorState_SetFlags(base, 2);
            SceneActorState_EnterAction(base, SabataMove_Defeat, SABATA_MOVE_DEFEAT);
            return 1;
        }
        if (knockback) {
            base->actionFlags |= 1;
            SceneActorState_StartAction(base, SABATA_MODE_REACTION, 0, SABATA_REACTION_KNOCKBACK_RELOCATE);
            SceneActorState_EnterAction(base, SabataMove_Knockback, SABATA_MOVE_KNOCKBACK);
            return 1;
        }
    }
    return 0;
}
