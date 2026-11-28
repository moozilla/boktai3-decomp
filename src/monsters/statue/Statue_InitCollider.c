#include "global.h"
#include "monsters/statue.h"
#include "engine/engine.h"

void Statue_ApplyHitReaction(void);
void Collider_SetBodyProperties(void *, u32, u32, u32);

void Statue_InitCollider(struct Statue *statue)
{
    struct ContactCollider *collider = &statue->collider;
    struct ContactPosition bounds, offset;

    bounds.x = 100;
    bounds.y = 120;
    bounds.z = 100;
    offset.x = 0;
    offset.y = 120;
    offset.z = 0;
    Collider_Init(collider, 0, 0x5009, 0, 0x10, &bounds, &offset);
    Collider_SetPosition(collider, &statue->sprite.position, 0);
    Collider_SetCallback(collider, Statue_ApplyHitReaction, statue);
    Collider_SetBodyProperties(collider, 0, (u16)statue->bodyReactionFlags, (u16)statue->sparkMask);
    Collider_Refresh(collider);
    collider->flags |= 4;
}
