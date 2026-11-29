#include "objects/solar_stand/resource_station.h"
void Sprite_Remove(void *);
void Anim_Remove(void *);
void Collider_Remove(void *);
u32 ResourceStation_Destroy(struct ResourceStation *station)
{
    s32 i;
    Sprite_Remove(&station->sprite);
    for (i = 0; i < 4; i++)
        Anim_Remove(&station->digits[i]);
    Collider_Remove(station->collider);
    return 0;
}
