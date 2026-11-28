#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
#include "engine/engine.h"
#include "scene/collision/packed_contact_vector.h"

void VanargandHead_BeginScaledCooldown(void);
void Collider_SetBodyProperties(void *, s32, s32, s32);

void VanargandHead_InitContactCollider(struct DepartureActor *actor, s32 body)
{
    struct PackedContactVector size, offset;
    void *collider = &actor->damageSource;
    size.x = 256;
    size.y = 256;
    size.z = 256;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    Collider_Init(collider, 0, 0x4001, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &actor->initialPosition, 0);
    Collider_SetCallback(collider, VanargandHead_BeginScaledCooldown, actor);
    Collider_SetBodyProperties(collider, body, 0, 0);
    Collider_Refresh(collider);
}
