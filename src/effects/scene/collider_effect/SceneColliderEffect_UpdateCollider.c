#include "global.h"
struct SceneColliderEffect {
    u8 unknown0[0x1c];
    u8 position[0x28];
    u8 collider[0x60];
};
void SceneEffect_UpdateBlink(u32, struct SceneColliderEffect *);
void Collider_SetPosition(void *, void *, u32);
s32 Collider_Refresh(void *);
void SceneColliderEffect_UpdateCollider(u32 a, struct SceneColliderEffect *effect)
{
    SceneEffect_UpdateBlink(a, effect);
    Collider_SetPosition(effect->collider, effect->position, 0);
    Collider_Refresh(effect->collider);
}
