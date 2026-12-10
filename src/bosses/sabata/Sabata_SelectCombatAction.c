#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "bosses/sabata/sabata_actor_state.h"
// confidence=low: phase-dependent combat selection inferred from state and distance tests
struct DecisionBytes {
    u8 transition, previousChoice, mode, index;
};
union DecisionControl {
    u32 word;
    struct DecisionBytes bytes;
};
struct DecisionThresholds {
    u32 unknown;
    u16 values[2];
};
struct DecisionSummons {
    u32 unknown;
    u32 actors[2];
};
struct DecisionActor {
    u8 pad0[0x51];
    u8 direction;
    u8 pad52[0x42];
    s16 vitality;
    u8 pad96[0x12];
    u8 direction4, direction8, state, padAB, action, subaction, choice, pending, queued, restart,
        finished, special;
    u8 padB4[0x10];
    u32 timer, distance;
    u8 requestedDirection;
    u8 padCD[0x270 - 0xCD];
    struct DecisionThresholds thresholds;
    u8 pad278[0x1B0];
    u8 latch[0xC0];
    union DecisionControl control;
    u8 pad4EC[0xC5C - 0x4EC];
    struct DecisionSummons summons;
};
s32 SceneActors_ConsumePendingSignal(void *);
void Sabata_BeginCombatPhase(void *, int);
void ProximityVolume_ClearLatch(void *);
void AnimatedHazardManager_RetractAll(void);
s32 Sabata_CanStartAttack(void *);
void SceneSteeringActor_RequestRemovalAll(void);
u8 Callback_InvokeActor(void *, void *);
void SabataState_UpdateDepletedState(struct SabataActorStateOwner *);
void Sabata_WaitForPendingAttackEvent(struct SabataActorState *);
void Sabata_UpdateAttackThreshold(struct SabataActorState *);
void SabataState_UpdateRandomAnimation(struct SabataActorStateOwner *);
void SabataState_UpdateSelectedAnimation(struct SabataActorStateOwner *);
void Sabata_UpdateTimedAttackChoice(struct SabataActorState *);
void Sabata_WaitBeforeRestart(struct SabataActorState *);
void Sabata_UpdateTurningAttackChoice(struct SabataActorStateOwner *);
void Sabata_FollowHazardPath(struct SabataActorState *);
void Sabata_WaitForAttackActivity(struct SabataActorState *);
void SceneActorState_UpdateAnimationRequest(struct SabataActorState *);
void SabataState_BeginReverseAnimation(struct SabataActorStateOwner *);
void SabataState_UpdateTrigger(struct SabataActorState *);
void SabataState_UpdateConditionalTrigger(struct SabataActorState *);
void SabataState_UpdateRestartableAnimation(struct SabataActorStateOwner *);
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
static inline void FaceTarget(struct DecisionActor *p)
{
    p->direction = p->requestedDirection;
    {
        s32 d = (p->direction + 96) >> 6;
        u32 mask = 3;
        mask &= d;
        p->direction4 = mask;
    }
    {
        s32 d = (p->direction + 112) >> 5;
        u32 mask = 7;
        mask &= d;
        p->direction8 = mask;
    }
}
static inline u8 Sabata_GetCombatRequestPhase(const struct SabataActorState *actor)
{
    return actor->requestPhase;
}
static inline void SetSpecial(struct DecisionActor *p, u32 value)
{
    p->special = value;
}
static inline void RequestSummon(struct DecisionActor *p)
{
    Sabata_TriggerVariant((struct SabataActorState *)p, 2, 0, 0);
    p->state = 1;
}
static inline u16 *ThresholdAddress(struct DecisionActor *p, u32 phase)
{
    struct DecisionThresholds *limits = &p->thresholds;
    return &limits->values[phase];
}
static inline u32 *SummonAddress(struct DecisionActor *p, u32 phase)
{
    struct DecisionSummons *summons = &p->summons;
    return &summons->actors[phase];
}
// confidence=low: selects phase-dependent attacks from the preceding choice and event index
void Sabata_SelectCombatAction(struct DecisionActor *p)
{
    struct SabataActorState *actorState = (struct SabataActorState *)p;
    if (SceneActors_ConsumePendingSignal(p))
        Sabata_BeginCombatPhase(p, 4);
    if (!(p->control.word & 0xFF0000FF))
        goto callback;
    switch (p->control.bytes.mode) {
        case 0:
            if (p->vitality < *ThresholdAddress(p, 0)) {
                if (*SummonAddress(p, 0)) {
                    SetSpecial(p, 1);
                    RequestSummon(p);
                } else {
                    p->control.bytes.mode = 1;
                    Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 8);
                }
            } else {
                switch (p->control.bytes.previousChoice) {
                    case 0: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 4) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                        } else if (index == 1) {
                            if (p->distance <= 0x23FFF) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                            } else {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                            }
                        } else if (index == 2) {
                            FaceTarget(p);
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                        } else if (index == 3) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    } break;
                    case 1: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 4) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                        } else if (index) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 4);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanStartAttack(actorState);
                        if (result) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 12);
                        } else {
                            u32 index = Sabata_GetCombatRequestPhase(actorState);
                            if (index == 0) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 4);
                            } else if (index == 2) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 14);
                            }
                        }
                    } break;
                    case 3: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 4) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                        } else if (index == 1) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                        } else if (index == 3) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(p);
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    } break;
                    case 4: {
                        s16 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 4) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                        } else if ((u8)(index - 1) <= 1) {
                            if (p->distance <= 0x23FFF) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                            } else {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                            }
                        } else if (index == 3) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    } break;
                    case 5: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 4) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                        } else if (index == 1) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                        } else if (index == 3) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 7);
                        }
                    } break;
                    case 6: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 4) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                        } else {
                            if (p->distance <= 0x23FFF) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                            } else {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                            }
                        }
                    } break;
                    case 7: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 4) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                        } else if (index == 1) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                        } else if (index == 3) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(p);
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 4);
                        }
                    } break;
                    case 11: {
                        if (p->distance <= 0x23FFF) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                        }
                    } break;
                    case 12: {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 13);
                    } break;
                    case 13: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 0) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 14);
                        }
                    } break;
                    case 14: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 2) {
                            if (p->distance <= 0x23FFF) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                            } else {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                            }
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    } break;
                }
            }
            break;
        case 1:
            if (p->vitality < *ThresholdAddress(p, 1)) {
                ProximityVolume_ClearLatch(p->latch);
                AnimatedHazardManager_RetractAll();
                if (*SummonAddress(p, 1)) {
                    p->special = 1;
                    RequestSummon(p);
                } else {
                    p->control.bytes.mode = 2;
                    Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 10);
                }
            } else {
                switch (p->control.bytes.previousChoice) {
                    case 0:
                    case 1:
                    case 3:
                    case 6:
                    case 7:
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 8);
                        break;
                    case 13: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 0) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 8);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanStartAttack(actorState);
                        if (result) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 12);
                        } else {
                            u32 index = Sabata_GetCombatRequestPhase(actorState);
                            if (index == 0) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 8);
                            } else if (index == 2) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 14);
                            }
                        }
                    } break;
                    case 8: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 2) {
                            if (p->distance <= 0x23FFF) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                            } else {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                            }
                            ProximityVolume_ClearLatch(actorState->proximityVolume);
                            AnimatedHazardManager_RetractAll();
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 9);
                        }
                    } break;
                    case 9: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 2) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 13);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 8);
                        }
                        ProximityVolume_ClearLatch(actorState->proximityVolume);
                        AnimatedHazardManager_RetractAll();
                    } break;
                    case 11: {
                        if (p->distance <= 0x23FFF) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                        }
                    } break;
                    case 12: {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 13);
                    } break;
                    case 14: {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 2) {
                            if (p->distance <= 0x23FFF) {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                            } else {
                                Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                            }
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    } break;
                }
            }
            break;
        case 2:
            switch (p->control.bytes.previousChoice) {
                case 0: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 1) {
                        if (p->distance <= 0x23FFF) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                        }
                    } else if (index == 2) {
                        FaceTarget(p);
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                    } else if (index == 3) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                    } else {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                    }
                } break;
                case 1: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 4) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                    } else if (index) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                    } else {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 4);
                    }
                } break;
                case 2: {
                    s32 result = Sabata_CanStartAttack(actorState);
                    if (result) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 12);
                    } else {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 0) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 4);
                        } else if (index == 2) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 14);
                        }
                    }
                } break;
                case 3: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 4) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                    } else if (index == 1) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                    } else if (index == 3) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(p);
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                    } else {
                        u32 random = (RandomValue() >> 8) & 7;
                        if (random == 0) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 10);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    }
                } break;
                case 4: {
                    s16 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 4) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                    } else if ((u8)(index - 1) <= 1) {
                        if (p->distance <= 0x23FFF) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                        }
                    } else if (index == 3) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                    } else {
                        goto random_fallback;
                    }
                } break;
                case 5: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 4) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                    } else if (index == 1) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                    } else if (index == 3) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                    } else {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 7);
                    }
                } break;
                case 6: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 4) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                    } else {
                        if (p->distance <= 0x23FFF) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                        }
                    }
                } break;
                case 7: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 4) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 11);
                    } else if (index == 1) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                    } else if (index == 3) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(p);
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 6);
                    } else {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 4);
                    }
                } break;
                case 11: {
                    if (p->distance <= 0x23FFF) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                    } else {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                    }
                } break;
                case 10: {
                    if (Sabata_CanStartAttack(actorState)) {
                        SceneSteeringActor_RequestRemovalAll();
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 12);
                    } else {
                        u32 index = Sabata_GetCombatRequestPhase(actorState);
                        if (index == 0) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    }
                } break;
                case 12: {
                    Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 13);
                } break;
                case 13: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 0) {
                        Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 0);
                    }
                } break;
                case 14: {
                    u32 index = Sabata_GetCombatRequestPhase(actorState);
                    if (index == 2) {
                        if (p->distance <= 0x23FFF) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 2);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 1);
                        }
                    } else {
                    random_fallback: {
                        u32 random = (RandomValue() >> 8) & 1;
                        if (random == 0) {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 10);
                        } else {
                            Sabata_TriggerVariant((struct SabataActorState *)p, 0, 0, 3);
                        }
                    }
                    }
                } break;
            }
            break;
    }
    Sabata_ClearCombatRequest(actorState);
    if (*(u16 *)&p->action == 0) {
    callback:
        Callback_InvokeActor(p, sSabataCombatActions[p->choice]);
    }
}
