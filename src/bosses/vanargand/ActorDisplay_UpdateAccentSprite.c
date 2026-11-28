#include "bosses/vanargand/scene_departure_display.h"

void ActorDisplay_UpdateAccentSprite(struct DepartureActor *actor)
{
    struct DepartureDrawable *draw = &actor->accent;
    u16 *origin;
    u16 *screen = (u16 *)&actor->screen.x;
    s32 offset = draw->ended + 38;
    u16 x = *screen;
    origin = (u16 *)&actor->shakeStrength;
    x = x - offset + *origin;
    draw->sprite.position.x = x;
    draw->sprite.position.y = *origin + 149;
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
