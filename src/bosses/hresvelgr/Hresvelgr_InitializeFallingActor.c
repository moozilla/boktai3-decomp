#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

void Hresvelgr_InitializeMotionCollider(struct HresvelgrFallingActor *);
void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void ScaledShadow_SetGraphic(void *, s32, s32);

s32 Hresvelgr_InitializeFallingActor(struct HresvelgrFallingActor *actor,
                                     struct ContactPosition *position,
                                     struct ContactPosition *velocity, u32 flip)
{
    struct FragmentEffectSprite *sprite;

    if (!AnimData_Load(actor->animationData, 0x3070))
        return -1;
    sprite = &actor->sprite;
    Sprite_Init(sprite, actor->animationData, 0);
    {
        u32 frame = 5;
        sprite->frame = frame;
    }
    AnimData_SelectPaletteBank(actor->animationData, 0x2f2);
    if (flip)
        actor->sprite.flags |= 4;
    actor->origin = *position;
    actor->sprite.position = *position;
    actor->sprite.priority = 2;
    actor->sprite.flags |= 1;
    actor->velocity = *velocity;
    Hresvelgr_InitializeMotionCollider(actor);
    ScaledShadow_Initialize(&actor->shadow, &actor->sprite.position, 64, 64, 64, 64, 0x1900, 1, 6,
                            1, 0);
    ScaledShadow_SetGraphic(&actor->shadow, 0x1c1b, 7);
    actor->state = 0;
    actor->stateFrame = 0;
#ifdef UBFIX
    // falls off the end with r0 left over from its last statement; the creator only tests
    // < 0, and this initializer has no failure path here
    return 0;
#endif
}
