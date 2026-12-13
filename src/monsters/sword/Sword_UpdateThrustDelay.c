#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateThrustExtension(struct SwordComponent *);
void Sound_PlaySong(u32);

void Sword_UpdateThrustDelay(struct SwordComponent *component)
{
    if (--component->motion.timer == 0) {
        component->motion.thrustUpdate = Sword_UpdateThrustExtension;
        Sound_PlaySong(0x16a);
    }
}
