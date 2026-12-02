#include "player/cues/player_cue_coordinates.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "global.h"
#include "scene/areas/area_effect_link.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/terrain/terrain_collision.h"
#include "player/player_slot_status.h"
s32 SceneActorTarget_FindNearestEligiblePlayer(const struct ContactPosition *position)
{
    struct ContactPosition delta;
    s32 bestDistance = 0x7FFFFFFF;
    s32 best = -1;
    struct AreaEffectLinkState *session = gLinkSession;
    s32 count = -1;
    s32 i;
    if (session)
        count = session->participantCount;
    for (i = 0; i < count; i++) {
        struct Player *player = gPlayers[i];
        if (player && !PlayerSlot_ReadStatus(i, 8) &&
            !Player_ReadStatusBits(&player->statusFlags, 0x20000)) {
            s32 cell = SceneActorTerrain_GetCellIndex(&PlayerCue_Coordinates(player)->position);
            u16 flags = cellProps(cell)->flags;
            if (!(flags & 0x43)) {
                s32 distance;
                SceneActorTerrain_Subtract(&delta, &PlayerCue_Coordinates(gPlayers[i])->position, position);
                distance = delta.x * delta.x + delta.z * delta.z;
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = i;
                }
            }
        }
    }
    if (best < 0)
        return -1;
    return best;
}
