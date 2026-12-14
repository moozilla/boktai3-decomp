#include "bosses/vanargand/scene_departure_display.h"

s32 Div(s32, s32);

void SceneMover_InterpolateScreenX(struct DepartureActor *actor, s32 frame)
{
    struct DepartureActor *tween = actor;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        actor->startScreenX = actor->screen.x;
    }
    if (frame <= (s16)actor->targetMode)
        actor->screen.x = actor->startScreenX + Div((actor->targetX - actor->startScreenX) * frame,
                                                    (s16)actor->targetMode);
    else
        actor->screen.x = actor->targetX;
    if (frame == (s16)tween->targetMode)
        actor->base.actionFinished = 1;
}
