#include "global.h"
#include "monsters/sword/sword_task.h"
#include "player/player.h"

extern const s16 gUnk_086149C4[];
s32 Div(s32, s32);
void Sword_UpdateLungeSpinup(struct SwordComponent *);

void Sword_InitSpinningLunge(struct SwordComponent *component)
{
    struct SwordTask *parent = component->parent;

    component->angle = Math_Atan2(parent->target->position.x - component->sprite.position.x,
                                  parent->target->position.z - component->sprite.position.z);
    component->rotationStep = 0;
    component->lungeUpdate = Sword_UpdateLungeSpinup;
    component->targetSnapshot.x = 0;
    component->targetSnapshot.y = 0;
    component->targetSnapshot.z = 0;
    component->homeOffset.x = component->target->x - component->sprite.position.x;
    component->homeOffset.y = component->target->y - component->sprite.position.y;
    component->homeOffset.z = component->target->z - component->sprite.position.z;
    component->origin.x = component->sprite.position.x;
    component->origin.y = component->sprite.position.y;
    component->origin.z = component->sprite.position.z;
    component->destination.x = component->sprite.position.x +
                               Div(800 * gUnk_086149C4[(component->angle + 64) & 255], 4096);
    component->destination.y = parent->target->position.y + 220;
    component->destination.z =
        component->sprite.position.z + Div(800 * gUnk_086149C4[component->angle], 4096);
    component->delta.x = component->destination.x - component->origin.x;
    component->delta.y = component->destination.y - component->origin.y;
    component->delta.z = component->destination.z - component->origin.z;
    component->timer = 0;
}
