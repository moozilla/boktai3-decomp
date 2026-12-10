#include "bosses/vanargand/sprite_trail.h"
#include "effects/screen/background_controller.h"
// confidence=low: SpriteTrail_CreateMotionEffect without the velocity: the end point goes to the
// slot that function uses for velocity (0x54), and the trail sprites start at the start point.
struct Camera {
    u8 pad0[0x44];
    s32 x;
};
void Vector3_CopyComponents(struct TrailVector *, struct TrailVector *);
s32 Sprite_LinkToList(void *, u32);
void AnimData_SelectPaletteBank(void *, int);
static inline void SpriteTrail_Project(struct ContactPosition *out, struct TrailVector *position)
{
    s32 y;
    out->x = (position->x >> 12) - gSceneCamera->x;
    y = position->y;
    out->y = ((position->z + y) >> 12) + 96;
    out->z = position->z >> 12;
}

s32 SpriteTrail_CreateFixedEffect(struct SpriteTrailPool *pool, struct TrailVector *start,
                                  struct TrailVector *end, u32 style, s32 argA, s32 argB)
{
    s32 index, i;
    struct SpriteTrail *p = MotionEffectPool_FindFreeEntry(pool, &index);
    struct DisplaySequenceSprite *head, *tail;
    if (!p)
        return -1;
    p->state = 0;
    p->entered = 1;
    p->frame = 0;
    Vector3_CopyComponents(&p->position, start);
    Vector3_CopyComponents(&p->velocity, end);
    p->style = style;
    p->collisionArg0 = argA;
    p->collisionArg1 = argB;
    p->historyIndex = 0;
    head = p->head;
    tail = p->tail;
    for (i = 0; i < 4; i++, head++) {
        Vector3_CopyComponents(&p->history[i], &p->position);
        SpriteTrail_Project(&head->position, &p->position);
        head->flags &= ~1;
        Sprite_LinkToList(head, 0);
    }
    for (i = 0; i < 3; i++, tail++) {
        SpriteTrail_Project(&tail->position, &p->position);
        tail->flags &= ~1;
        Sprite_LinkToList(tail, 0);
    }
    AnimData_SelectPaletteBank(&p->graphics, 485);
    SpriteTrail_InitPassiveCollider(p);
    SpriteTrail_InitCollider(p);
    pool->activeMask |= 1 << index;
    return 0;
}
