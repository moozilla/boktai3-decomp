#include "bosses/vanargand/scene_departure_display.h"

void ActorDisplay_UpdateAccentSprite(struct DepartureActor *actor)
{
    struct DepartureDrawable *draw = &actor->accent;
    draw->sprite.position.x =
        (*(&actor->screen.x)) - (draw->ended + 38) + *((u16 *)&actor->shakeStrength);
    draw->sprite.position.y = *(&actor->shakeStrength) + 149;
    if (!actor->blinkActive)
        draw->sprite.flags &= ~1;
    if (++draw->ended > 2)
        draw->ended = 0;
    if (draw->mode == 0) {
        if (PlayerCue_StepSequenceEnded(&draw->sprite, &draw->sequence) == 1)
            draw->ended = 0;
    } else
        draw->ended = 0;
}
