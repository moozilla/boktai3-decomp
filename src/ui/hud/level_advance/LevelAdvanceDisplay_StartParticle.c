#include "ui/hud/level_advance_display.h"

static inline s32 LevelAdvance_Spread(const u16 *table, u32 index)
{
    s32 value = table[index];
    return value >> 3;
}

static inline u32 LevelAdvance_NextIndex(u32 *index)
{
    *index = (*index + 1) & 1023;
    return *index;
}

void LevelAdvanceDisplay_StartParticle(struct LevelAdvanceParticle *particle)
{
    const u16 *table;
    u32 *cursor;
    u32 index;
    s32 x, y, z;

    particle->sprite.flags &= ~1;
    table = gRandomTable;
    cursor = &gRandomIndex;
    index = (*cursor + 1) & 1023;
    x = (LevelAdvance_Spread(table, index) & 127) - 63;
    particle->offsetX = x;
    LevelAdvance_NextIndex(&index);
    y = (LevelAdvance_Spread(table, index) & 63) + 64;
    particle->offsetY = y;
    *cursor = LevelAdvance_NextIndex(&index);
    z = (LevelAdvance_Spread(table, index) & 127) - 63;
    particle->offsetZ = z;
    particle->sprite.position.x = gPlayers[0]->position.x + x;
    particle->sprite.position.y = gPlayers[0]->position.y + y;
    particle->sprite.position.z = gPlayers[0]->position.z + z;
    particle->velocityX = 0;
    *cursor = LevelAdvance_NextIndex(&index);
    particle->velocityY = table[index] % 8 + 12;
    particle->velocityZ = 0;
    particle->frame = 0;
    particle->active = 1;
}
