#include "global.h"
#include "monsters/armor/spinning_approach_chain.h"
#include "scene/actor/scene_actor_init_actor.h"

void Armor_UpdatePartRetraction(struct ArmorLaunchPart *);

void Armor_DampPartMovement(struct ArmorLaunchPart *p)
{
    struct ArmorLaunchGroup *parent = p->parent;
    p->rotation += 20;
    p->position.x += p->velocityX;
    p->position.z += p->velocityZ;
    if (!(parent->tick & 7)) {
        if (p->velocityX == 0 && p->velocityZ == 0) {
            p->bodyCollider.contactFlags = 16;
            p->attackContactFlags = 16;
            p->target.x = p->position.x;
            p->target.y = p->position.y;
            p->target.z = p->position.z;
            p->delta.x = p->target.x - p->start.x;
            p->delta.y = p->target.y - p->start.y;
            p->delta.z = p->target.z - p->start.z;
            p->update = Armor_UpdatePartRetraction;
        }
        p->velocityX = MonsterInit_Half(p->velocityX);
        p->velocityZ = MonsterInit_Half(p->velocityZ);
    }
}
