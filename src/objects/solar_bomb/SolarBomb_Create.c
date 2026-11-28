#include "objects/solar_bomb.h"

s32 SolarBomb_Init(struct SolarBomb *, struct Player *, struct ContactPosition *, s32);

struct SolarBomb *SolarBomb_Create(struct Player *owner, struct ContactPosition *position,
                                   s32 primed)
{
    struct SolarBomb *bomb = Task_Create(8, sizeof(*bomb));
    if (bomb != 0) {
        Task_SetCallbacks(bomb, (void (*)(void *))SolarBomb_OnTaskUpdate,
                          (void (*)(void *))SolarBomb_OnTaskDestroy);
        if (SolarBomb_Init(bomb, owner, position, primed) < 0) {
            Task_Kill(bomb);
            return 0;
        }
    }
    return bomb;
}
