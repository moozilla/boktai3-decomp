#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateThrustExtension(struct SwordComponent *);
void Sound_PlaySong(u32);

void Sword_UpdateThrustDelay(struct SwordComponent *component)
{
    if (--component->timer == 0) {
        component->thrustUpdate = Sword_UpdateThrustExtension;
        Sound_PlaySong(0x16a);
    }
}
