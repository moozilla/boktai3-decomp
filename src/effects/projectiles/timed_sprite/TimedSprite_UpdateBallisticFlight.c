#include "effects/projectiles/timed_sprite.h"
#include "engine/engine_globals.h"
#include "player/cutscene/player_cue_sequence.h"
#include "scene/terrain/terrain_sampling.h"

static inline u8 *Properties(u32 cell)
{
    u8 *p = TerrainModifiers_FindCellOverride(cell, 1);
    if (p)
        return p + 4;
    return (u8 *)&((struct TerrainGrid *)gTerrainMap->cells)->cells[cell];
}
static inline s32 Height(u32 cell, struct ContactPosition *p)
{
    u8 *data = Properties(cell);
    u32 shape = *data >> 4;
    s32 height = (*data & 15) << 8;
    switch (shape) {
        case 1:
            height -= (u8)p->z;
            break;
        case 2:
            height -= (u8)p->x;
            break;
    }
    return height;
}
static inline void Sum(struct ContactPosition *out, struct ContactPosition *a,
                       struct ContactPosition *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

inline static s32 Cell_X(u16 inputX, struct ContactPosition *p, struct ContactPosition **saved)
{
    s32 x = (s16)inputX >> 8;
    s32 z = p->z >> 8;
    *saved = p;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

void TimedSprite_UpdateBallisticFlight(void *unused, struct TimedSprite *input)
{
    struct TimedSprite *p = input;
    struct TimedSprite *sprite = input;
    struct DisplaySequenceState *sequence;
    struct ContactPosition next;
    struct ContactPosition *position;
    s32 floor;
    s32 nextFloor;
    sprite->sprite.flags &= ~1;
    sequence = &p->sequence;
    sequence->elapsed = 0;
    if (p->blinkAge == 3)
        sequence->index = 0;
    else if (p->blinkAge == 6)
        sequence->index = 1;
    else
        sequence->index = 2;
    PlayerCue_StepSequence((struct ContactSwarmSprite *)&sprite->sprite, sequence);
    next = sprite->sprite.position;
    Sum(&next, &p->velocity, &next);
    p->velocity.y--;
    {
        struct ContactPosition *current = &sprite->sprite.position;
        u32 cell = Cell_X(sprite->sprite.position.x, current, &position);
        floor = Height(cell, position);
    }
    nextFloor = Height(Terrain_GetCellIndex(&next), &next);
    sprite->sprite.position = next;
    if (sprite->sprite.position.y < floor || sprite->sprite.position.y < nextFloor) {
        sprite->sprite.position.x -= p->velocity.x;
        sprite->sprite.position.x -= p->velocity.y;
        sprite->sprite.position.z -= p->velocity.z;
        p->velocity.x = 0;
        p->velocity.y = 0;
        p->velocity.z = 0;
        p->blinkAge = 0;
        p->state = 2;
        p->enter = 1;
    } else {
        Collider_SetPosition(&p->collider, position, 0);
        Collider_Refresh(&p->collider);
        p->blinkAge++;
    }
}
