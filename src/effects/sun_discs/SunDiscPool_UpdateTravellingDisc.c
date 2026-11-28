#include "global.h"
#include "engine/math/math_shift.h"
#include "engine/engine_globals.h"
#include "effects/sun_discs/sun_disc.h"
#include "scene/terrain/terrain_sampling.h"

void Sprite_Remove(void *);
void Sound_PlaySong(u32);

s32 Math_Atan2(s32, s32);
extern const s16 gUnk_086149C4[];

static inline void SunDisc_PolarOffset(s32 angle, s32 radius, struct ContactPosition *out)
{
    out->x = Math_ShiftTowardZero(gUnk_086149C4[(angle + 64) & 255] * radius, 12);
    out->y = 0;
    out->z = Math_ShiftTowardZero(gUnk_086149C4[angle & 255] * radius, 12);
}

static inline u8 SunDisc_TestFallFlags(u32 mask, u16 *flags)
{
    if (*flags & mask)
        return 1;
    return 0;
}

static inline void SunDisc_Difference(struct ContactPosition *out, struct ContactPosition *a,
                                      struct ContactPosition *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

// confidence=low: updates a disc's sprite and position each frame, advancing its animation and falling state
void SunDiscPool_UpdateTravellingDisc(struct SunDiscPool *pool, struct SunDiscSprite *disc)
{
    struct SunDiscSprite *sprite = disc;
    struct DisplaySequenceState *anim = &disc->sequence;
    struct ContactPosition ahead, delta;
    s16 *velocityZ;
    u16 height;
    if (disc->resetPending) {
        disc->flags &= ~1;
        disc->age = 0;
        disc->resetPending = 0;
    }
    SunDisc_StepAnimation(disc, anim, sprite);
    SunDisc_AddVectors(&sprite->position, &sprite->position, &disc->velocity);
    disc->projected = disc->position;
    SunDisc_PolarOffset(Math_Atan2(disc->velocity.x, disc->velocity.z), 32, &ahead);
    velocityZ = &disc->velocity.z;
    SunDisc_AddVectors(&ahead, &ahead, &sprite->position);
    if (!SunDisc_TestFallFlags(1, &disc->fallFlags)) {
        struct ContactPosition *difference = &delta;
        struct ContactPosition *previous = &disc->projected;
        SunDisc_Difference(difference, &disc->target, previous);
        if (delta.x * delta.x + delta.z * delta.z <= 0xBD0F) {
            disc->fallFlags |= 1;
            disc->velocity.y -= 4;
        }
    } else {
        disc->velocity.y -= 4;
    }
    height = Terrain_SampleHeight(&ahead);
    Collider_SetPosition(disc->collider, &sprite->position, 0);
    Collider_Refresh(disc->collider);
    disc->age++;
    if (sprite->position.y <= 0) {
        sprite->flags |= 1;
        pool->used &= ~(1 << disc->slot);
        Sprite_Remove(disc);
        disc->state = 0;
    } else if (sprite->position.y <= (s16)height) {
        sprite->position.x -= disc->velocity.x;
        sprite->position.y -= disc->velocity.y;
        sprite->position.z = sprite->position.z - *velocityZ;
        disc->velocity.x = 0;
        disc->velocity.y = 0;
        *velocityZ = 0;
        disc->state = 3;
        disc->resetPending = 1;
        disc->projected = disc->position;
        Sound_PlaySong(242);
    }
}
