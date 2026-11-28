#include "global.h"
#include "engine/engine.h"
#include "effects/sun_discs/sun_disc.h"
#include "scene/terrain/terrain_sampling.h"
void Sprite_Remove(void *);
void Sound_PlaySong(u32);
// confidence=low: disc falls under gravity, then enters its impact state at terrain height.
void SunDiscPool_UpdateFallingDisc(struct SunDiscPool *pool, struct SunDiscSprite *disc)
{
    struct SunDiscSprite *sprite = disc;
    u16 height;
    struct DisplaySequenceState *anim = &disc->sequence;

    if (disc->resetPending) {
        disc->flags &= ~1;
        disc->age = 0;
        disc->resetPending = 0;
    }

    SunDisc_StepAnimation(disc, anim, sprite);
    disc->velocity.y -= 4;
    SunDisc_AddVectors(&sprite->position, &sprite->position, &disc->velocity);
    disc->projected = disc->position;
    height = Terrain_SampleHeight(&sprite->position);
    disc->age++;
    if (sprite->position.y <= 0) {
        sprite->flags |= 1;
        pool->used &= ~(1 << disc->slot);
        Sprite_Remove(disc);
        disc->state = 0;
    } else if (sprite->position.y <= (s16)height) {
        sprite->position.y = height;
        disc->velocity.x = 0;
        disc->velocity.y = 0;
        disc->velocity.z = 0;
        disc->state = 3;
        disc->resetPending = 1;
        disc->projected = disc->position;
        Sound_PlaySong(242);
    }
}
