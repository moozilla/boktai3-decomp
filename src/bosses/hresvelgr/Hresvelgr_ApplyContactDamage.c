#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "scene/collision/packed_contact_vector.h"
#include "scene/collision/contact_reaction_vector_layout.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

s32 Hresvelgr_GetEnvironmentalLevel(void *);
void Hresvelgr_EmitRandomMotionBurst(void *);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);
void HresvelgrMotion_CreateWithDelta(void *, void *, s32, s32);
void Sound_PlaySong(s32);
void Sound_PlaySongChecked(s32);

static inline s32 nextRandom(const u16 *table)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + (u32)table);
}
static inline void spawnSparks(struct HresvelgrTravelActor *p)
{
    struct PackedContactVector size;
    s32 angle, count, speed;
    const u16 *table;
    size.x = 256;
    size.y = 256;
    size.z = 256;
    table = gRandomTable;
    angle = (u8)nextRandom(table);
    count = (nextRandom(table) & 3) + 2;
    speed = (nextRandom(table) & 3) + 20;
    SparkParticle_Spawn(&p->animation.position, 3, &size, angle, count, speed, 2, 2);
}
static inline void setReaction(struct HresvelgrTravelActor *p, void (*callback)(void *), s32 state)
{
    p->base.actionState = state;
    p->base.actionCallback = (void (*)(void *, int))callback;
    p->base.callbackFrame = 0;
    p->base.actionChanged = 1;
    p->base.reactionPhase = 0;
    p->base.reactionTimer = 0;
}
static inline void setScale(struct ContactReactionVector *v, s16 x, s16 y, s16 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
static inline void addFlags(struct HresvelgrTravelActor *p, u32 flags)
{
    p->base.actionFlags |= flags;
}
static inline void setHitPalette(struct HresvelgrTravelActor *p, s32 id)
{
    p->animation.paletteBank = id;
    p->animation.palette = p->normalPalette[7];
}
static inline u32 hasStepFlag(struct HresvelgrTravelActor *p, u32 mask)
{
    return mask & p->base.stepFlags;
}
static inline void emitDebris(void *emitter)
{
    int i;

    for (i = 0; i < 2; i++) {
        struct PackedContactVector delta = {0};
        const u16 *table = gRandomTable;
        delta.x = (nextRandom(table) & 15) - 8;
        delta.y = nextRandom(table) & 7;
        delta.z = (nextRandom(table) & 15) - 8;
        HresvelgrMotion_CreateWithDelta(emitter, &delta, nextRandom(table) % 4, 60);
        /* Keep the table lookup local to each entry. */
        table = 0;
    }
}
// Tentative: consumes contact hits and selects Hresvelgr damage reactions.
s32 Hresvelgr_ApplyContactDamage(struct HresvelgrTravelActor *p)
{
    struct HresvelgrTravelActor *saved = p;
    s32 sparks;
    s32 reaction;
    s32 debris;
    s32 damage;
    s32 flags;
    s32 sound;
    struct SceneActorBody *body = &p->base.body;
    struct ContactCollider *display = &p->bodyColliders[0];
    struct ContactReactionVector scale;
    sparks = p->sparksPending;
    reaction = p->flinchPending;
    debris = p->debrisPending;
    p->sparksPending = 0;
    p->flinchPending = 0;
    p->debrisPending = 0;
    if (p->bodyHitDamage) {
        damage = p->bodyHitDamage;
        flags = p->bodyHitFlags;
    } else {
        damage = p->lowerBodyHitDamage;
        flags = p->lowerBodyHitFlags;
    }
    saved->bodyHitDamage = 0;
    saved->lowerBodyHitDamage = 0;
    saved->bodyHitFlags = 0;
    saved->lowerBodyHitFlags = 0;
    if (flags & 0x40) {
        sparks = 0;
        reaction = 0;
        debris = 0;
        sound = 0x211;
    } else {
        sound = 0x13e;
    }
    if (!saved->sunlightCooldown) {
        if (!saved->invulnerabilityTimer && !saved->recoveryFrames &&
            Hresvelgr_GetEnvironmentalLevel(saved)) {
            damage = gGameState->sunLevel * 5;
            spawnSparks(saved);
            Sound_PlaySongChecked(0x12a);
            saved->sunlightCooldown = 60;
        }
    } else {
        saved->sunlightCooldown--;
    }
    if (damage <= 0 && !(flags & 0x40)) {
        return 0;
    }
    if (hasStepFlag(p, HRESVELGR_STEP_COUNTER) && p->base.hitStatRewardFlags == 16) {
        addFlags(p, 0x04000000);
        goto reacted;
    }
    p->base.health -= damage;
    saved->paletteRestoreTimer = 10;
    setHitPalette(saved, 0x2f7);
    setScale(&scale, 16, 0, 16);
    DamageNumberDisplay_Show(display, damage, 0, &body->position, &scale, 1);
    if (p->base.health <= 0) {
        p->base.health = 0;
        addFlags(p, 2);
        return 0;
    }
    if (p->base.actionState == 16) {
        if (p->base.hitStatRewardFlags & 16) {
            if ((saved->flinchDamage += damage) > 180) {
                saved->flinchDamage = 0;
                addFlags(p, 0x80000000);
                goto reacted;
            }
            return 0;
        }
        if (p->base.hitStatRewardFlags & 1) {
            saved->flinchDamage = 0;
            setReaction(p, Hresvelgr_EmitRandomMotionBurst, 33);
            goto reacted;
        }
    }
    if (p->base.actionState == 33) {
        if (++saved->flinchDamage > 3) {
            saved->flinchDamage = 0;
            addFlags(p, 0x10000000);
            goto reacted;
        }
        setReaction(p, Hresvelgr_EmitRandomMotionBurst, 33);
        goto reacted;
    }
    saved->flinchDamage += damage;
    if (saved->flinchDamage > saved->flinchThreshold) {
        reaction = 1;
        saved->flinchDamage = 0;
    }
    if (sparks)
        spawnSparks(saved);
    if (debris) {
        saved->renderShake = 15;
        emitDebris(&saved->animation.position);
    }
    if (reaction) {
        addFlags(p, 1);
    } else {
        goto playSound;
    }
reacted:
    return 1;
playSound:
    Sound_PlaySong(sound);
    return 0;
}
