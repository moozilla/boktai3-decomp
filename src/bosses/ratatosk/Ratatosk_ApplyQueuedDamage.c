#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"
#include "engine/ram.h"

void Bestiary_UnlockEntry(s32);
/* Per-axis spread of the sparks a hit throws. */
static const struct ContactPosition sSparkSpread = {0x20, 0x20, 0x20};
struct ContactPosition *Ratatosk_GetRandomMovementPoint(void *);
s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);
void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void Sound_PlaySongChecked(u32);
static inline u32 randomTable(u32 table, u32 *index, u32 fullMask)
{
    *index = (*index + 1) & fullMask;
    return ((const u16 *)table)[*index];
}
static inline u32 randomB(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
}
// confidence=low: consumes queued damage and transitions to recoil or defeat.
s32 Ratatosk_ApplyQueuedDamage(struct Ratatosk *p)
{
    u32 mask;
    struct {
        struct ContactPosition spawn, velocity;
    } scratch;
    struct Ratatosk *p2 = p;
    s32 react = 0;
    s32 damage = p->frameDamage;
    u32 particles = p->motionFlag;
    s32 oldPhase;
    u32 changed;
    p->frameDamage = react;
    p->unknownE71 = 0;
    p->motionFlag = 0;
    oldPhase = p2->healthPhase;
    if (!p2->healthPhase && p->base.health < ((p->base.maxHealth >> 1) + (p->base.maxHealth >> 3) +
                                              (p->base.maxHealth >> 4)))
        p2->healthPhase = 1;
    else if (p2->healthPhase <= 1 &&
             p->base.health <
                 ((p->base.maxHealth >> 2) + (p->base.maxHealth >> 4) + (p->base.maxHealth >> 5)))
        p2->healthPhase = 2;
    if (oldPhase != p2->healthPhase) {
        p2->destination = *Ratatosk_GetRandomMovementPoint(p2);
        p2->savedAttack = RATATOSK_ATTACK_RELOCATE;
    }
    if (damage > 0) {
        if (Ratatosk_TestFlags(p, 16) || p2->interruptLock > 0) {
            react = 1;
            if (!Player_IsSlotInActionTwelveOrThirtyEight(0))
                damage *= 3;
            if (damage > 500)
                damage = (randomB() & 31) + 484;
            p2->interruptLock = 0;
        }
        p->base.health -= damage;
        p2->damageTimer = 8;
        if (p->base.health <= 0) {
            p->base.health = 0;
            mask = 2;
            changed = p->base.actionFlags | mask;
            p->base.actionFlags = changed;
            {
                void (*update)(struct Ratatosk *, s32);
                u32 animation;
                changed = 1;
                update = Ratatosk_UpdateDefeatSequence;
                animation = 15;
                p->base.actionState = animation;
                p->base.actionCallback = (void (*)(void *, int))update;
                p->base.callbackFrame = 0;
                p->base.actionChanged = changed;
                p->base.reactionPhase = 0;
                p->base.reactionTimer = 0;
            }
            Bestiary_UnlockEntry(1);
            return 1;
        }
        if (damage > 0)
            DamageNumberDisplay_Show(&p2->hurtCollider, damage, 0, &p2->hurtCollider.position,
                                     &p2->hurtCollider.offset, 1);
        if (particles) {
            s32 i;
            u8 *angle;
            struct ContactPosition *vel;
            struct ContactPosition *pos;
            u32 *index;
            u32 fullMask, mask;
            vel = &scratch.velocity;
            angle = &p->base.body.direction;
            pos = &scratch.spawn;
            index = &gRandomIndex;
            fullMask = 1023;
            mask = 127;
            for (i = 2; i >= 0; i--) {
                u32 sample, x;
                u32 value;
                scratch.velocity = sSparkSpread;
                scratch.spawn = p->base.body.position;
                value = (u32)gRandomTable;
                sample = randomTable(value, index, fullMask);
                x = (u16)pos->x - 64;
                sample &= mask;
                x += sample;
                pos->x = x;
                pos->y += (u8)randomTable(value, index, fullMask);
                sample = randomTable(value, index, fullMask);
                x = (u16)pos->z - 64;
                sample &= mask;
                x += sample;
                pos->z = x;
                value = *angle;
                value += 128;
                SparkParticle_Spawn(&scratch.spawn, 1, vel, value, 3, 8, 2, 2);
            }
        }
        if (react) {
            p2->savedCounter = p2->actionCounter;
            p2->savedFrame = p->base.callbackFrame;
            p2->savedAttack = p->base.actionPhase;
            p2->savedSequence = p2->sequence;
            Ratatosk_SetFlags(p, 1);
            Ratatosk_StartReaction(p, Ratatosk_UpdateKnockbackRecovery, 18);
            return 1;
        }
        Sound_PlaySongChecked(318);
    }
    return 0;
}
