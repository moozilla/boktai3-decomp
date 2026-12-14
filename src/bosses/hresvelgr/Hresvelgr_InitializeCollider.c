#include "global.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/contact_position.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_IgnoreContact(void);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void Hresvelgr_InitializeCollider(struct HresvelgrTravelActor *actor, u16 id)
{
    struct ContactPosition size, offset;
    struct ContactCollider *collider = &actor->attackCollider;
    size.x = 0x40;
    size.y = 0x80;
    size.z = 0x40;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    Collider_Init(collider, id, 0x2001, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &actor->animation.position, 0);
    Collider_SetCallback(collider, Hresvelgr_IgnoreContact, actor);
    Collider_SetAttackProperties(collider, actor->attackPower, actor->attackKnockback, 0, 0,
                                 actor->attackInvincibility);
}
