#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_SetTrajectoryFromCurrentPosition(struct SwordComponent *component)
{
    component->destination.x = component->sprite.position.x;
    component->destination.y = component->sprite.position.y;
    component->destination.z = component->sprite.position.z;
    component->delta.x = component->destination.x - component->origin.x;
    component->delta.y = component->destination.y - component->origin.y;
    component->delta.z = component->destination.z - component->origin.z;
}
