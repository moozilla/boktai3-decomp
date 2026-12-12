#include "global.h"
#include "monsters/sword/sword_task.h"
#include "scene/actor/scene_actor_init_actor.h"

s32 Mod(s32, s32);
void TargetMotion_AdvanceFollowSegment(struct SwordComponent *);
void Sword_DampTargetReturn(struct SwordComponent *p)
{
    p->sprite.attribute += 20;
    p->sprite.position.x += p->motion.velocityX;
    p->sprite.position.z += p->motion.velocityZ;
    if (Mod(++p->motion.field126, 5) == 0) {
        if (p->motion.velocityX == 0 && p->motion.velocityZ == 0) {
            p->body.contactFlags = 16;
            p->attack.contactFlags = 16;
            p->motion.timer = 0;
            p->motion.targetSnapshot.x =
                p->motion.target->x - p->motion.homeOffset.x - p->motion.origin.x;
            p->motion.targetSnapshot.y =
                p->motion.target->y - p->motion.homeOffset.y - p->motion.origin.y;
            p->motion.targetSnapshot.z =
                p->motion.target->z - p->motion.homeOffset.z - p->motion.origin.z;
            p->motion.destination.x = p->motion.origin.x + p->motion.targetSnapshot.x;
            p->motion.destination.y = p->motion.origin.y + p->motion.targetSnapshot.y;
            p->motion.destination.z = p->motion.origin.z + p->motion.targetSnapshot.z;
            p->motion.origin.x = p->sprite.position.x;
            p->motion.origin.y = p->sprite.position.y;
            p->motion.origin.z = p->sprite.position.z;
            p->motion.delta.x = p->motion.destination.x - p->motion.origin.x;
            p->motion.delta.y = p->motion.destination.y - p->motion.origin.y;
            p->motion.delta.z = p->motion.destination.z - p->motion.origin.z;
            p->motion.targetSnapshot.x = p->motion.target->x;
            p->motion.targetSnapshot.y = p->motion.target->y;
            p->motion.targetSnapshot.z = p->motion.target->z;
            p->motion.orbitDirection = -p->motion.orbitDirection;
            p->motion.rotationStep = -15;
            p->motion.lungeUpdate = TargetMotion_AdvanceFollowSegment;
        }
        p->motion.velocityX = MonsterInit_Half(p->motion.velocityX);
        p->motion.velocityZ = MonsterInit_Half(p->motion.velocityZ);
    }
}
