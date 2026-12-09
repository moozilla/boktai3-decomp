#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_EnterIdleState(struct StateActor *);
void VanargandHead_EnterMovementState(struct StateActor *);
void VanargandHead_EnterAlternateMovementState(struct StateActor *);
void VanargandHead_EnterRandomizedActionState(struct StateActor *);
void VanargandHead_EnterSequenceTwoActionState(struct StateActor *);
void VanargandHead_EnterDelayedMovementState(struct StateActor *);
void VanargandHead_UpdateMainStateTransition(struct StateActor *);
void VanargandHead_UpdateAlternateStateTransition(struct StateActor *);
void VanargandHead_UpdateDestroyTransition(struct StateActor *);
static void (*const sVanargandHeadMotionHandlers[])(struct StateActor *) = {
    VanargandHead_EnterIdleState,
    VanargandHead_EnterMovementState,
    VanargandHead_EnterAlternateMovementState,
    VanargandHead_EnterRandomizedActionState,
    VanargandHead_EnterSequenceTwoActionState,
    VanargandHead_EnterDelayedMovementState,
    VanargandHead_UpdateMainStateTransition,
    VanargandHead_UpdateAlternateStateTransition,
    VanargandHead_UpdateDestroyTransition,
};
s32 Callback_InvokeActor(void *, void *);

static inline void BeginPhase(struct DepartureActor *actor, s32 phase)
{
    actor->statePhase = phase;
    actor->stateCounter = 0;
    actor->stateEntered = 1;
}

// A second pointer to the actor keeps the two phase branches from being merged
// into one tail.
void VanargandHead_UpdateMotionPhase(struct DepartureActor *actor)
{
    struct DepartureActor *self = actor;
    if (actor->finished)
        BeginPhase(actor, 1);
    Callback_InvokeActor(actor, sVanargandHeadMotionHandlers[actor->statePhase]);
    if ((u8)(actor->statePhase - 1) <= 1) {
        if (self->stateCounter > 60 || (self->speed <= 0x1FFF && self->stateCounter > 30)) {
            if (self->previousMotion == 4) {
                BeginPhase(self, 3);
                self->previousMotion = 3;
            } else {
                BeginPhase(self, 4);
                self->previousMotion = 4;
            }
        }
    }
}
