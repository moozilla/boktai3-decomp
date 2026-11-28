#include "monsters/sword/sword_task.h"
#include "global.h"
#include "player/player.h"
#include "engine/engine.h"
#include "engine/ram.h"

void Sword_UpdateHorizontalWaveFlight(struct SwordComponent *);
void Sword_UpdateDepthWaveFlight(struct SwordComponent *);
void ActorPhase_BeginLunge(struct SwordComponent *component)
{
    struct SwordTask *parent = component->parent;
    s32 speed;
    s32 x;
    s32 z;
    if (!(parent->ticks & 3))
        --component->rotationStep;
    component->sprite.attribute += (u8)component->rotationStep;
    speed = component->rotationStep;
    if (speed < 0)
        speed = -speed;
    if (speed > 9) {
        u32 offset;
        u32 random;
        component->origin.x = component->sprite.position.x;
        component->origin.y = component->sprite.position.y;
        component->origin.z = component->sprite.position.z;
        component->destination.x = parent->target->position.x;
        component->destination.y = parent->target->position.y + 220;
        component->destination.z = parent->target->position.z;
        component->delta.x = component->destination.x - component->origin.x;
        component->delta.y = component->destination.y - component->origin.y;
        component->delta.z = component->destination.z - component->origin.z;
        component->timer = 0;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        offset = gRandomIndex * 2;
        random = *(const u16 *)(offset + RANDOM_TABLE_ADDR);
        random &= 1;
        component->orbitDirection = random ? -1 : 1;
        x = component->delta.x;
        if (x < 0)
            x = -x;
        z = component->delta.z;
        if (z < 0)
            z = -z;
        if (x < z)
            component->waveUpdate = Sword_UpdateHorizontalWaveFlight;
        else
            component->waveUpdate = Sword_UpdateDepthWaveFlight;
    }
}
