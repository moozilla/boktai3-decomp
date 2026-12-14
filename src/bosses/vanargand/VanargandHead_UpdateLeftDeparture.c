#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_DestroyTask(void *);

void VanargandHead_UpdateLeftDeparture(struct DepartureActor *input, s32 time)
{
    struct DepartureActor *actor = input;
    DepartureActor_EnterDisplay(actor);
    actor->velocity = -0x5000;
    actor->acceleration = 0;
    actor->position.x += actor->velocity;
    if (actor->screen.x < 0) {
        void (*callback)(void *, int) = (void (*)(void *, int))VanargandHead_DestroyTask;
        input->base.actionCallback = callback;
        input->base.callbackFrame = 0;
        input->base.actionChanged = 1;
        input->base.reactionPhase = 0;
        input->base.reactionTimer = 0;
    }
    ActorDisplay_UpdateScreenAnchor(input);
    ActorDisplay_UpdateForegroundSprite(input);
    ActorDisplay_UpdateAccentSprite(input);
    VanargandHead_EmitPeriodicParticles(input, time);
}
