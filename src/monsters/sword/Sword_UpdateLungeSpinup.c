#include "global.h"
#include "monsters/sword/sword_task.h"

static inline s32 absolute(s32 x)
{
    if (x < 0)
        x = -x;
    return x;
}
void Sword_UpdateSpinningLunge(struct SwordComponent *);

void Sword_UpdateLungeSpinup(struct SwordComponent *component)
{
    if ((component->parent->ticks & 3) == 0) {
        component->rotationStep--;
        if (absolute(component->rotationStep) > 15)
            component->rotationStep = -15;
    }
    component->sprite.attribute += component->rotationStep;
    component->timer--;
    if (component->timer < 0) {
        component->timer = 0;
        if (absolute(component->rotationStep) == 15)
            component->lungeUpdate = Sword_UpdateSpinningLunge;
    }
}
