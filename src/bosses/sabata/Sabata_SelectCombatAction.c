#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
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
extern void *gUnk_08611C6C[];
static inline s32 RandomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + RANDOM_TABLE_ADDR);
}
static inline void SelectAction(struct DecisionActor *p, u32 action, u32 subaction, u32 choice)
{
    p->action = action;
    p->subaction = subaction;
    p->choice = choice;
    p->timer = 0;
    p->queued = 1;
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
static inline u8 *IndexAddress(struct DecisionActor *p)
{
    struct DecisionBytes *bytes = &p->control.bytes;
    return &bytes->index;
}
static inline void SetSpecial(struct DecisionActor *p, u32 value)
{
    p->special = value;
}
static inline void RequestSummon(struct DecisionActor *p, u32 action)
{
    p->action = action;
    p->subaction = 0;
    p->choice = 0;
    p->timer = 0;
    p->queued = 1;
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
    struct DecisionActor *q = p;
    u32 zero;
    if (SceneActors_ConsumePendingSignal(p))
        Sabata_BeginCombatPhase(p, 4);
    if (!(p->control.word & 0xFF0000FF))
        goto callback;
    switch (p->control.bytes.mode) {
        case 0:
            if (p->vitality < *ThresholdAddress(p, 0)) {
                if (*SummonAddress(p, 0)) {
                    SetSpecial(p, 1);
                    RequestSummon(p, 2);
                } else {
                    p->control.bytes.mode = 1;
                    SelectAction(p, 0, 0, 8);
                }
            } else {
                switch (p->control.bytes.previousChoice) {
                    case 0: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            SelectAction(p, 0, 0, 11);
                        } else if (index == 1) {
                            if (p->distance <= 0x23FFF) {
                                SelectAction(p, 0, 0, 2);
                            } else {
                                SelectAction(p, 0, 0, 1);
                            }
                        } else if (index == 2) {
                            FaceTarget(p);
                            SelectAction(p, 0, 0, 6);
                        } else if (index == 3) {
                            SelectAction(p, 0, 0, 5);
                        } else {
                            SelectAction(p, 0, 0, 3);
                        }
                    } break;
                    case 1: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            SelectAction(p, 0, 0, 11);
                        } else if (index) {
                            SelectAction(p, 0, 0, 2);
                        } else {
                            SelectAction(p, 0, 0, 4);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanStartAttack(q);
                        if (result) {
                            SelectAction(p, 0, 0, 12);
                        } else {
                            u32 index = *IndexAddress(q);
                            if (index == 0) {
                                SelectAction(p, 0, 0, 4);
                            } else if (index == 2) {
                                SelectAction(p, 0, 0, 14);
                            }
                        }
                    } break;
                    case 3: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            SelectAction(p, 0, 0, 11);
                        } else if (index == 1) {
                            SelectAction(p, 0, 0, 6);
                        } else if (index == 3) {
                            SelectAction(p, 0, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(p);
                            SelectAction(p, 0, 0, 6);
                        } else {
                            SelectAction(p, 0, 0, 3);
                        }
                    } break;
                    case 4: {
                        s16 index = *IndexAddress(q);
                        if (index == 4) {
                            SelectAction(p, 0, 0, 11);
                        } else if ((u8)(index - 1) <= 1) {
                            if (p->distance <= 0x23FFF) {
                                SelectAction(p, 0, 0, 2);
                            } else {
                                SelectAction(p, 0, 0, 1);
                            }
                        } else if (index == 3) {
                            SelectAction(p, 0, 0, 5);
                        } else {
                            SelectAction(p, 0, 0, 3);
                        }
                    } break;
                    case 5: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            SelectAction(p, 0, 0, 11);
                        } else if (index == 1) {
                            SelectAction(p, 0, 0, 6);
                        } else if (index == 3) {
                            SelectAction(p, 0, 0, 5);
                        } else {
                            SelectAction(p, 0, 0, 7);
                        }
                    } break;
                    case 6: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            SelectAction(p, 0, 0, 11);
                        } else {
                            if (p->distance <= 0x23FFF) {
                                SelectAction(p, 0, 0, 2);
                            } else {
                                SelectAction(p, 0, 0, 1);
                            }
                        }
                    } break;
                    case 7: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            SelectAction(p, 0, 0, 11);
                        } else if (index == 1) {
                            SelectAction(p, 0, 0, 6);
                        } else if (index == 3) {
                            SelectAction(p, 0, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(p);
                            SelectAction(p, 0, 0, 6);
                        } else {
                            SelectAction(p, 0, 0, 4);
                        }
                    } break;
                    case 11: {
                        if (p->distance <= 0x23FFF) {
                            SelectAction(p, 0, 0, 2);
                        } else {
                            SelectAction(p, 0, 0, 1);
                        }
                    } break;
                    case 12: {
                        SelectAction(p, 0, 0, 13);
                    } break;
                    case 13: {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            SelectAction(p, 0, 0, 14);
                        }
                    } break;
                    case 14: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (p->distance <= 0x23FFF) {
                                SelectAction(p, 0, 0, 2);
                            } else {
                                SelectAction(p, 0, 0, 1);
                            }
                        } else {
                            SelectAction(p, 0, 0, 3);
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
                    RequestSummon(p, 2);
                } else {
                    p->control.bytes.mode = 2;
                    SelectAction(p, 0, 0, 10);
                }
            } else {
                switch (p->control.bytes.previousChoice) {
                    case 0:
                    case 1:
                    case 3:
                    case 6:
                    case 7:
                        SelectAction(p, 0, 0, 8);
                        break;
                    case 13: {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            SelectAction(p, 0, 0, 8);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanStartAttack(q);
                        if (result) {
                            SelectAction(p, 0, 0, 12);
                        } else {
                            u32 index = *IndexAddress(q);
                            if (index == 0) {
                                SelectAction(p, 0, 0, 8);
                            } else if (index == 2) {
                                SelectAction(p, 0, 0, 14);
                            }
                        }
                    } break;
                    case 8: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (p->distance <= 0x23FFF) {
                                SelectAction(p, 0, 0, 2);
                            } else {
                                SelectAction(p, 0, 0, 1);
                            }
                            ProximityVolume_ClearLatch(q->latch);
                            AnimatedHazardManager_RetractAll();
                        } else {
                            SelectAction(p, 0, 0, 9);
                        }
                    } break;
                    case 9: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            SelectAction(p, 0, 0, 13);
                        } else {
                            SelectAction(p, 0, 0, 8);
                        }
                        ProximityVolume_ClearLatch(q->latch);
                        AnimatedHazardManager_RetractAll();
                    } break;
                    case 11: {
                        if (p->distance <= 0x23FFF) {
                            SelectAction(p, 0, 0, 2);
                        } else {
                            SelectAction(p, 0, 0, 1);
                        }
                    } break;
                    case 12: {
                        SelectAction(p, 0, 0, 13);
                    } break;
                    case 14: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (p->distance <= 0x23FFF) {
                                SelectAction(p, 0, 0, 2);
                            } else {
                                SelectAction(p, 0, 0, 1);
                            }
                        } else {
                            SelectAction(p, 0, 0, 3);
                        }
                    } break;
                }
            }
            break;
        case 2:
            switch (p->control.bytes.previousChoice) {
                case 0: {
                    u32 index = *IndexAddress(q);
                    if (index == 1) {
                        if (p->distance <= 0x23FFF) {
                            SelectAction(p, 0, 0, 2);
                        } else {
                            SelectAction(p, 0, 0, 1);
                        }
                    } else if (index == 2) {
                        FaceTarget(p);
                        SelectAction(p, 0, 0, 6);
                    } else if (index == 3) {
                        SelectAction(p, 0, 0, 5);
                    } else {
                        SelectAction(p, 0, 0, 3);
                    }
                } break;
                case 1: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        SelectAction(p, 0, 0, 11);
                    } else if (index) {
                        SelectAction(p, 0, 0, 2);
                    } else {
                        SelectAction(p, 0, 0, 4);
                    }
                } break;
                case 2: {
                    s32 result = Sabata_CanStartAttack(q);
                    if (result) {
                        SelectAction(p, 0, 0, 12);
                    } else {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            SelectAction(p, 0, 0, 4);
                        } else if (index == 2) {
                            SelectAction(p, 0, 0, 14);
                        }
                    }
                } break;
                case 3: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        SelectAction(p, 0, 0, 11);
                    } else if (index == 1) {
                        SelectAction(p, 0, 0, 6);
                    } else if (index == 3) {
                        SelectAction(p, 0, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(p);
                        SelectAction(p, 0, 0, 6);
                    } else {
                        u32 random = (RandomValue() >> 8) & 7;
                        if (random == 0) {
                            SelectAction(p, 0, 0, 10);
                        } else {
                            SelectAction(p, 0, 0, 3);
                        }
                    }
                } break;
                case 4: {
                    s16 index = *IndexAddress(q);
                    if (index == 4) {
                        SelectAction(p, 0, 0, 11);
                    } else if ((u8)(index - 1) <= 1) {
                        if (p->distance <= 0x23FFF) {
                            SelectAction(p, 0, 0, 2);
                        } else {
                            SelectAction(p, 0, 0, 1);
                        }
                    } else if (index == 3) {
                        SelectAction(p, 0, 0, 5);
                    } else {
                        goto random_fallback;
                    }
                } break;
                case 5: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        SelectAction(p, 0, 0, 11);
                    } else if (index == 1) {
                        SelectAction(p, 0, 0, 6);
                    } else if (index == 3) {
                        SelectAction(p, 0, 0, 5);
                    } else {
                        SelectAction(p, 0, 0, 7);
                    }
                } break;
                case 6: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        SelectAction(p, 0, 0, 11);
                    } else {
                        if (p->distance <= 0x23FFF) {
                            SelectAction(p, 0, 0, 2);
                        } else {
                            SelectAction(p, 0, 0, 1);
                        }
                    }
                } break;
                case 7: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        SelectAction(p, 0, 0, 11);
                    } else if (index == 1) {
                        SelectAction(p, 0, 0, 6);
                    } else if (index == 3) {
                        SelectAction(p, 0, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(p);
                        SelectAction(p, 0, 0, 6);
                    } else {
                        SelectAction(p, 0, 0, 4);
                    }
                } break;
                case 11: {
                    if (p->distance <= 0x23FFF) {
                        SelectAction(p, 0, 0, 2);
                    } else {
                        SelectAction(p, 0, 0, 1);
                    }
                } break;
                case 10: {
                    if (Sabata_CanStartAttack(q)) {
                        SceneSteeringActor_RequestRemovalAll();
                        SelectAction(p, 0, 0, 12);
                    } else {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            SelectAction(p, 0, 0, 3);
                        }
                    }
                } break;
                case 12: {
                    SelectAction(p, 0, 0, 13);
                } break;
                case 13: {
                    u32 index = *IndexAddress(q);
                    if (index == 0) {
                        SelectAction(p, 0, 0, 0);
                    }
                } break;
                case 14: {
                    u32 index = *IndexAddress(q);
                    if (index == 2) {
                        if (p->distance <= 0x23FFF) {
                            SelectAction(p, 0, 0, 2);
                        } else {
                            SelectAction(p, 0, 0, 1);
                        }
                    } else {
                    random_fallback: {
                        u32 random = (RandomValue() >> 8) & 1;
                        if (random == 0) {
                            SelectAction(p, 0, 0, 10);
                        } else {
                            SelectAction(p, 0, 0, 3);
                        }
                    }
                    }
                } break;
            }
            break;
    }
    zero = 0;
    *IndexAddress(q) = 0;
    q->control.bytes.transition = zero;
    if (*(u16 *)&p->action == 0) {
    callback:
        Callback_InvokeActor(p, gUnk_08611C6C[p->choice]);
    }
}
