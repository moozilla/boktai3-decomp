#include "global.h"
#include "system/game_state/game_state.h"
#include "bosses/state_actor_action_entry.h"
#include "bosses/sabata/sabata_actor_state.h"

struct Packed {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
u32 ActorExtension_ResetState(void *);
s32 SceneActors_GetEffectiveTimeStep(void *);
void Sabata_SpawnDestructionParticles(void *);
void Sound_PlaySong(u32);
s32 ActorResource_ClampDecrease(void *, s32);
s32 ActorResource_IsBelowSelectedLimit(void *, s32);
void DamageNumberDisplay_Show(void *, int, int, void *, void *, int);
void Sabata_UpdateRemovalSequence(void *);
void Sabata_UpdateKnockbackLanding(void *, int);

int Sabata_ApplyPendingDamage(struct SabataActorState *p)
{
    struct StateActor *base = (struct StateActor *)p;
    u32 special;
    struct SceneActorBody *body = &p->body;
    struct ContactCollider *collider = &p->bodyCollider;
    u32 flagsActive;
    s32 damage;
    u32 flags;
    u32 sound;
    damage = (s16)p->lastDamage;
    special = p->slowDown;
    flags = p->hitAttributes;
    ActorExtension_ResetState(base);
    p->slowDown = 0;
    flagsActive = SceneActorState_TestFlags(base, 0x100000);
    if (flagsActive) {
        damage = damage >= 0 ? damage >> 1 : -(-damage >> 1);
    }
    if (flags & 0x40) {
        special = 0;
        sound = 0x211;
    } else
        sound = 0x13e;
    if (p->hitstun == 0) {
        if (p->contactHoldoff == 0 && !flagsActive && SceneActors_GetEffectiveTimeStep(p)) {
            damage = gGameState->sunLevel * 5;
            Sabata_SpawnDestructionParticles(&p->graphics.position);
            sound = 0x12a;
            Sound_PlaySong(0x57a);
            p->hitstun = 60;
            SceneActorState_SetFlags(base, 1);
        }
    } else
        p->hitstun--;
    if (damage > 0 || (flags & 0x40)) {
        s32 knockback = 0;
        struct Packed size;
        damage = ActorResource_ClampDecrease(base, damage);
        base->health -= damage;
        Sound_PlaySong(sound);
        if (damage > 0 && base->actionState != 0xb) {
            p->hitSequence = 0;
            p->recentHitCount++;
        }
        if (p->recentHitCount > 2) {
            p->recentHitCount = 0;
            knockback = 1;
        }
        if (ActorResource_IsBelowSelectedLimit(p, base->health))
            knockback = 1;
        p->paletteRestoreTimer = 10;
        if (special) {
            p->graphics.palette = p->effectPalettes[2];
            Sabata_SpawnDestructionParticles(&p->graphics.position);
        } else
            p->graphics.palette = p->effectPalettes[1];
        size.x = 16;
        size.y = 0;
        size.z = 16;
        DamageNumberDisplay_Show(collider, damage, 0, &body->position, &size, 1);
        if (base->health <= 0) {
            base->health = 0;
            SceneActorState_SetFlags(base, 2);
            SceneActorState_EnterAction(base, Sabata_UpdateRemovalSequence, 0xd);
            return 1;
        }
        if (knockback) {
            base->actionFlags |= 1;
            SceneActorState_StartAction(base, 1, 0, 2);
            SceneActorState_EnterAction(base, Sabata_UpdateKnockbackLanding, 0xc);
            return 1;
        }
    }
    return 0;
}
