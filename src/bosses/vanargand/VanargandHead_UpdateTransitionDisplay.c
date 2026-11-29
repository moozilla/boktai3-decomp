#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_UpdateTransitionDisplay(struct DepartureActor *actor)
{
    struct StateActor *base = (struct StateActor *)actor;
    u32 entered = StateActor_ConsumeActionEntry(base);
    if (entered == 1) {
        struct DepartureDrawable *foreground = &actor->foreground;
        struct DisplaySequenceState *state;
        foreground->sequenceId = 2;
        state = &actor->foreground.sequence;
        Anim_SetSequence(state, actor->sequenceResource, 2, 0, 0);
        PlayerCue_StepSequenceEndedWithFirstFlipMask(&foreground->sprite, state, entered);
    }
    if (base->actionTimer == 120) {
        struct DepartureDrawable *foreground;
        struct DisplaySequenceState *state;
        actor->foreground.sequenceId = 0;
        state = &actor->foreground.sequence;
        Anim_SetSequence(state, actor->sequenceResource, 0, 0, 0);
        PlayerCue_StepSequenceEnded(&actor->foreground.sprite, state);
        Trigger_ConsumePending(base->receiver2, 1);
    }
    base->actionTimer++;
}
