#include "global.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/contact_position.h"
struct Hresvelgr {
    u8 unknown0[0x1B4];
    struct SceneVec colliderPosition;
    u8 unknown1BC[0x38];
    u8 collider[0x40];
    u8 unknown234[0x124];
    s16 attackPower, attackForce, attackParameter;
};
void Collider_IgnoreCallback(void);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void Hresvelgr_InitializeCollider(struct Hresvelgr *actor, u16 id)
{
    struct ContactPosition size, offset;
    void *collider = actor->collider;
    size.x = 0x40;
    size.y = 0x80;
    size.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    Collider_Init(collider, id, 0x2001, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &actor->colliderPosition, 0);
    Collider_SetCallback(collider, Collider_IgnoreCallback, actor);
    Collider_SetAttackProperties(collider, actor->attackPower, actor->attackForce, 0, 0,
                                 actor->attackParameter);
}
