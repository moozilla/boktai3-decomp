#include "global.h"
#include "monsters/sword/sword_task.h"
#include "player/player.h"

extern s16 gSineTable[];
s32 Div(s32, s32);
void Sword_UpdateLungeSpinup(struct SwordComponent *);

void Sword_InitSpinningLunge(struct SwordComponent *component)
{
    struct SwordTask *parent = component->motion.parent;

    component->motion.angle =
        Math_Atan2(parent->target->body.position.x - component->sprite.position.x,
                   parent->target->body.position.z - component->sprite.position.z);
    component->motion.rotationStep = 0;
    component->motion.lungeUpdate = Sword_UpdateLungeSpinup;
    component->motion.targetSnapshot.x = 0;
    component->motion.targetSnapshot.y = 0;
    component->motion.targetSnapshot.z = 0;
    component->motion.homeOffset.x = component->motion.target->x - component->sprite.position.x;
    component->motion.homeOffset.y = component->motion.target->y - component->sprite.position.y;
    component->motion.homeOffset.z = component->motion.target->z - component->sprite.position.z;
    component->motion.origin.x = component->sprite.position.x;
    component->motion.origin.y = component->sprite.position.y;
    component->motion.origin.z = component->sprite.position.z;
    component->motion.destination.x =
        component->sprite.position.x +
        Div(800 * gSineTable[(component->motion.angle + 64) & 255], 4096);
    component->motion.destination.y = parent->target->body.position.y + 220;
    component->motion.destination.z =
        component->sprite.position.z + Div(800 * gSineTable[component->motion.angle], 4096);
    component->motion.delta.x = component->motion.destination.x - component->motion.origin.x;
    component->motion.delta.y = component->motion.destination.y - component->motion.origin.y;
    component->motion.delta.z = component->motion.destination.z - component->motion.origin.z;
    component->motion.timer = 0;
}
