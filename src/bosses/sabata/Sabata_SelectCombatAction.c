#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "bosses/sabata/sabata.h"
s32 SceneActors_ConsumePendingSignal(void *);
void ProximityVolume_ClearLatch(void *);
void AnimatedHazardManager_RetractAll(void);
s32 Sabata_CanStartAttack(void *);
void SceneSteeringActor_RequestRemovalAll(void);
void SabataState_UpdateDepletedState(struct Sabata *);
void Sabata_WaitForPendingAttackEvent(struct Sabata *);
void Sabata_UpdateAttackThreshold(struct Sabata *);
void SabataState_UpdateRandomAnimation(struct Sabata *);
void SabataState_UpdateSelectedAnimation(struct Sabata *);
void Sabata_UpdateTimedAttackChoice(struct Sabata *);
void Sabata_WaitBeforeRestart(struct Sabata *);
void Sabata_UpdateTurningAttackChoice(struct Sabata *);
void Sabata_FollowHazardPath(struct Sabata *);
void Sabata_WaitForAttackActivity(struct Sabata *);
void SceneActorState_UpdateAnimationRequest(struct Sabata *);
void SabataState_BeginReverseAnimation(struct Sabata *);
void SabataState_UpdateTrigger(struct Sabata *);
void SabataState_UpdateConditionalTrigger(struct Sabata *);
void SabataState_UpdateRestartableAnimation(struct Sabata *);
static void *sSabataCombatActions[] = {
    SabataState_UpdateDepletedState,
    Sabata_WaitForPendingAttackEvent,
    Sabata_UpdateAttackThreshold,
    SabataState_UpdateRandomAnimation,
    SabataState_UpdateSelectedAnimation,
    Sabata_UpdateTimedAttackChoice,
    Sabata_WaitBeforeRestart,
    Sabata_UpdateTurningAttackChoice,
    Sabata_FollowHazardPath,
    Sabata_WaitForAttackActivity,
    SceneActorState_UpdateAnimationRequest,
    SabataState_BeginReverseAnimation,
    SabataState_UpdateTrigger,
    SabataState_UpdateConditionalTrigger,
    SabataState_UpdateRestartableAnimation,
};
static inline s32 RandomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + RANDOM_TABLE_ADDR);
}
static inline void Sabata_QueueCombatAction(struct Sabata *actor, u32 action,
                                           u32 variant)
{
    actor->base.actionMode = action;
    actor->base.actionIndex = 0;
    actor->base.actionPhase = variant;
    actor->base.actionTimer = 0;
    actor->base.actionEnter = 1;
}
static inline void FaceTarget(struct Sabata *p)
{
    p->base.body.direction = p->base.playerBearings[0];
    {
        s32 d = (p->base.body.direction + 96) >> 6;
        u32 mask = 3;
        mask &= d;
        p->base.animationFacing4 = mask;
    }
    {
        s32 d = (p->base.body.direction + 112) >> 5;
        u32 mask = 7;
        mask &= d;
        p->base.animationFacing8 = mask;
    }
}
static inline u8 *IndexAddress(struct Sabata *p)
{
    return &p->stepOutcome;
}
static inline void SetSpecial(struct Sabata *p, u32 value)
{
    p->base.locked = value;
}
static inline u16 *ThresholdAddress(struct Sabata *p, u32 phase)
{
    return &p->stageHealth[phase];
}
static inline u32 *SummonAddress(struct Sabata *p, u32 phase)
{
    return &p->stageScripts[phase];
}
// confidence=low: selects phase-dependent attacks from the preceding choice and event index
void Sabata_SelectCombatAction(struct Sabata *p)
{
    struct Sabata *q = p;
    u32 zero;
    if (SceneActors_ConsumePendingSignal(p))
        Sabata_EndStep(p, 4);
    if (!p->stepDone && !p->stepOutcome)
        goto callback;
    switch (p->stage) {
        case 0:
            if (p->base.health < *ThresholdAddress(p, 0)) {
                if (*SummonAddress(p, 0)) {
                    SetSpecial(p, 1);
                    Sabata_QueueCombatAction(p, 2, 0);
                    p->base.actionAnimation = 1;
                } else {
                    p->stage = 1;
                    Sabata_QueueCombatAction(p, 0, 8);
                }
            } else {
                switch (p->lastStep) {
                    case 0: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(p, 0, 11);
                        } else if (index == 1) {
                            if (p->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(p, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(p, 0, 1);
                            }
                        } else if (index == 2) {
                            FaceTarget(p);
                            Sabata_QueueCombatAction(p, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(p, 0, 5);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    } break;
                    case 1: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(p, 0, 11);
                        } else if (index) {
                            Sabata_QueueCombatAction(p, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 4);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanStartAttack(q);
                        if (result) {
                            Sabata_QueueCombatAction(p, 0, 12);
                        } else {
                            u32 index = *IndexAddress(q);
                            if (index == 0) {
                                Sabata_QueueCombatAction(p, 0, 4);
                            } else if (index == 2) {
                                Sabata_QueueCombatAction(p, 0, 14);
                            }
                        }
                    } break;
                    case 3: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(p, 0, 11);
                        } else if (index == 1) {
                            Sabata_QueueCombatAction(p, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(p, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(p);
                            Sabata_QueueCombatAction(p, 0, 6);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    } break;
                    case 4: {
                        s16 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(p, 0, 11);
                        } else if ((u8)(index - 1) <= 1) {
                            if (p->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(p, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(p, 0, 1);
                            }
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(p, 0, 5);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    } break;
                    case 5: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(p, 0, 11);
                        } else if (index == 1) {
                            Sabata_QueueCombatAction(p, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(p, 0, 5);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 7);
                        }
                    } break;
                    case 6: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(p, 0, 11);
                        } else {
                            if (p->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(p, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(p, 0, 1);
                            }
                        }
                    } break;
                    case 7: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(p, 0, 11);
                        } else if (index == 1) {
                            Sabata_QueueCombatAction(p, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(p, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(p);
                            Sabata_QueueCombatAction(p, 0, 6);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 4);
                        }
                    } break;
                    case 11: {
                        if (p->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(p, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 1);
                        }
                    } break;
                    case 12: {
                        Sabata_QueueCombatAction(p, 0, 13);
                    } break;
                    case 13: {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(p, 0, 14);
                        }
                    } break;
                    case 14: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (p->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(p, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(p, 0, 1);
                            }
                        } else {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    } break;
                }
            }
            break;
        case 1:
            if (p->base.health < *ThresholdAddress(p, 1)) {
                ProximityVolume_ClearLatch(p->proximityVolume);
                AnimatedHazardManager_RetractAll();
                if (*SummonAddress(p, 1)) {
                    p->base.locked = 1;
                    Sabata_QueueCombatAction(p, 2, 0);
                    p->base.actionAnimation = 1;
                } else {
                    p->stage = 2;
                    Sabata_QueueCombatAction(p, 0, 10);
                }
            } else {
                switch (p->lastStep) {
                    case 0:
                    case 1:
                    case 3:
                    case 6:
                    case 7:
                        Sabata_QueueCombatAction(p, 0, 8);
                        break;
                    case 13: {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(p, 0, 8);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanStartAttack(q);
                        if (result) {
                            Sabata_QueueCombatAction(p, 0, 12);
                        } else {
                            u32 index = *IndexAddress(q);
                            if (index == 0) {
                                Sabata_QueueCombatAction(p, 0, 8);
                            } else if (index == 2) {
                                Sabata_QueueCombatAction(p, 0, 14);
                            }
                        }
                    } break;
                    case 8: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (p->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(p, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(p, 0, 1);
                            }
                            ProximityVolume_ClearLatch(q->proximityVolume);
                            AnimatedHazardManager_RetractAll();
                        } else {
                            Sabata_QueueCombatAction(p, 0, 9);
                        }
                    } break;
                    case 9: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            Sabata_QueueCombatAction(p, 0, 13);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 8);
                        }
                        ProximityVolume_ClearLatch(q->proximityVolume);
                        AnimatedHazardManager_RetractAll();
                    } break;
                    case 11: {
                        if (p->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(p, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 1);
                        }
                    } break;
                    case 12: {
                        Sabata_QueueCombatAction(p, 0, 13);
                    } break;
                    case 14: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (p->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(p, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(p, 0, 1);
                            }
                        } else {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    } break;
                }
            }
            break;
        case 2:
            switch (p->lastStep) {
                case 0: {
                    u32 index = *IndexAddress(q);
                    if (index == 1) {
                        if (p->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(p, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 1);
                        }
                    } else if (index == 2) {
                        FaceTarget(p);
                        Sabata_QueueCombatAction(p, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(p, 0, 5);
                    } else {
                        Sabata_QueueCombatAction(p, 0, 3);
                    }
                } break;
                case 1: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(p, 0, 11);
                    } else if (index) {
                        Sabata_QueueCombatAction(p, 0, 2);
                    } else {
                        Sabata_QueueCombatAction(p, 0, 4);
                    }
                } break;
                case 2: {
                    s32 result = Sabata_CanStartAttack(q);
                    if (result) {
                        Sabata_QueueCombatAction(p, 0, 12);
                    } else {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(p, 0, 4);
                        } else if (index == 2) {
                            Sabata_QueueCombatAction(p, 0, 14);
                        }
                    }
                } break;
                case 3: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(p, 0, 11);
                    } else if (index == 1) {
                        Sabata_QueueCombatAction(p, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(p, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(p);
                        Sabata_QueueCombatAction(p, 0, 6);
                    } else {
                        u32 random = (RandomValue() >> 8) & 7;
                        if (random == 0) {
                            Sabata_QueueCombatAction(p, 0, 10);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    }
                } break;
                case 4: {
                    s16 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(p, 0, 11);
                    } else if ((u8)(index - 1) <= 1) {
                        if (p->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(p, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 1);
                        }
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(p, 0, 5);
                    } else {
                        goto random_fallback;
                    }
                } break;
                case 5: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(p, 0, 11);
                    } else if (index == 1) {
                        Sabata_QueueCombatAction(p, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(p, 0, 5);
                    } else {
                        Sabata_QueueCombatAction(p, 0, 7);
                    }
                } break;
                case 6: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(p, 0, 11);
                    } else {
                        if (p->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(p, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 1);
                        }
                    }
                } break;
                case 7: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(p, 0, 11);
                    } else if (index == 1) {
                        Sabata_QueueCombatAction(p, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(p, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(p);
                        Sabata_QueueCombatAction(p, 0, 6);
                    } else {
                        Sabata_QueueCombatAction(p, 0, 4);
                    }
                } break;
                case 11: {
                    if (p->base.playerDistances[0] <= 0x23FFF) {
                        Sabata_QueueCombatAction(p, 0, 2);
                    } else {
                        Sabata_QueueCombatAction(p, 0, 1);
                    }
                } break;
                case 10: {
                    if (Sabata_CanStartAttack(q)) {
                        SceneSteeringActor_RequestRemovalAll();
                        Sabata_QueueCombatAction(p, 0, 12);
                    } else {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    }
                } break;
                case 12: {
                    Sabata_QueueCombatAction(p, 0, 13);
                } break;
                case 13: {
                    u32 index = *IndexAddress(q);
                    if (index == 0) {
                        Sabata_QueueCombatAction(p, 0, 0);
                    }
                } break;
                case 14: {
                    u32 index = *IndexAddress(q);
                    if (index == 2) {
                        if (p->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(p, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 1);
                        }
                    } else {
                    random_fallback: {
                        u32 random = (RandomValue() >> 8) & 1;
                        if (random == 0) {
                            Sabata_QueueCombatAction(p, 0, 10);
                        } else {
                            Sabata_QueueCombatAction(p, 0, 3);
                        }
                    }
                    }
                } break;
            }
            break;
    }
    zero = 0;
    *IndexAddress(q) = 0;
    q->stepDone = zero;
    if (p->base.actionMode == 0 && p->base.actionIndex == 0) {
    callback:
        Callback_InvokeActor(p, sSabataCombatActions[p->base.actionPhase]);
    }
}
