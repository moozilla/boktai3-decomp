#include "global.h"
#include "monsters/sword/sword_task.h"

int abs(int);
void Sword_UpdateSpinningLunge(struct SwordComponent *);

void Sword_UpdateLungeSpinup(struct SwordComponent *component)
{
    if ((component->motion.parent->ticks & 3) == 0) {
        component->motion.rotationStep--;
        if (abs(component->motion.rotationStep) > 15)
            component->motion.rotationStep = -15;
    }
    component->sprite.attribute += component->motion.rotationStep;
    component->motion.timer--;
    if (component->motion.timer < 0) {
        component->motion.timer = 0;
        if (abs(component->motion.rotationStep) == 15)
            component->motion.lungeUpdate = Sword_UpdateSpinningLunge;
    }
}
