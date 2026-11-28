#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

// confidence=low: initializes a half's sprite, origin, collision, target registration and shadow.
void AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void VanargandCombat_InitializeCollider(struct PairedSceneHalf *, s32, s32, s32);
void VanargandCombat_InitializeBodyCollider(struct PairedSceneHalf *);
s32 VanargandCombat_BeginTimedState(struct ActorStatusOwner *, s32, s32);
s32 TargetRegistry_RegisterSceneActor(struct PairedHalfTarget *, struct ContactCollider *,
                                      s32 (*)(struct ActorStatusOwner *, s32, s32));
void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void ScaledShadow_SetGraphic(void *, u32, s32);
void ScaledShadow_Enable(void *);

void PairedSceneActor_InitializeHalf(struct PairedSceneHalf *half, void *origin, s32 mode)
{
    half->mode = mode;
    AnimData_Load(&half->graphics, 0x89CA);
    Sprite_Init(half, &half->graphics, 0);
    half->sprite.frame = 0;
    half->sprite.priority = 2;
    if (mode == 1)
        half->sprite.flags |= 4;
    half->sprite.flags |= 1;
    ZeroFill8(&half->offset);
    half->origin = origin;
    if (mode == 0)
        half->heading = 64;
    else
        half->heading = 0;
    half->scale = 1024;
    half->fieldB0 = 3;
    half->active = 1;
    VanargandCombat_InitializeCollider(half, 30, 128, 60);
    VanargandCombat_InitializeBodyCollider(half);
    half->field188 = 0;
    half->state = 0;
    half->requestedState = 0;
    MotionTrack_Reset(&half->motion);
    TargetRegistry_RegisterSceneActor(&half->target, &half->damageCollider,
                                      VanargandCombat_BeginTimedState);
    ScaledShadow_Initialize(half->shadow, &half->sprite.position, 128, 128, 128, 128, 1024, 1, 6, 0,
                            0);
    ScaledShadow_SetGraphic(half->shadow, 0x1C1B, 7);
    ScaledShadow_Enable(half->shadow);
    half->damage = 0;
    half->hitFlags = 0;
    half->specialDamage = 0;
    half->hiddenTimer = 0;
    half->flashTimer = 0;
    half->field187 = 0;
    half->shake = 0;
    half->fieldB2 = 1;
    half->maxHealth = 300;
    half->health = 0;
}
