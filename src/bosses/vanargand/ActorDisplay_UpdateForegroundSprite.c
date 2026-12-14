#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
#include "player/cutscene/player_cue_sequence.h"

void ActorDisplay_UpdateForegroundSprite(struct DepartureActor *actor)
{
    struct DepartureDrawable *draw = &actor->foreground;
    draw->ended = 0;
    draw->sprite.position.x =
        actor->screen.x + DEPARTURE_FOREGROUND_X + actor->shakeStrength + actor->shakeX;
    draw->sprite.position.y = actor->jitter + (actor->displacement + DEPARTURE_FOREGROUND_Y) +
                              actor->dispersalTimer + actor->shakeStrength + actor->shakeZ;
    if (actor->base.actionPhase != 9) {
        if (actor->base.locked && actor->alternateLayer)
            draw->sprite.flags |= 1;
        else
            draw->sprite.flags &= ~1;
    }
    if (draw->mode != 1)
        draw->ended = PlayerCue_StepSequenceEnded(&draw->sprite, &draw->sequence);
}
