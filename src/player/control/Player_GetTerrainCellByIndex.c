#include "global.h"
#include "engine/engine.h"
#include "player/player.h"
#include "scene/terrain/terrain_collision.h"
// returns the follow-track cell or the terrain map cell under gPlayers[i] (0 when out of bounds)

s32 Player_GetTerrainCellByIndex(s32 i)
{
    struct Player *player = gPlayers[i];
    struct SurfaceTrack *track = player->body.movementProbe;
    s32 x, y;
    if (track != NULL)
        return track->cell;
    x = player->body.position.x >> 8;
    y = player->body.position.z >> 8;
    if (x < 0 || y < 0 || x >= gTerrainWidth || y >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[y] + x;
}
