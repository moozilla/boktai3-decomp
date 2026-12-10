#include "global.h"
#include "bosses/vanargand/sprite_trail.h"
#include "scene/collision/spatial_index.h"
// State 0 trail update: moves by velocity (eighth speed for the first 32 frames) plus drift; updates colliders and history; goes to state 2 after 0x77 f
void Vector3_CopyComponents(struct TrailVector *, struct TrailVector *);
void Vector3_AddComponents(struct TrailVector *, struct TrailVector *, struct TrailVector *);
void SpriteTrail_UpdatePositions(struct SpriteTrail *);
static inline void SpriteTrail_SetState(struct SpriteTrail *p, u8 state)
{
    p->state = state;
    p->entered = 1;
    p->frame = 0;
}
// confidence=low: moves a falling trail (slowly for its first 32 frames) and its points with
// the scroll; it bursts after 120 frames or lands once y turns positive.
void SpriteTrail_UpdateLaunch(void *unused, struct SpriteTrail *p)
{
    struct TrailVector step;
    s32 i;
    u32 *flags;
    s32 mask;
    if (p->entered) {
        p->entered = 0;
        flags = &((struct SpatialEntry *)p->passiveCollider)->flags;
        mask = ~1;
        *flags &= mask;
    }
    Vector3_CopyComponents(&step, &p->velocity);
    if (p->frame < 0x20) {
        step.x >>= 3;
        step.y >>= 3;
        step.z >>= 3;
    }
    step.x += p->style;
    Vector3_AddComponents(&p->position, &p->position, &step);
    for (i = 0; i < 4; i++)
        p->history[i].x += p->style;
    Collider_SetFixedPositionWithYOffset((struct SpatialEntry *)p->passiveCollider, &p->position, 0);
    Collider_SetFixedPositionWithYOffset((struct SpatialEntry *)p->collider, &p->position, 0);
    SpatialIndex_InsertEntry((struct SpatialEntry *)p->collider);
    SpriteTrail_UpdatePositions(p);
    if (p->frame > 0x77)
        SpriteTrail_SetState(p, 2);
    else if (p->position.y > 0)
        SpriteTrail_SetState(p, 1);
    else
        p->frame++;
}
