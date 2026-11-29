#include "monsters/sword/sword_orbit.h"
#include "monsters/armor/spinning_approach_chain.h"
#include "system/game_state/game_state.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
extern const s16 gUnk_086149C4[];
u32 Math_Atan2(s32, s32);
s32 Div(s32, s32);
void Armor_AcceleratePartTurn(struct Motion0818Object *);
void Armor_InitPartLunge(struct Motion0818Object *p)
{
    s32 choice;
    p->angle = Math_Atan2(gGameState->positionX - p->x, gGameState->positionZ - p->z);
    p->targetRotation = 0xA0 - p->angle;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    choice = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
    choice &= 1;
    p->turnDirection = Sword_OrbitDirection(choice);
    p->done = 1;
    p->startX = p->x;
    p->startY = p->y;
    p->startZ = p->z;
    p->endX = p->x + Div(800 * gUnk_086149C4[(p->angle + 64) & 255], 4096);
    p->endY = gGameState->positionY + 220;
    p->endZ = p->z + Div(800 * gUnk_086149C4[p->angle], 4096);
    p->dx = p->endX - p->startX;
    p->dy = p->endY - p->startY;
    p->dz = p->endZ - p->startZ;
    p->callback = Armor_AcceleratePartTurn;
}
