#include "global.h"
#include "engine/engine.h"
#include "scene/collision/packed_contact_vector.h"
#include "objects/sun_orb/sun_orb_effect.h"

void Sprite_InitUnlinked(void *, void *, s32);
void Collider_Init(void *, u16, u32, u32, u32, void *, void *);
void Collider_SetPosition(void *, void *, u32);
void Collider_SetCallback(void *, void *, void *);
void Collider_SetBodyProperties(void *, s32, s32, s32);
s32 Collider_Refresh(void *);
void OrbitEffect_FireProjectileOnContact(struct ContactCollider *);

static inline void ClearOrbitPosition(void *destination)
{
    u32 zero = 0;

    CpuSet(&zero, destination, 0x05000002);
}

void OrbitEffect_InitSlot(struct OrbitEffectManager *manager, struct OrbitEffect *effect, s32 index)
{
    struct PackedContactVector size, offset;
    struct ContactCollider *collider;

    RisingActorConfig_Initialize(&effect->params);
    effect->frame = 0;
    ClearOrbitPosition(&effect->velocity);
    Sprite_InitUnlinked(&effect->sprite, manager->animation, 3);
    AnimData_SelectPaletteBank(effect->sprite.animation, 0x51);
    Sprite_InitUnlinked(&effect->secondarySprite, manager->animation, 0x403);
    AnimData_SelectPaletteBank(effect->secondarySprite.animation, 0x51);
    collider = &effect->collider;
    size.x = 64;
    size.y = 128;
    size.z = 64;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x4004, 0, 0x20, &size, &offset);
    Collider_SetPosition(collider, &effect->sprite.position, 0);
    Collider_SetCallback(collider, OrbitEffect_FireProjectileOnContact, effect);
    Collider_SetBodyProperties(collider, 0, 0, 0);
    Collider_Refresh(collider);
}
