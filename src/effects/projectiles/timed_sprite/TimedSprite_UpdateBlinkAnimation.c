#include "effects/projectiles/timed_sprite.h"
#include "player/cutscene/player_cue_sequence.h"

void TimedSprite_BlinkAndRemove(struct TimedSpritePool *, struct TimedSprite *);

static inline u8 *SelectDirection(u8 *angle, u8 *row, u8 *flip)
{
    u8 *f;
    u32 quadrant;
    quadrant = ((*angle + 0x60) >> 6) & 3;
    f = flip;
    if (quadrant > 1) {
        *flip = 1;
        *row = 3 - quadrant;
    } else {
        *flip = 0;
        *row = quadrant;
    }
    return f;
}
// confidence=low: initializes direction-dependent playback before the blinking removal state.
void TimedSprite_UpdateBlinkAnimation(struct TimedSpritePool *pool, struct TimedSprite *input)
{
    struct TimedSprite *const sprite = input;
    u8 direction, mirrored;
    struct TimedSprite *incoming = input;
    if (sprite->enter) {
        u8 *flip = SelectDirection(&incoming->angle, &direction, &mirrored);
        Anim_SetSequence(&sprite->sequence, pool->sequenceData, 19, direction, *flip);
        sprite->blinkAge = 0;
        sprite->enter = 0;
    }
    PlayerCue_StepSequence((struct ContactSwarmSprite *)&sprite->sprite, &sprite->sequence);
    TimedSprite_BlinkAndRemove(pool, sprite);
    sprite->blinkAge++;
}
