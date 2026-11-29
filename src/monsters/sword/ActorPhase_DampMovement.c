#include "monsters/sword/sword_task.h"
#include "global.h"
#include "scene/actor/scene_actor_init_actor.h"
void Sword_UpdateThrustRetraction(struct SwordComponent *);
void ActorPhase_DampMovement(struct SwordComponent *p)
{
    struct SwordTask *parent = p->parent;
    p->sprite.attribute += 20;
    p->sprite.position.x += p->velocityX;
    p->sprite.position.z += p->velocityZ;
    if (!(parent->ticks & 7)) {
        if (p->velocityX == 0 && p->velocityZ == 0) {
            p->body.contactFlags = 16;
            p->attack.contactFlags = 16;
            p->destination.x = p->sprite.position.x;
            p->destination.y = p->sprite.position.y;
            p->destination.z = p->sprite.position.z;
            p->delta.x = p->destination.x - p->origin.x;
            p->delta.y = p->destination.y - p->origin.y;
            p->delta.z = p->destination.z - p->origin.z;
            p->thrustUpdate = Sword_UpdateThrustRetraction;
        }
        p->velocityX = MonsterInit_Half(p->velocityX);
        p->velocityZ = MonsterInit_Half(p->velocityZ);
    }
}
