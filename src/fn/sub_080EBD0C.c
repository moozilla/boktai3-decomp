#include "octopus.h"

/* SceneActorControl_UpdateMotionPhase_080EBD0C: same code as SceneActorControl_UpdateMotionPhase at another address (ported by relatives.py; provisional name) */

/* Ivy drawable reset (tentative): clears the context's capture flags, moves the actor by 0x20
 * on x and z, copies the position to the drawable, selects directional entry 0 and steps the
 * display sequence (the step is ScenePanelRig_TickSprites's, with the same pins). The drawable
 * pointer passes through r0, as in the ROM. */

void SceneActorControl_UpdateMotionPhase_080EBD0C(struct SceneActorRegistryResetView *actor)
{
    {
        struct Octopus *context = actor->context;
        context->captureFlags = 0;
        context->missedTargets = 0;
    }
    actor->body.position.x += 0x20;
    actor->body.position.z += 0x20;
    if (!actor->drawableKind)
        *(struct OctopusPlacement *)((u8 *)actor->drawable + 0x1C) =
            *(struct OctopusPlacement *)&actor->body.position;
    else
        *(struct OctopusPlacement *)((u8 *)actor->drawable + 0x40) =
            *(struct OctopusPlacement *)&actor->body.position;
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
    {
        struct SceneActorControlMotionDrawable *drawable = actor->drawable;
        DisplaySequence_StepState(drawable, &drawable->sequence);
    }
}
