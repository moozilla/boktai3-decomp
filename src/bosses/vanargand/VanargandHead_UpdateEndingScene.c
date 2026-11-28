#include "bosses/vanargand/scene_departure_display.h"
#include "bosses/vanargand/vanargand_head_transition.h"

u32 Anim_RestartSequence(struct DisplaySequenceState *, void *, u16, u8, u8);
void SceneMover_InterpolateScreenX(struct DepartureActor *, s32);

void VanargandHead_UpdateEndingScene(struct DepartureActor *input)
{
    struct VanargandHeadTransition *motion = (struct VanargandHeadTransition *)input;
    u8 flag = VanargandHead_TakeActionEntry(motion);
    if (flag == TRUE) {
        struct DepartureDrawable *foreground = &input->foreground;
        input->displacementTimer = 0;
        input->displacement = 0;
        input->targetX = 40;
        input->targetMode = 60;
        foreground->sequenceId = 2;
        Anim_SetSequence(&input->foreground.sequence, input->sequenceResource, 2, 0, 0);
        PlayerCue_StepSequenceEndedWithFirstFlipMask(&foreground->sprite,
                                                     &input->foreground.sequence, flag);
        VanargandHead_TransitionTo(motion, (void (*)(void))SceneMover_InterpolateScreenX);
        input->endingPhase = 0;
    }
    switch (input->endingPhase) {
        case 0:
            if (motion->actionFlags[0]) {
                input->foreground.mode = 1;
                input->foreground.sequenceId = 3;
                Anim_SetSequence(&input->foreground.sequence, input->sequenceResource, 3, 0, 0);
                PlayerCue_StepSequenceEndedWithFirstFlipMask(&input->foreground.sprite,
                                                             &input->foreground.sequence, 1);
                input->endingPhase = 1;
                input->endingTimer = 0;
            }
            break;
        case 1:
            if ((s16)input->endingTimer > 120) {
                input->foreground.mode = 0;
                input->targetX = 160;
                input->targetMode = 30;
                VanargandHead_TransitionTo(motion, (void (*)(void))SceneMover_InterpolateScreenX);
                input->endingPhase = 2;
            }
            input->endingTimer++;
            break;
        case 2:
            if (motion->actionFlags[0]) {
                input->endingPhase = 3;
                input->endingTimer = 0;
            }
            break;
        case 3:
            if ((s16)input->endingTimer > 120) {
                input->foreground.mode = 0;
                input->foreground.sequenceId = 3;
                input->foreground.sequence.flags |= 4;
                Anim_RestartSequence(&input->foreground.sequence, input->sequenceResource,
                                     (u16)input->foreground.sequenceId, 0, 0);
                input->targetX = 60;
                input->targetMode = 180;
                VanargandHead_TransitionTo(motion, (void (*)(void))SceneMover_InterpolateScreenX);
                input->endingPhase = 4;
            }
            input->endingTimer++;
            break;
        case 4:
            if (motion->actionFlags[0]) {
                input->endingFinished = 1;
                input->foreground.sequenceId = 0;
                Anim_SetSequence(&input->foreground.sequence, input->sequenceResource, 0, 0, 0);
                PlayerCue_StepSequenceEndedWithFirstFlipMask(&input->foreground.sprite,
                                                             &input->foreground.sequence, 1);
                Trigger_ConsumePending(&((struct DepartureActor *)motion)->messages, 1);
            }
            break;
    }
    motion->actionTimer++;
}
