#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "bosses/sabata/sabata.h"
s32 Sabata_TakeFrontalContact(void *);
void ProximityVolume_ClearLatch(void *);
void AnimatedHazardManager_RetractAll(void);
s32 Sabata_CanBeStaggered(void *);
void SceneSteeringActor_RequestRemovalAll(void);
void SabataStep_Wait(struct Sabata *);
void SabataStep_Shoot(struct Sabata *);
void SabataStep_SpinAttack(struct Sabata *);
void SabataStep_Patrol(struct Sabata *);
void SabataStep_Search(struct Sabata *);
void SabataStep_Investigate(struct Sabata *);
void SabataStep_Alert(struct Sabata *);
void SabataStep_LookAround(struct Sabata *);
void SabataStep_LayHazards(struct Sabata *);
void SabataStep_Frost(struct Sabata *);
void SabataStep_Summon(struct Sabata *);
void SabataStep_Retreat(struct Sabata *);
void SabataStep_Stagger(struct Sabata *);
void SabataStep_Dazed(struct Sabata *);
void SabataStep_Relocate(struct Sabata *);
static void *sSabataCombatActions[] = {
    SabataStep_Wait,
    SabataStep_Shoot,
    SabataStep_SpinAttack,
    SabataStep_Patrol,
    SabataStep_Search,
    SabataStep_Investigate,
    SabataStep_Alert,
    SabataStep_LookAround,
    SabataStep_LayHazards,
    SabataStep_Frost,
    SabataStep_Summon,
    SabataStep_Retreat,
    SabataStep_Stagger,
    SabataStep_Dazed,
    SabataStep_Relocate,
};
static inline s32 RandomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + RANDOM_TABLE_ADDR);
}
static inline void Sabata_QueueCombatAction(struct Sabata *sabata, u32 action,
                                           u32 variant)
{
    sabata->base.actionMode = action;
    sabata->base.actionIndex = 0;
    sabata->base.actionPhase = variant;
    sabata->base.actionTimer = 0;
    sabata->base.actionEnter = 1;
}
static inline void FaceTarget(struct Sabata *sabata)
{
    sabata->base.body.direction = sabata->base.playerBearings[0];
    {
        s32 d = (sabata->base.body.direction + 96) >> 6;
        u32 mask = 3;
        mask &= d;
        sabata->base.animationFacing4 = mask;
    }
    {
        s32 d = (sabata->base.body.direction + 112) >> 5;
        u32 mask = 7;
        mask &= d;
        sabata->base.animationFacing8 = mask;
    }
}
static inline u8 *IndexAddress(struct Sabata *sabata)
{
    return &sabata->stepOutcome;
}
static inline void SetSpecial(struct Sabata *sabata, u32 value)
{
    sabata->base.locked = value;
}
static inline u16 *ThresholdAddress(struct Sabata *sabata, u32 phase)
{
    return &sabata->stageHealth[phase];
}
static inline u32 *SummonAddress(struct Sabata *sabata, u32 phase)
{
    return &sabata->stageScripts[phase];
}
// confidence=low: selects phase-dependent attacks from the preceding choice and event index
void Sabata_SelectStep(struct Sabata *sabata)
{
    struct Sabata *q = sabata;
    u32 zero;
    if (Sabata_TakeFrontalContact(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_FRONTAL_CONTACT);
    if (!sabata->stepDone && !sabata->stepOutcome)
        goto callback;
    switch (sabata->stage) {
        case 0:
            if (sabata->base.health < *ThresholdAddress(sabata, 0)) {
                if (*SummonAddress(sabata, 0)) {
                    SetSpecial(sabata, 1);
                    Sabata_QueueCombatAction(sabata, 2, 0);
                    sabata->base.actionAnimation = SABATA_MOVE_STAND;
                } else {
                    sabata->stage = 1;
                    Sabata_QueueCombatAction(sabata, 0, 8);
                }
            } else {
                switch (sabata->lastStep) {
                    case 0: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(sabata, 0, 11);
                        } else if (index == 1) {
                            if (sabata->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(sabata, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(sabata, 0, 1);
                            }
                        } else if (index == 2) {
                            FaceTarget(sabata);
                            Sabata_QueueCombatAction(sabata, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(sabata, 0, 5);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 3);
                        }
                    } break;
                    case 1: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(sabata, 0, 11);
                        } else if (index) {
                            Sabata_QueueCombatAction(sabata, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 4);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanBeStaggered(q);
                        if (result) {
                            Sabata_QueueCombatAction(sabata, 0, 12);
                        } else {
                            u32 index = *IndexAddress(q);
                            if (index == 0) {
                                Sabata_QueueCombatAction(sabata, 0, 4);
                            } else if (index == 2) {
                                Sabata_QueueCombatAction(sabata, 0, 14);
                            }
                        }
                    } break;
                    case 3: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(sabata, 0, 11);
                        } else if (index == 1) {
                            Sabata_QueueCombatAction(sabata, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(sabata, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(sabata);
                            Sabata_QueueCombatAction(sabata, 0, 6);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 3);
                        }
                    } break;
                    case 4: {
                        s16 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(sabata, 0, 11);
                        } else if ((u8)(index - 1) <= 1) {
                            if (sabata->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(sabata, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(sabata, 0, 1);
                            }
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(sabata, 0, 5);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 3);
                        }
                    } break;
                    case 5: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(sabata, 0, 11);
                        } else if (index == 1) {
                            Sabata_QueueCombatAction(sabata, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(sabata, 0, 5);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 7);
                        }
                    } break;
                    case 6: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(sabata, 0, 11);
                        } else {
                            if (sabata->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(sabata, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(sabata, 0, 1);
                            }
                        }
                    } break;
                    case 7: {
                        u32 index = *IndexAddress(q);
                        if (index == 4) {
                            Sabata_QueueCombatAction(sabata, 0, 11);
                        } else if (index == 1) {
                            Sabata_QueueCombatAction(sabata, 0, 6);
                        } else if (index == 3) {
                            Sabata_QueueCombatAction(sabata, 0, 5);
                        } else if (index == 2) {
                            FaceTarget(sabata);
                            Sabata_QueueCombatAction(sabata, 0, 6);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 4);
                        }
                    } break;
                    case 11: {
                        if (sabata->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(sabata, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 1);
                        }
                    } break;
                    case 12: {
                        Sabata_QueueCombatAction(sabata, 0, 13);
                    } break;
                    case 13: {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(sabata, 0, 14);
                        }
                    } break;
                    case 14: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (sabata->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(sabata, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(sabata, 0, 1);
                            }
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 3);
                        }
                    } break;
                }
            }
            break;
        case 1:
            if (sabata->base.health < *ThresholdAddress(sabata, 1)) {
                ProximityVolume_ClearLatch(sabata->proximityVolume);
                AnimatedHazardManager_RetractAll();
                if (*SummonAddress(sabata, 1)) {
                    sabata->base.locked = 1;
                    Sabata_QueueCombatAction(sabata, 2, 0);
                    sabata->base.actionAnimation = SABATA_MOVE_STAND;
                } else {
                    sabata->stage = 2;
                    Sabata_QueueCombatAction(sabata, 0, 10);
                }
            } else {
                switch (sabata->lastStep) {
                    case 0:
                    case 1:
                    case 3:
                    case 6:
                    case 7:
                        Sabata_QueueCombatAction(sabata, 0, 8);
                        break;
                    case 13: {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(sabata, 0, 8);
                        }
                    } break;
                    case 2: {
                        s32 result = Sabata_CanBeStaggered(q);
                        if (result) {
                            Sabata_QueueCombatAction(sabata, 0, 12);
                        } else {
                            u32 index = *IndexAddress(q);
                            if (index == 0) {
                                Sabata_QueueCombatAction(sabata, 0, 8);
                            } else if (index == 2) {
                                Sabata_QueueCombatAction(sabata, 0, 14);
                            }
                        }
                    } break;
                    case 8: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (sabata->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(sabata, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(sabata, 0, 1);
                            }
                            ProximityVolume_ClearLatch(q->proximityVolume);
                            AnimatedHazardManager_RetractAll();
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 9);
                        }
                    } break;
                    case 9: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            Sabata_QueueCombatAction(sabata, 0, 13);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 8);
                        }
                        ProximityVolume_ClearLatch(q->proximityVolume);
                        AnimatedHazardManager_RetractAll();
                    } break;
                    case 11: {
                        if (sabata->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(sabata, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 1);
                        }
                    } break;
                    case 12: {
                        Sabata_QueueCombatAction(sabata, 0, 13);
                    } break;
                    case 14: {
                        u32 index = *IndexAddress(q);
                        if (index == 2) {
                            if (sabata->base.playerDistances[0] <= 0x23FFF) {
                                Sabata_QueueCombatAction(sabata, 0, 2);
                            } else {
                                Sabata_QueueCombatAction(sabata, 0, 1);
                            }
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 3);
                        }
                    } break;
                }
            }
            break;
        case 2:
            switch (sabata->lastStep) {
                case 0: {
                    u32 index = *IndexAddress(q);
                    if (index == 1) {
                        if (sabata->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(sabata, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 1);
                        }
                    } else if (index == 2) {
                        FaceTarget(sabata);
                        Sabata_QueueCombatAction(sabata, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(sabata, 0, 5);
                    } else {
                        Sabata_QueueCombatAction(sabata, 0, 3);
                    }
                } break;
                case 1: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(sabata, 0, 11);
                    } else if (index) {
                        Sabata_QueueCombatAction(sabata, 0, 2);
                    } else {
                        Sabata_QueueCombatAction(sabata, 0, 4);
                    }
                } break;
                case 2: {
                    s32 result = Sabata_CanBeStaggered(q);
                    if (result) {
                        Sabata_QueueCombatAction(sabata, 0, 12);
                    } else {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(sabata, 0, 4);
                        } else if (index == 2) {
                            Sabata_QueueCombatAction(sabata, 0, 14);
                        }
                    }
                } break;
                case 3: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(sabata, 0, 11);
                    } else if (index == 1) {
                        Sabata_QueueCombatAction(sabata, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(sabata, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(sabata);
                        Sabata_QueueCombatAction(sabata, 0, 6);
                    } else {
                        u32 random = (RandomValue() >> 8) & 7;
                        if (random == 0) {
                            Sabata_QueueCombatAction(sabata, 0, 10);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 3);
                        }
                    }
                } break;
                case 4: {
                    s16 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(sabata, 0, 11);
                    } else if ((u8)(index - 1) <= 1) {
                        if (sabata->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(sabata, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 1);
                        }
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(sabata, 0, 5);
                    } else {
                        goto random_fallback;
                    }
                } break;
                case 5: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(sabata, 0, 11);
                    } else if (index == 1) {
                        Sabata_QueueCombatAction(sabata, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(sabata, 0, 5);
                    } else {
                        Sabata_QueueCombatAction(sabata, 0, 7);
                    }
                } break;
                case 6: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(sabata, 0, 11);
                    } else {
                        if (sabata->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(sabata, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 1);
                        }
                    }
                } break;
                case 7: {
                    u32 index = *IndexAddress(q);
                    if (index == 4) {
                        Sabata_QueueCombatAction(sabata, 0, 11);
                    } else if (index == 1) {
                        Sabata_QueueCombatAction(sabata, 0, 6);
                    } else if (index == 3) {
                        Sabata_QueueCombatAction(sabata, 0, 5);
                    } else if (index == 2) {
                        FaceTarget(sabata);
                        Sabata_QueueCombatAction(sabata, 0, 6);
                    } else {
                        Sabata_QueueCombatAction(sabata, 0, 4);
                    }
                } break;
                case 11: {
                    if (sabata->base.playerDistances[0] <= 0x23FFF) {
                        Sabata_QueueCombatAction(sabata, 0, 2);
                    } else {
                        Sabata_QueueCombatAction(sabata, 0, 1);
                    }
                } break;
                case 10: {
                    if (Sabata_CanBeStaggered(q)) {
                        SceneSteeringActor_RequestRemovalAll();
                        Sabata_QueueCombatAction(sabata, 0, 12);
                    } else {
                        u32 index = *IndexAddress(q);
                        if (index == 0) {
                            Sabata_QueueCombatAction(sabata, 0, 3);
                        }
                    }
                } break;
                case 12: {
                    Sabata_QueueCombatAction(sabata, 0, 13);
                } break;
                case 13: {
                    u32 index = *IndexAddress(q);
                    if (index == 0) {
                        Sabata_QueueCombatAction(sabata, 0, 0);
                    }
                } break;
                case 14: {
                    u32 index = *IndexAddress(q);
                    if (index == 2) {
                        if (sabata->base.playerDistances[0] <= 0x23FFF) {
                            Sabata_QueueCombatAction(sabata, 0, 2);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 1);
                        }
                    } else {
                    random_fallback: {
                        u32 random = (RandomValue() >> 8) & 1;
                        if (random == 0) {
                            Sabata_QueueCombatAction(sabata, 0, 10);
                        } else {
                            Sabata_QueueCombatAction(sabata, 0, 3);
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
    if (sabata->base.actionMode == 0 && sabata->base.actionIndex == 0) {
    callback:
        Callback_InvokeActor(sabata, sSabataCombatActions[sabata->base.actionPhase]);
    }
}
