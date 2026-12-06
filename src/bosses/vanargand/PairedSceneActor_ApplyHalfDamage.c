#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"
#include "scene/collision/contact_reaction_vector_layout.h"
// applies pending damage to a Vanargand half: damage number sound flash shake palette and enters state 0x19 on death or 0x13/0x16 reactions; called by P

void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);
s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);

static inline void SetFlags(struct PairedSceneHalf *actor, u32 mask)
{
    actor->actionFlags |= mask;
}

static inline void EnterState(struct PairedSceneHalf *actor, s32 state)
{
    u32 mask = 0x100;
    u32 blocked = actor->actionFlags & mask;
    if (blocked)
        return;
    if (actor->requestedState >= 0x19 && actor->requestedState <= 0x1a) {
        if (!actor->finished)
            return;
    }
    actor->requestedState = state;
    actor->state = state;
    actor->entered = 1;
    actor->finished = blocked;
    actor->stateTimer = blocked;
    actor->actionCounters[0] = blocked;
    actor->actionCounters[1] = blocked;
}

void PairedSceneActor_ApplyHalfDamage(struct PairedSceneHalf *actor)
{
    s32 damage = actor->damage + actor->specialDamage;
    u32 hit = (actor->hitFlags >> 6) & 1;
    void *collider = &actor->damageCollider;
    u32 special;
    struct ContactReactionVector size;
    struct ContactReactionVector *v;
    special = actor->specialDamage != 0;
    actor->specialDamage = 0;
    actor->damage = 0;
    actor->hitFlags = 0;
    if (damage > 0 || hit) {
        actor->health -= damage;
        v = &size;
        v->x = 16;
        v->y = 0;
        v->z = 16;
        DamageNumberDisplay_Show(collider, damage, 0, &actor->sprite.position, &size, 1);
        Sound_PlaySong(hit ? 0x211 : 0x13E);
        actor->flashTimer = 6;
        if (!hit)
            actor->shake += 20;
        CpuSet(actor->palettes[1], actor->graphics.palette, 0x04000008);
        if (actor->health <= 0) {
            EnterState(actor, 0x19);
            if (Player_IsSlotInActionTwelveOrThirtyEight(0))
                SetFlags(actor, 0x40);
        } else if (!special) {
            if (actor->requestedState == 9)
                EnterState(actor, 0x13);
            else if (actor->shake > 29)
                EnterState(actor, 0x16);
        }
    }
}
