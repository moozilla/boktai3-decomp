#include "monsters/sword/sword_orbit.h"
#include "monsters/armor/spinning_approach_chain.h"
#include "system/game_state/game_state.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
extern s16 gSineTable[];
u32 Math_Atan2(s32, s32);
s32 Div(s32, s32);
void Armor_AcceleratePartTurn(struct ArmorLaunchPart *);
void Armor_InitPartLunge(struct ArmorLaunchPart *p)
{
    s32 choice;
    p->direction =
        Math_Atan2(gGameState->positionX - p->position.x, gGameState->positionZ - p->position.z);
    p->targetRotation = 0xA0 - p->direction;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    choice = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
    choice &= 1;
    p->turnDirection = Sword_OrbitDirection(choice);
    p->done = 1;
    p->start.x = p->position.x;
    p->start.y = p->position.y;
    p->start.z = p->position.z;
    p->target.x = p->position.x + Div(800 * gSineTable[(p->direction + 64) & 255], 4096);
    p->target.y = gGameState->positionY + 220;
    p->target.z = p->position.z + Div(800 * gSineTable[p->direction], 4096);
    p->delta.x = p->target.x - p->start.x;
    p->delta.y = p->target.y - p->start.y;
    p->delta.z = p->target.z - p->start.z;
    p->update = Armor_AcceleratePartTurn;
}
