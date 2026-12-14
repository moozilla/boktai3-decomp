#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "bosses/sabata/sabata.h"

/* Within this distance he spins instead of shooting. */
#define SABATA_CLOSE_RANGE 384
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
static inline u8 *OutcomeAddress(struct Sabata *sabata)
{
    return &sabata->stepOutcome;
}
static inline void SetLocked(struct Sabata *sabata, u32 value)
{
    sabata->base.locked = value;
}
static inline u16 *StageHealthAddress(struct Sabata *sabata, u32 stage)
{
    return &sabata->stageHealth[stage];
}
static inline u32 *StageScriptAddress(struct Sabata *sabata, u32 stage)
{
    return &sabata->stageScripts[stage];
}
/* The AI mode, once a frame. When the current step has ended (stepDone, or an outcome such as
 * seeing or being hurt by the player), pick the next step from the stage, the step that just
 * ended and its outcome; then run the step. Crossing a stage's health threshold runs that stage's
 * script (script mode) if it has one, or else moves to the next stage directly. Stage 0 is
 * hide-and-seek with shots and spins, stage 1 lays hazards and frost, stage 2 adds summons. */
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
            if (sabata->base.health < *StageHealthAddress(sabata, 0)) {
                if (*StageScriptAddress(sabata, 0)) {
                    SetLocked(sabata, 1);
                    Sabata_StartStep(sabata, SABATA_MODE_SCRIPT, 0, 0);
                    sabata->base.actionAnimation = SABATA_MOVE_STAND;
                } else {
                    sabata->stage = 1;
                    Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_LAY_HAZARDS);
                }
            } else {
                switch (sabata->lastStep) {
                    case SABATA_STEP_WAIT: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                        } else if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                            if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                            } else {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                            }
                        } else if (outcome == SABATA_OUTCOME_HURT) {
                            FaceTarget(sabata);
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                        } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    } break;
                    case SABATA_STEP_SHOOT: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                        } else if (outcome) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SEARCH);
                        }
                    } break;
                    case SABATA_STEP_SPIN_ATTACK: {
                        s32 result = Sabata_CanBeStaggered(q);
                        if (result) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_STAGGER);
                        } else {
                            u32 outcome = *OutcomeAddress(q);
                            if (outcome == SABATA_OUTCOME_FINISHED) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SEARCH);
                            } else if (outcome == SABATA_OUTCOME_HURT) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RELOCATE);
                            }
                        }
                    } break;
                    case SABATA_STEP_PATROL: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                        } else if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                        } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                        } else if (outcome == SABATA_OUTCOME_HURT) {
                            FaceTarget(sabata);
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    } break;
                    case SABATA_STEP_SEARCH: {
                        s16 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                        } else if ((u8)(outcome - 1) <= 1) {
                            if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                            } else {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                            }
                        } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    } break;
                    case SABATA_STEP_INVESTIGATE: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                        } else if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                        } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_LOOK_AROUND);
                        }
                    } break;
                    case SABATA_STEP_ALERT: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                        } else {
                            if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                            } else {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                            }
                        }
                    } break;
                    case SABATA_STEP_LOOK_AROUND: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                        } else if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                        } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                        } else if (outcome == SABATA_OUTCOME_HURT) {
                            FaceTarget(sabata);
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SEARCH);
                        }
                    } break;
                    case SABATA_STEP_RETREAT: {
                        if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                        }
                    } break;
                    case SABATA_STEP_STAGGER: {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_DAZED);
                    } break;
                    case SABATA_STEP_DAZED: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FINISHED) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RELOCATE);
                        }
                    } break;
                    case SABATA_STEP_RELOCATE: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_HURT) {
                            if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                            } else {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                            }
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    } break;
                }
            }
            break;
        case 1:
            if (sabata->base.health < *StageHealthAddress(sabata, 1)) {
                ProximityVolume_ClearLatch(sabata->proximityVolume);
                AnimatedHazardManager_RetractAll();
                if (*StageScriptAddress(sabata, 1)) {
                    sabata->base.locked = 1;
                    Sabata_StartStep(sabata, SABATA_MODE_SCRIPT, 0, 0);
                    sabata->base.actionAnimation = SABATA_MOVE_STAND;
                } else {
                    sabata->stage = 2;
                    Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SUMMON);
                }
            } else {
                switch (sabata->lastStep) {
                    case SABATA_STEP_WAIT:
                    case SABATA_STEP_SHOOT:
                    case SABATA_STEP_PATROL:
                    case SABATA_STEP_ALERT:
                    case SABATA_STEP_LOOK_AROUND:
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_LAY_HAZARDS);
                        break;
                    case SABATA_STEP_DAZED: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FINISHED) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_LAY_HAZARDS);
                        }
                    } break;
                    case SABATA_STEP_SPIN_ATTACK: {
                        s32 result = Sabata_CanBeStaggered(q);
                        if (result) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_STAGGER);
                        } else {
                            u32 outcome = *OutcomeAddress(q);
                            if (outcome == SABATA_OUTCOME_FINISHED) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_LAY_HAZARDS);
                            } else if (outcome == SABATA_OUTCOME_HURT) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RELOCATE);
                            }
                        }
                    } break;
                    case SABATA_STEP_LAY_HAZARDS: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_HURT) {
                            if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                            } else {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                            }
                            ProximityVolume_ClearLatch(q->proximityVolume);
                            AnimatedHazardManager_RetractAll();
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_FROST);
                        }
                    } break;
                    case SABATA_STEP_FROST: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_HURT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_DAZED);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_LAY_HAZARDS);
                        }
                        ProximityVolume_ClearLatch(q->proximityVolume);
                        AnimatedHazardManager_RetractAll();
                    } break;
                    case SABATA_STEP_RETREAT: {
                        if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                        }
                    } break;
                    case SABATA_STEP_STAGGER: {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_DAZED);
                    } break;
                    case SABATA_STEP_RELOCATE: {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_HURT) {
                            if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                            } else {
                                Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                            }
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    } break;
                }
            }
            break;
        case 2:
            switch (sabata->lastStep) {
                case SABATA_STEP_WAIT: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                        if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                        }
                    } else if (outcome == SABATA_OUTCOME_HURT) {
                        FaceTarget(sabata);
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                    } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                    } else {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                    }
                } break;
                case SABATA_STEP_SHOOT: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                    } else if (outcome) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                    } else {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SEARCH);
                    }
                } break;
                case SABATA_STEP_SPIN_ATTACK: {
                    s32 result = Sabata_CanBeStaggered(q);
                    if (result) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_STAGGER);
                    } else {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FINISHED) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SEARCH);
                        } else if (outcome == SABATA_OUTCOME_HURT) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RELOCATE);
                        }
                    }
                } break;
                case SABATA_STEP_PATROL: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                    } else if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                    } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                    } else if (outcome == SABATA_OUTCOME_HURT) {
                        FaceTarget(sabata);
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                    } else {
                        u32 random = (RandomValue() >> 8) & 7;
                        if (random == 0) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SUMMON);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    }
                } break;
                case SABATA_STEP_SEARCH: {
                    s16 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                    } else if ((u8)(outcome - 1) <= 1) {
                        if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                        }
                    } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                    } else {
                        goto random_fallback;
                    }
                } break;
                case SABATA_STEP_INVESTIGATE: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                    } else if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                    } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                    } else {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_LOOK_AROUND);
                    }
                } break;
                case SABATA_STEP_ALERT: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                    } else {
                        if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                        }
                    }
                } break;
                case SABATA_STEP_LOOK_AROUND: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_FRONTAL_CONTACT) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RETREAT);
                    } else if (outcome == SABATA_OUTCOME_SAW_PLAYER) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                    } else if (outcome == SABATA_OUTCOME_STIMULUS) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_INVESTIGATE);
                    } else if (outcome == SABATA_OUTCOME_HURT) {
                        FaceTarget(sabata);
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_ALERT);
                    } else {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SEARCH);
                    }
                } break;
                case SABATA_STEP_RETREAT: {
                    if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                    } else {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                    }
                } break;
                case SABATA_STEP_SUMMON: {
                    if (Sabata_CanBeStaggered(q)) {
                        SceneSteeringActor_RequestRemovalAll();
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_STAGGER);
                    } else {
                        u32 outcome = *OutcomeAddress(q);
                        if (outcome == SABATA_OUTCOME_FINISHED) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    }
                } break;
                case SABATA_STEP_STAGGER: {
                    Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_DAZED);
                } break;
                case SABATA_STEP_DAZED: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_FINISHED) {
                        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_WAIT);
                    }
                } break;
                case SABATA_STEP_RELOCATE: {
                    u32 outcome = *OutcomeAddress(q);
                    if (outcome == SABATA_OUTCOME_HURT) {
                        if (sabata->base.playerDistances[0] < SABATA_CLOSE_RANGE * SABATA_CLOSE_RANGE) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SPIN_ATTACK);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SHOOT);
                        }
                    } else {
                    random_fallback: {
                        u32 random = (RandomValue() >> 8) & 1;
                        if (random == 0) {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_SUMMON);
                        } else {
                            Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
                        }
                    }
                    }
                } break;
            }
            break;
    }
    zero = 0;
    *OutcomeAddress(q) = 0;
    q->stepDone = zero;
    if (sabata->base.actionMode == 0 && sabata->base.actionIndex == 0) {
    callback:
        Callback_InvokeActor(sabata, sSabataCombatActions[sabata->base.actionPhase]);
    }
}
