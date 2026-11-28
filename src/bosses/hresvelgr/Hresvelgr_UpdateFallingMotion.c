#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"
#include "scene/terrain/terrain_sampling.h"

static inline void SetState(struct HresvelgrFallingActor *actor, u32 state)
{
    actor->state = state;
    actor->stateFrame = 0;
}

void Hresvelgr_UpdateFallingMotion(struct HresvelgrFallingActor *actor)
{
    struct FragmentEffectSprite *sprite = &actor->sprite;
    struct ContactPosition *position, *velocity;
    s32 height;

    if (!actor->stateFrame) {
        ContactCollider_SetFlags(&actor->collider, 4);
        actor->sprite.flags &= ~1;
        ZeroFill8(&actor->offset);
        actor->stateFrame++;
    }
    position = &actor->sprite.position;
    velocity = &actor->velocity;
    position->x += velocity->x;
    position->y += velocity->y;
    position->z += velocity->z;
    actor->velocity.y--;
    height = Terrain_SampleHeight(&actor->sprite.position);
    if (sprite->position.y <= height) {
        sprite->position.y = height;
        SetState(actor, 2);
    }
}
