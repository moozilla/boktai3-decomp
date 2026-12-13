#include "global.h"
#include "monsters/sword/sword_task.h"
#include "scene/actor/scene_actor_init_actor.h"

void Sword_UpdateHorizontalWaveReturn(struct SwordComponent *);
void Sword_UpdateDepthWaveReturn(struct SwordComponent *);
int abs(int);

// confidence=low: slows the sword component and selects its return path when it stops.
void Sword_DecelerateReturn(struct SwordComponent *component)
{
    struct SwordTask *parent = component->motion.parent;

    component->sprite.attribute += 20;
    component->sprite.position.x += component->motion.velocityX;
    component->sprite.position.z += component->motion.velocityZ;
    if (!(parent->ticks & 7)) {
        if (!component->motion.velocityX && !component->motion.velocityZ) {
            component->body.contactFlags = 16;
            component->attack.contactFlags = 16;
            component->motion.destination.x = component->sprite.position.x;
            component->motion.destination.y = component->sprite.position.y;
            component->motion.destination.z = component->sprite.position.z;
            component->motion.delta.x =
                component->motion.destination.x - component->motion.origin.x;
            component->motion.delta.y =
                component->motion.destination.y - component->motion.origin.y;
            component->motion.delta.z =
                component->motion.destination.z - component->motion.origin.z;
            component->motion.orbitDirection = -component->motion.orbitDirection;
            component->motion.rotationStep = 246;
            if (abs(component->motion.delta.x) < abs(component->motion.delta.z))
                component->motion.waveUpdate = Sword_UpdateHorizontalWaveReturn;
            else
                component->motion.waveUpdate = Sword_UpdateDepthWaveReturn;
        }
        component->motion.velocityX = MonsterInit_Half(component->motion.velocityX);
        component->motion.velocityZ = MonsterInit_Half(component->motion.velocityZ);
    }
}
