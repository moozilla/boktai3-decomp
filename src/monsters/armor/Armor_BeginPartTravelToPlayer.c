#include "global.h"
#include "monsters/armor/armor_part_queue.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"

void Armor_UpdatePartTravelXWave(struct ArmorLaunchPart *);
void Armor_UpdatePartTravelZWave(struct ArmorLaunchPart *);
void Armor_BeginPartTravelToPlayer(struct ArmorLaunchPart *p)
{
    s32 delta;
    if (!(p->parent->tick & 3))
        p->spinStep--;
    p->rotation += p->spinStep;
    delta = p->spinStep;
    if (delta < 0)
        delta = -delta;
    if (delta > 9) {
        s32 dx, dz;
        u32 random;
        p->start.x = p->position.x;
        p->start.y = p->position.y;
        p->start.z = p->position.z;
        p->target.x = gGameState->positionX;
        p->target.y = gGameState->positionY + 220;
        p->target.z = gGameState->positionZ;
        p->delta.x = p->target.x - p->start.x;
        p->delta.y = p->target.y - p->start.y;
        p->delta.z = p->target.z - p->start.z;
        p->timer = 0;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        random = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
        p->turnDirection = (random & 1) ? -1 : 1;
        dx = p->delta.x;
        if (dx < 0)
            dx = -dx;
        dz = p->delta.z;
        if (dz < 0)
            dz = -dz;
        if (dx < dz)
            p->update = Armor_UpdatePartTravelXWave;
        else
            p->update = Armor_UpdatePartTravelZWave;
    }
}
