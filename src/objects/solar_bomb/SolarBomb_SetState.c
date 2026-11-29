#include "objects/solar_bomb.h"

void SolarBomb_SetState(struct SolarBomb *bomb, void (*state)(struct SolarBomb *))
{
    bomb->state = state;
    bomb->age = 0;
}
