#include "global.h"
#include "engine/engine.h"
#include "player/player.h"
#include "scene/terrain/terrain_collision.h"

s32 sub_08158E68(s32 i)
{
    struct Player *player = gPlayers[i];
    struct SurfaceTrack *track = player->followTarget;
    s32 x, y;
    if (track != NULL)
        return track->cell;
    x = player->position.x >> 8;
    y = player->position.z >> 8;
    if (x < 0 || y < 0 || x >= gTerrainWidth || y >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[y] + x;
}
