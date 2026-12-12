#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_SetTrajectoryFromCurrentPosition(struct SwordComponent *component)
{
    component->motion.destination.x = component->sprite.position.x;
    component->motion.destination.y = component->sprite.position.y;
    component->motion.destination.z = component->sprite.position.z;
    component->motion.delta.x = component->motion.destination.x - component->motion.origin.x;
    component->motion.delta.y = component->motion.destination.y - component->motion.origin.y;
    component->motion.delta.z = component->motion.destination.z - component->motion.origin.z;
}
