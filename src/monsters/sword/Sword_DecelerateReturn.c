#include "global.h"
#include "monsters/sword/sword_task.h"
#include "scene/actor/scene_actor_init_actor.h"

void Sword_UpdateHorizontalWaveReturn(struct SwordComponent *);
void Sword_UpdateDepthWaveReturn(struct SwordComponent *);

// confidence=low: slows the sword component and selects its return path when it stops.
void Sword_DecelerateReturn(struct SwordComponent *component)
{
    struct SwordTask *parent = component->parent;

    component->sprite.attribute += 20;
    component->sprite.position.x += component->velocityX;
    component->sprite.position.z += component->velocityZ;
    if (!(parent->ticks & 7)) {
        if (!component->velocityX && !component->velocityZ) {
            s32 x, z;

            component->body.contactFlags = 16;
            component->attack.contactFlags = 16;
            component->destination.x = component->sprite.position.x;
            component->destination.y = component->sprite.position.y;
            component->destination.z = component->sprite.position.z;
            component->delta.x = component->destination.x - component->origin.x;
            component->delta.y = component->destination.y - component->origin.y;
            component->delta.z = component->destination.z - component->origin.z;
            component->orbitDirection = -component->orbitDirection;
            component->rotationStep = 246;
            x = component->delta.x;
            if (x < 0)
                x = -x;
            z = component->delta.z;
            if (z < 0)
                z = -z;
            if (x < z)
                component->waveUpdate = Sword_UpdateHorizontalWaveReturn;
            else
                component->waveUpdate = Sword_UpdateDepthWaveReturn;
        }
        component->velocityX = MonsterInit_Half(component->velocityX);
        component->velocityZ = MonsterInit_Half(component->velocityZ);
    }
}
