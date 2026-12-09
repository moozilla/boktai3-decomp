#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

struct ChoiceTable {
    s32 entries[1][4];
};
static const struct ChoiceTable sRatatoskAttackChoicesA = {{{3, 5, -1, 0}}};
static const struct ChoiceTable sRatatoskAttackChoicesB = {{{4, 7, -1, 0}}};
static const struct ChoiceTable sRatatoskAttackChoicesC = {{{11, 11, 6, -1}}};
void AnimationActor_ProcessKeys(struct Ratatosk *);
void PreviewActor_UpdateHeading(struct Ratatosk *);
void Ratatosk_UpdateDirectionalTrigger(struct Ratatosk *);
void AnimationActor_UpdateProjectileSequence(struct Ratatosk *);
void Ratatosk_UpdateCloneAttack(struct Ratatosk *);
void Ratatosk_UpdatePlayerOrbitAttack(struct Ratatosk *);
void Ratatosk_UpdateSunOrbPlacement(struct Ratatosk *);
void AnimationActor_UpdateRepeatedAttack(struct Ratatosk *);
void Ratatosk_UpdateSunOrbRelocation(struct Ratatosk *);
void SceneSong_EnterAndWait(struct Ratatosk *);
void Ratatosk_UpdateRetreatSequence(struct Ratatosk *);
void Ratatosk_UpdateRepeatedRetreat(struct Ratatosk *);
static void (*sRatatoskAttackHandlers[])(struct Ratatosk *) = {
    AnimationActor_ProcessKeys,        PreviewActor_UpdateHeading,
    Ratatosk_UpdateDirectionalTrigger, AnimationActor_UpdateProjectileSequence,
    Ratatosk_UpdateCloneAttack,        Ratatosk_UpdatePlayerOrbitAttack,
    Ratatosk_UpdateSunOrbPlacement,    AnimationActor_UpdateRepeatedAttack,
    Ratatosk_UpdateSunOrbRelocation,   SceneSong_EnterAndWait,
    Ratatosk_UpdateRetreatSequence,    Ratatosk_UpdateRepeatedRetreat,
};
u8 Callback_InvokeActor(void *, void *);
struct ContactPosition *Player_GetEffectivePosition(s32);
void Ratatosk_BeginInterruptState(void *);
void Sound_StopSong(u32);
void PaletteEffect_RefreshPalette(void *);
struct ContactPosition *Ratatosk_GetRandomMovementPoint(void *);
void Ratatosk_GetPlayerOffsetFarthestFromSelf(void *, void *);
void SunOrb_FadeOutAll(s32);
static inline u32 flags(struct Ratatosk *p, u32 mask)
{
    return p->flags & mask;
}
static inline s32 randomByte(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u8 *)(RANDOM_TABLE_ADDR + gRandomIndex * 2);
}
static inline void snapshot(struct Ratatosk *p, struct Ratatosk *q)
{
    p->savedPhase = p->actionCounter;
    p->savedTime = q->callbackFrame;
    p->savedState = q->actionPhase;
    p->savedSequence = p->sequence;
}
static inline void snapshotWithState(struct Ratatosk *p, struct Ratatosk *q, u32 *savedState)
{
    p->savedPhase = p->actionCounter;
    p->savedTime = q->callbackFrame;
    *savedState = q->actionPhase;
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
    u32 *savedState;
    Callback_InvokeActor(p, sRatatoskAttackHandlers[p->actionPhase]);
    if (flags(p, 0x100000) && p->actionPhase == 6 && !p->interruptLock) {
        struct ContactPosition *player = Player_GetEffectivePosition(0);
        struct ContactPosition *anchor = &p->anchor;
        s32 dx = player->x - anchor->x;
        s32 dz = player->z - anchor->z;
        if (dx * dx + dz * dz <= 0x3ffff)
            Ratatosk_BeginInterruptState(p);
    }
    if (!flags(q, 2) && !(q->flags & 1) && !p->pendingAttack) {
        if (q->flags & 0x400000 && p->healthPhase > 0 && q->actionPhase != 4 &&
            q->actionPhase != 5) {
            if (q->actionPhase != 6 || p->hasOrb == 1) {
                snapshot(p, q);
                Ratatosk_EnterPhase(q, 10);
                Sound_StopSong(0x570);
            } else
                Ratatosk_BeginInterruptState(p);
        }
        if (flags(q, 0x200000) && p->healthPhase > 0 && q->actionPhase != 4 &&
            q->actionPhase != 5) {
            if (q->actionPhase != 6 || p->hasOrb == 1) {
                snapshot(p, q);
                Ratatosk_EnterPhase(q, 9);
                Sound_StopSong(0x570);
            } else
                Ratatosk_BeginInterruptState(p);
        }
    }
    if (p->sequenceDone) {
        PaletteEffect_RefreshPalette(p);
        p->gate = 0;
        if (p->healthPhase == 0) {
            if (q->actionPhase == 2) {
                choices = sRatatoskAttackChoicesA;
                choose(p, q, &choices);
            } else if (q->actionPhase == 1) {
                if (p->interval != 60)
                    p->duration = 32;
                if (randomByte() > 128 && p->savedState != 3)
                    Ratatosk_EnterPhase(q, p->savedState);
                else {
                    p->destination = *Ratatosk_GetRandomMovementPoint(p);
                    Ratatosk_EnterPhase(q, 2);
                }
                snapshot(p, q);
            } else {
                p->duration = 128;
                snapshot(p, q);
                p->destination = *Ratatosk_GetRandomMovementPoint(p);
                Ratatosk_EnterPhase(q, 2);
            }
        } else if (p->healthPhase == 1) {
            if (q->actionPhase == 2) {
                choices = sRatatoskAttackChoicesB;
                choose(p, q, &choices);
            } else if ((u8)(q->actionPhase - 8) <= 2 && *(savedState = &p->savedState) == 6 &&
                       p->hasOrb == 0) {
                snapshotWithState(p, q, savedState);
                Ratatosk_EnterPhase(q, 6);
            } else {
                SunOrb_FadeOutAll(p->sunOrbs);
                if (q->actionPhase == 1) {
                    if (p->pendingAttack) {
                        p->duration = 32;
                        snapshot(p, q);
                        Ratatosk_EnterPhase(q, 6);
                        p->pendingAttack = 0;
                    } else {
                        p->duration = 32;
                        if (randomByte() > 128)
                            Ratatosk_EnterPhase(q, p->savedState);
                        else {
                            p->destination = *Ratatosk_GetRandomMovementPoint(p);
                            Ratatosk_EnterPhase(q, 2);
                        }
                        snapshot(p, q);
                    }
                } else {
                    p->duration = 64;
                    snapshot(p, q);
                    Ratatosk_GetPlayerOffsetFarthestFromSelf(p, &p->destination);
                    Ratatosk_EnterPhase(q, 2);
                }
            }
        } else {
            if (q->actionPhase == 2) {
                choices = sRatatoskAttackChoicesC;
                choose(p, q, &choices);
            } else if ((u8)(q->actionPhase - 8) <= 2 && *(savedState = &p->savedState) == 6 &&
                       p->hasOrb == 0) {
                snapshotWithState(p, q, savedState);
                Ratatosk_EnterPhase(q, 6);
            } else if (q->actionPhase == 1) {
                if (p->pendingAttack) {
                    p->duration = 32;
                    snapshot(p, q);
                    Ratatosk_EnterPhase(q, 6);
                    p->pendingAttack = 0;
                } else {
                    p->duration = 32;
                    savedState = &p->savedState;
                    Ratatosk_EnterPhase(q, *savedState);
                    snapshotWithState(p, q, savedState);
                }
            } else {
                SunOrb_FadeOutAll(p->sunOrbs);
                p->duration = 64;
                snapshot(p, q);
                Ratatosk_GetPlayerOffsetFarthestFromSelf(p, &p->destination);
                Ratatosk_EnterPhase(q, 2);
            }
        }
        p->sequenceDone = 0;
    }
}
