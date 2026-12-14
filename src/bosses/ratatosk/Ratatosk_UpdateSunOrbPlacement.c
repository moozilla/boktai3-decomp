#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "objects/sun_orb/sun_orb_effect.h"

s32 Ratatosk_GetSelectedPointIndex(void);
s32 SunOrb_IsFadingOut(void);
void SlotController_SetSlotFlag2(s32);
s32 SunOrb_GetSlotState(s32);
void Ratatosk_GetPlayerOffsetFarthestFromSelf(void *, void *);
void Ratatosk_GetPlayerOffsetNearestSelf(void *, void *);
void RisingActorManager_BeginRaise(s32);
s32 SlotController_IsSlotIdle(s32);
s32 SunOrb_GetManagerStatus(void);
void Ratatosk_GetPlayerOffsetFarthestFromSelf(void *, void *);
s32 Ratatosk_IsPositionOutsideArena(void *);
void SunOrb_FadeOutAll(void *);
s32 Ratatosk_FindPointNearestPlayer(void *, s32);
void SunOrb_SetMotionParams(void *, s32, s32, s32, s32);
// confidence=low: raises a sun orb at a player-near point; precise attack name tentative.
void Ratatosk_UpdateSunOrbPlacement(struct Ratatosk *p)
{
    s32 slot;
    struct OrbitEffectParams config;
    struct Ratatosk *q = p;
    if (Ratatosk_ConsumeActionEntry(p) == 1) {
        if (SunOrb_GetManagerStatus() == 0) {
            Ratatosk_GetPlayerOffsetFarthestFromSelf(p, &p->destination);
            Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
            p->sequence = 0;
            p->repeat = 0;
            p->waitTimer = 0;
            p->timer = 0;
            p->orbTimer = 0;
            p->hasOrb = 0;
            p->orbReady = 0;
            gRandomIndex = (gRandomIndex + 1) & 1023;
            p->orbParameter = (u8)((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            if (p->orbParameter > 128)
                p->orbParameter = 1;
            else
                p->orbParameter = 0;
        } else {
            Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUN_ORB_RAISE);
            p->sequence = 2;
            p->orbReady = 1;
        }
    }
    switch (p->sequence) {
        case 0:
            if (q->base.actionFinished) {
                if (Ratatosk_IsPositionOutsideArena(&q->base.body.position)) {
                    Ratatosk_EnterPhase(q, RATATOSK_ATTACK_REPEATED_RETREAT);
                } else {
                    Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUN_ORB_SUMMON);
                    p->sequence = 1;
                }
            }
            break;
        case 1:
            if (q->base.actionFinished) {
                Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUN_ORB_RAISE);
                p->sequence = 2;
            }
            break;
        case 2:
            if (p->orbTimer > 5 && p->hasOrb == 0 && p->orbReady == 1)
                q->base.actionFinished = 1;
            if (p->hasOrb == 1 && p->orbReady == 1) {
                SunOrb_FadeOutAll(p->sunOrbs);
                p->sequenceDone = 1;
            }
            if (q->base.actionFinished) {
                if (p->hasOrb == 0) {
                    s32 point = Ratatosk_FindPointNearestPlayer(p, 0);
                    if (point < 0) {
                        p->sequenceDone = 1;
                        break;
                    }
                    RisingActorConfig_Initialize(&config);
                    config.unk_07 = point;
                    SunOrb_SetTargetSource(&config, 2);
                    SunOrb_SetMotionParams(&config, 360, 4, 0, 2);
                    config.unk_16 = p->orbParameter;
                    slot = SunOrb_CreateAtPosition(
                        &config, (struct OrbitEffectPosition *)&p->orbPoints[point].position);
                    if (slot >= 0) {
                        p->orbPoints[point].active = 1;
                        p->targets[slot].active = 1;
                        RisingActorManager_BeginRaise(slot);
                        p->selectedTarget = slot;
                    }
                    p->hasOrb = 1;
                }
                p->sequence = 4;
            } else
                p->timer++;
            break;
        case 4:
            if ((s16)++p->timer > 600) {
                SunOrb_FadeOutAll(p->sunOrbs);
                p->sequenceDone = 1;
            }
            break;
    }
}
