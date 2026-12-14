#include "bosses/sabata/sabata.h"
#include "bosses/state_actor_action_entry.h"
#include "scene/actor/scene_actors.h"

static inline void BossTask_SetStep(struct Sabata *sabata, u32 step)
{
    sabata->stage = step;
}

/* Registry routine 4EC9: cycles the singleton in slot 2 through steps 0-2
   (+0x4EA), entering state 8, 10 or 3, then clears +0xB3, +0x4EB, +0x4E8. */
void Sabata_ScriptAdvanceStage(void)
{
    struct StateActor *actor = SceneActors_GetBySlot(2);
    struct Sabata *p = (struct Sabata *)actor;
    u8 cleared;
    if (p) {
        if (p->stage == 0) {
            p->stage = 1;
            SceneActorState_StartAction(actor, SABATA_MODE_AI, 0, SABATA_STEP_LAY_HAZARDS);
        } else if (p->stage == 1) {
            BossTask_SetStep(p, 2);
            SceneActorState_StartAction(actor, SABATA_MODE_AI, 0, SABATA_STEP_SUMMON);
        } else {
            BossTask_SetStep(p, 0);
            SceneActorState_StartAction(actor, SABATA_MODE_AI, 0, SABATA_STEP_PATROL);
        }
        cleared = 0;
        actor->locked = cleared;
        p->stepOutcome = 0;
        p->stepDone = 0;
    }
}
