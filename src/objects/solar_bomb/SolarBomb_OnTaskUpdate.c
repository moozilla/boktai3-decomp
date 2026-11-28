#include "objects/solar_bomb.h"

u32 SolarBomb_OnTaskUpdate(struct SolarBomb *bomb)
{
    Callback_InvokeActor(bomb, bomb->state);
    return 0;
}
