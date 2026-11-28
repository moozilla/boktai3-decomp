#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

void VanargandHead_UpdateTransitionDisplay(struct DepartureActor *actor)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)actor;
    u32 entered = VanargandHead_TakeActionEntry(motion);
    if (entered == 1) {
        struct DepartureDrawable *foreground = &actor->foreground;
        struct DisplaySequenceState *state;
        foreground->sequenceId = 2;
        state = &actor->foreground.sequence;
        Anim_SetSequence(state, actor->sequenceResource, 2, 0, 0);
        PlayerCue_StepSequenceEndedWithFirstFlipMask(&foreground->sprite, state, entered);
    }
    if (motion->actionTimer == 120) {
        struct DepartureDrawable *foreground;
        struct DisplaySequenceState *state;
        actor->foreground.sequenceId = 0;
        state = &actor->foreground.sequence;
        Anim_SetSequence(state, actor->sequenceResource, 0, 0, 0);
        foreground = &actor->foreground;
        PlayerCue_StepSequenceEnded(&foreground->sprite, state);
        Trigger_ConsumePending(&((struct DepartureActor *)motion)->messages, 1);
    }
    motion->actionTimer++;
}
