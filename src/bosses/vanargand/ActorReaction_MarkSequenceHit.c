#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateHitSensitiveDeparture(struct DepartureActor *, s32);

struct ActorReactionEvent {
    u32 unknown0, sequence;
};

void ActorReaction_MarkSequenceHit(struct DepartureActor *actor, struct ActorReactionEvent *event)
{
    actor->unknown58C = 1;
    if (actor->base.actionCallback == (void (*)(void *, int))VanargandHead_UpdateHitSensitiveDeparture &&
        event->sequence == actor->playerIndex + 1) {
        actor->hit = 1;
        actor->velocity >>= 1;
    }
}
