#include "objects/solar_bomb.h"

s32 Div(s32, s32);
void Sound_PlaySong(u32);

s32 SolarBomb_Init(struct SolarBomb *bomb, struct Player *owner, struct ContactPosition *position,
                   u16 primed)
{
    bomb->source = *position;
    bomb->owner = owner;
    bomb->primed = primed;
    SolarBomb_InitSprite(bomb);
    SolarBomb_InitParticles(bomb);
    bomb->owner->unk4EF++;
    if (bomb->primed)
        bomb->timer = 120;
    else if (gEngineFlags & 2048)
        bomb->timer = 90;
    else
        bomb->timer = 180;
    bomb->threshold = Div(bomb->timer, 3);
    bomb->linger = 900;
    Sound_PlaySong(921);
    SolarBomb_SetState(bomb, SolarBomb_UpdateGather);
    return 0;
}
