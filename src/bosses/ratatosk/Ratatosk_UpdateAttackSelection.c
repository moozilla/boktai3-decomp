#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

struct ChoiceTable {
    s32 entries[1][4];
};
static const struct ChoiceTable sRatatoskAttackChoicesA = {
    {{RATATOSK_ATTACK_HOMING_RING, RATATOSK_ATTACK_PUPPETEER, -1, 0}}};
static const struct ChoiceTable sRatatoskAttackChoicesB = {
    {{RATATOSK_ATTACK_SHADOW_PUPPETEER, RATATOSK_ATTACK_CHAKRAM, -1, 0}}};
static const struct ChoiceTable sRatatoskAttackChoicesC = {
    {{RATATOSK_ATTACK_REPEATED_RETREAT, RATATOSK_ATTACK_REPEATED_RETREAT, RATATOSK_ATTACK_SUN_ORB,
      -1}}};
void Ratatosk_UpdateDebugMoveViewer(struct Ratatosk *);
void Ratatosk_UpdateFacePlayer(struct Ratatosk *);
void Ratatosk_UpdateRelocate(struct Ratatosk *);
void Ratatosk_UpdateHomingRingAttack(struct Ratatosk *);
void Ratatosk_UpdateShadowPuppeteer(struct Ratatosk *);
void Ratatosk_UpdatePuppeteer(struct Ratatosk *);
void Ratatosk_UpdateSunOrbPlacement(struct Ratatosk *);
void Ratatosk_UpdateChakramAttack(struct Ratatosk *);
void Ratatosk_UpdateSunOrbRelocation(struct Ratatosk *);
void Ratatosk_UpdateTaunt(struct Ratatosk *);
void Ratatosk_UpdateRetreatSequence(struct Ratatosk *);
void Ratatosk_UpdateRepeatedRetreat(struct Ratatosk *);
static void (*sRatatoskAttackHandlers[])(struct Ratatosk *) = {
    Ratatosk_UpdateDebugMoveViewer,  Ratatosk_UpdateFacePlayer,
    Ratatosk_UpdateRelocate,         Ratatosk_UpdateHomingRingAttack,
    Ratatosk_UpdateShadowPuppeteer,  Ratatosk_UpdatePuppeteer,
    Ratatosk_UpdateSunOrbPlacement,  Ratatosk_UpdateChakramAttack,
    Ratatosk_UpdateSunOrbRelocation, Ratatosk_UpdateTaunt,
    Ratatosk_UpdateRetreatSequence,  Ratatosk_UpdateRepeatedRetreat,
};
struct ContactPosition *Player_GetEffectivePosition(s32);
void Ratatosk_BeginInterruptState(void *);
void Sound_StopSong(u32);
void Ratatosk_RefreshPalette(void *);
struct ContactPosition *Ratatosk_GetRandomMovementPoint(void *);
void Ratatosk_GetPlayerOffsetFarthestFromSelf(void *, void *);
void SunOrb_FadeOutAll(s32);
static inline u32 flags(struct Ratatosk *p, u32 mask)
{
    return p->base.actionFlags & mask;
}
static inline s32 randomByte(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u8 *)(RANDOM_TABLE_ADDR + gRandomIndex * 2);
}
static inline void snapshot(struct Ratatosk *p, struct Ratatosk *q)
{
    p->savedCounter = p->actionCounter;
    p->savedFrame = q->base.callbackFrame;
    p->savedAttack = q->base.actionPhase;
    p->savedSequence = p->sequence;
}
static inline void snapshotWithState(struct Ratatosk *p, struct Ratatosk *q, u32 *savedAttack)
{
    p->savedCounter = p->actionCounter;
    p->savedFrame = q->base.callbackFrame;
    *savedAttack = q->base.actionPhase;
    p->savedSequence = p->sequence;
}
static inline void choose(struct Ratatosk *p, struct Ratatosk *q, struct ChoiceTable *choices)
{
    snapshot(p, q);
    Ratatosk_EnterPhase(q, choices->entries[p->pattern][p->choice]);
    ++p->choice;
    if (choices->entries[p->pattern][p->choice] == -1) {
        p->pattern = 0;
        p->choice = 0;
    }
}
// confidence=low: runs the active callback and chooses attacks according to health phase and interrupts.
void Ratatosk_UpdateAttackSelection(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    struct ChoiceTable choices;
    u32 *savedAttack;
    Callback_InvokeActor(p, sRatatoskAttackHandlers[p->base.actionPhase]);
    if (flags(p, 0x100000) && p->base.actionPhase == RATATOSK_ATTACK_SUN_ORB && !p->interruptLock) {
        struct ContactPosition *player = Player_GetEffectivePosition(0);
        struct ContactPosition *anchor = &p->animation.position;
        s32 dx = player->x - anchor->x;
        s32 dz = player->z - anchor->z;
        if (dx * dx + dz * dz <= 0x3ffff)
            Ratatosk_BeginInterruptState(p);
    }
    if (!flags(q, 2) && !(q->base.actionFlags & 1) && !p->pendingAttack) {
        if (q->base.actionFlags & 0x400000 && p->healthPhase > 0 &&
            q->base.actionPhase != RATATOSK_ATTACK_SHADOW_PUPPETEER &&
            q->base.actionPhase != RATATOSK_ATTACK_PUPPETEER) {
            if (q->base.actionPhase != RATATOSK_ATTACK_SUN_ORB || p->hasOrb == 1) {
                snapshot(p, q);
                Ratatosk_EnterPhase(q, RATATOSK_ATTACK_RETREAT);
                Sound_StopSong(0x570);
            } else
                Ratatosk_BeginInterruptState(p);
        }
        if (flags(q, 0x200000) && p->healthPhase > 0 &&
            q->base.actionPhase != RATATOSK_ATTACK_SHADOW_PUPPETEER &&
            q->base.actionPhase != RATATOSK_ATTACK_PUPPETEER) {
            if (q->base.actionPhase != RATATOSK_ATTACK_SUN_ORB || p->hasOrb == 1) {
                snapshot(p, q);
                Ratatosk_EnterPhase(q, RATATOSK_ATTACK_TAUNT);
                Sound_StopSong(0x570);
            } else
                Ratatosk_BeginInterruptState(p);
        }
    }
    if (p->sequenceDone) {
        Ratatosk_RefreshPalette(p);
        p->gate = 0;
        if (p->healthPhase == 0) {
            if (q->base.actionPhase == RATATOSK_ATTACK_RELOCATE) {
                choices = sRatatoskAttackChoicesA;
                choose(p, q, &choices);
            } else if (q->base.actionPhase == RATATOSK_ATTACK_FACE_PLAYER) {
                if (p->interval != 60)
                    p->duration = 32;
                if (randomByte() > 128 && p->savedAttack != RATATOSK_ATTACK_HOMING_RING)
                    Ratatosk_EnterPhase(q, p->savedAttack);
                else {
                    p->destination = *Ratatosk_GetRandomMovementPoint(p);
                    Ratatosk_EnterPhase(q, RATATOSK_ATTACK_RELOCATE);
                }
                snapshot(p, q);
            } else {
                p->duration = 128;
                snapshot(p, q);
                p->destination = *Ratatosk_GetRandomMovementPoint(p);
                Ratatosk_EnterPhase(q, RATATOSK_ATTACK_RELOCATE);
            }
        } else if (p->healthPhase == 1) {
            if (q->base.actionPhase == RATATOSK_ATTACK_RELOCATE) {
                choices = sRatatoskAttackChoicesB;
                choose(p, q, &choices);
            } else if ((u8)(q->base.actionPhase - 8) <= 2 &&
                       *(savedAttack = &p->savedAttack) == 6 && p->hasOrb == 0) {
                snapshotWithState(p, q, savedAttack);
                Ratatosk_EnterPhase(q, RATATOSK_ATTACK_SUN_ORB);
            } else {
                SunOrb_FadeOutAll(p->sunOrbs);
                if (q->base.actionPhase == RATATOSK_ATTACK_FACE_PLAYER) {
                    if (p->pendingAttack) {
                        p->duration = 32;
                        snapshot(p, q);
                        Ratatosk_EnterPhase(q, RATATOSK_ATTACK_SUN_ORB);
                        p->pendingAttack = 0;
                    } else {
                        p->duration = 32;
                        if (randomByte() > 128)
                            Ratatosk_EnterPhase(q, p->savedAttack);
                        else {
                            p->destination = *Ratatosk_GetRandomMovementPoint(p);
                            Ratatosk_EnterPhase(q, RATATOSK_ATTACK_RELOCATE);
                        }
                        snapshot(p, q);
                    }
                } else {
                    p->duration = 64;
                    snapshot(p, q);
                    Ratatosk_GetPlayerOffsetFarthestFromSelf(p, &p->destination);
                    Ratatosk_EnterPhase(q, RATATOSK_ATTACK_RELOCATE);
                }
            }
        } else {
            if (q->base.actionPhase == RATATOSK_ATTACK_RELOCATE) {
                choices = sRatatoskAttackChoicesC;
                choose(p, q, &choices);
            } else if ((u8)(q->base.actionPhase - 8) <= 2 &&
                       *(savedAttack = &p->savedAttack) == 6 && p->hasOrb == 0) {
                snapshotWithState(p, q, savedAttack);
                Ratatosk_EnterPhase(q, RATATOSK_ATTACK_SUN_ORB);
            } else if (q->base.actionPhase == RATATOSK_ATTACK_FACE_PLAYER) {
                if (p->pendingAttack) {
                    p->duration = 32;
                    snapshot(p, q);
                    Ratatosk_EnterPhase(q, RATATOSK_ATTACK_SUN_ORB);
                    p->pendingAttack = 0;
                } else {
                    p->duration = 32;
                    savedAttack = &p->savedAttack;
                    Ratatosk_EnterPhase(q, *savedAttack);
                    snapshotWithState(p, q, savedAttack);
                }
            } else {
                SunOrb_FadeOutAll(p->sunOrbs);
                p->duration = 64;
                snapshot(p, q);
                Ratatosk_GetPlayerOffsetFarthestFromSelf(p, &p->destination);
                Ratatosk_EnterPhase(q, RATATOSK_ATTACK_RELOCATE);
            }
        }
        p->sequenceDone = 0;
    }
}
