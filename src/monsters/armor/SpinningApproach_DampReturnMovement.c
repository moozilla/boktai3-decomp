#include "monsters/armor/spinning_approach.h"
#include "scene/actor/scene_actor_init_actor.h"
s32 Mod(s32, s32);
void SpinningApproach_UpdateOwnerRelativeSegment(struct ArmorLaunchPart *);
void SpinningApproach_DampReturnMovement(struct ArmorLaunchPart *p)
{
    struct ArmorLaunchGroup *owner = p->parent;
    p->rotation += 20;
    p->position.x += p->velocityX;
    p->position.z += p->velocityZ;
    if (Mod(++p->returnTicks, 5) == 0) {
        if (p->velocityX == 0 && p->velocityZ == 0) {
            p->bodyCollider.contactFlags = 16;
            p->attackContactFlags = 16;
            p->timer = 0;
            p->scratch.x = owner->position.x - p->offset.x - p->start.x;
            p->scratch.y = owner->position.y - p->offset.y - p->start.y;
            p->scratch.z = owner->position.z - p->offset.z - p->start.z;
            p->target.x = p->start.x + p->scratch.x;
            p->target.y = p->start.y + p->scratch.y;
            p->target.z = p->start.z + p->scratch.z;
            p->start.x = p->position.x;
            p->start.y = p->position.y;
            p->start.z = p->position.z;
            p->delta.x = p->target.x - p->start.x;
            p->delta.y = p->target.y - p->start.y;
            p->delta.z = p->target.z - p->start.z;
            p->scratch.x = owner->position.x;
            p->scratch.y = owner->position.y;
            p->scratch.z = owner->position.z;
            p->turnDirection = -p->turnDirection;
            p->spinStep = -15;
            p->update = SpinningApproach_UpdateOwnerRelativeSegment;
        }
        p->velocityX = MonsterInit_Half(p->velocityX);
        p->velocityZ = MonsterInit_Half(p->velocityZ);
    }
}
