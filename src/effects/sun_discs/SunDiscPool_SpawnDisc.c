#include "global.h"
#include "engine/ram.h"

#include "effects/sun_discs/sun_disc.h"

extern const s16 gUnk_086149C4[];
struct SunDiscPool *SunDiscPool_GetOrCreate(void);
struct SunDiscSprite *SunDiscPool_AllocSprite(struct SunDiscPool *);
void Sprite_Init(void *, void *, s32);
void Anim_SetSequence(void *, void *, u32, u32, u32);
void AnimData_SelectPaletteBank(void *, s32);
s32 Math_Atan2(s32, s32);
void SunDiscPool_InitCollider(void *, s32, s32, s32, s32);

static inline s32 TruncateShift(s32 value, u32 shift)
{
    if (value >= 0)
        return value >> shift;
    return -(-value >> shift);
}

/* Each of the three callers passes -20 as the final argument. */
void SunDiscPool_SpawnDisc(const struct ContactPosition *fromArg,
                           const struct ContactPosition *toArg, s32 aArg, s32 bArg, s32 c, s32 d,
                           u32 e, s32 speed, s32 unused)
{
    s32 a = aArg;
    const struct ContactPosition *to = toArg;
    s32 b = bArg;
    u32 zero;
    struct SunDiscSprite *sprite;
    struct SunDiscPool *pool = (void *)gSunDiscPool;
    struct SunDiscSprite *s;
    struct SunDiscDelta delta;
    s32 angle;
    if (!pool) {
        pool = SunDiscPool_GetOrCreate();
        if (!pool)
            return;
    }
    zero = pool->suspended;
    if (zero != 0)
        return;
    s = SunDiscPool_AllocSprite(pool);
    if (!s)
        return;
    s->state = 1;
    s->fallFlags = zero;
    s->timer = e;
    {
        struct ContactPosition *t = &s->target;
        *t = *to;
    }
    s->resetPending = 1;
    sprite = s;
    Sprite_Init(s, pool->graphics, 0);
    Anim_SetSequence(&s->sequence, pool->sequenceResource, 0, 0, zero);
    AnimData_SelectPaletteBank(s->graphics, 1);
    {
        const struct ContactPosition *src = fromArg;
        s->position = *src;
    }
    {
        struct SunDiscDelta *out = &delta;
        struct ContactPosition *own = &s->position;
        out->x = to->x - s->position.x;
        out->y = to->y - own->y;
        out->z = to->z - own->z;
        angle = Math_Atan2(out->x, out->z);
    }
    {
        s32 sine = gUnk_086149C4[(angle + 0x40) & 0xFF];
        s32 spd = speed;
        s->velocity.x = TruncateShift(spd * sine, 12);
    }
    {
        u32 d;
        s32 sine;
        sine = gUnk_086149C4[angle & 0xFF];
        s->velocity.z = TruncateShift(sine * speed, 12);
    }
    s->velocity.y = 0;
    {
        struct SunDiscSprite *t = sprite;
        t->flags |= 1;
        t->priority = 2;
    }
    SunDiscPool_InitCollider(s, a, b, c, d);
}
