#include "monsters/sword/sword_task.h"
#include "global.h"
#include "scene/actor/scene_actor_init_actor.h"
void Sword_UpdateThrustRetraction(struct SwordComponent *);
void ActorPhase_DampMovement(struct SwordComponent *p)
{
    struct SwordTask *parent = p->motion.parent;
    p->sprite.attribute += 20;
    p->sprite.position.x += p->motion.velocityX;
    p->sprite.position.z += p->motion.velocityZ;
    if (!(parent->ticks & 7)) {
        if (p->motion.velocityX == 0 && p->motion.velocityZ == 0) {
            p->body.contactFlags = 16;
            p->attack.contactFlags = 16;
            p->motion.destination.x = p->sprite.position.x;
            p->motion.destination.y = p->sprite.position.y;
            p->motion.destination.z = p->sprite.position.z;
            p->motion.delta.x = p->motion.destination.x - p->motion.origin.x;
            p->motion.delta.y = p->motion.destination.y - p->motion.origin.y;
            p->motion.delta.z = p->motion.destination.z - p->motion.origin.z;
            p->motion.thrustUpdate = Sword_UpdateThrustRetraction;
        }
        p->motion.velocityX = MonsterInit_Half(p->motion.velocityX);
        p->motion.velocityZ = MonsterInit_Half(p->motion.velocityZ);
    }
}
