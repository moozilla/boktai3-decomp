#include "objects/solar_bomb.h"

void MovingEffect_AdvanceLifetime(struct SolarBomb *bomb)
{
    bomb->source.y -= 20;
    bomb->sprite.position = bomb->source;
    if (++bomb->age > 2) {
        bomb->owner->unk4EF--;
        Task_Kill(bomb);
    }
}
