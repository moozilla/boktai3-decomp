#include "player/cues/player_cue_coordinates.h"
#include "scene/collision/contact_position.h"
#include "player/player.h"

/* tentative: probes tiles beside the facing and picks a diagonal direction */

s32 Player_IsTurnTerrainBlocked(struct Player *player, const struct ContactPosition *position);

s32 Player_SelectLockedTurnDirection(struct Player *player)
{
    struct ContactPosition probe;

    switch (player->lockedFacing) {
        case 0:
            probe = PlayerCue_Coordinates(player)->position;
            probe.x -= 30;
            probe.z -= 30;
            probe.x -= 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 1;
            probe.x += 100;
            probe.z -= 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 7;
            probe = PlayerCue_Coordinates(player)->position;
            probe.x -= 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 1;
            return 7;
        case 2:
            probe = PlayerCue_Coordinates(player)->position;
            probe.x += 30;
            probe.z -= 30;
            probe.x += 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 1;
            probe.x -= 100;
            probe.z -= 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 3;
            probe = PlayerCue_Coordinates(player)->position;
            probe.x += 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 1;
            return 3;
        case 4:
            probe = PlayerCue_Coordinates(player)->position;
            probe.x += 30;
            probe.z += 30;
            probe.x += 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 5;
            probe.x -= 100;
            probe.z += 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 3;
            probe = PlayerCue_Coordinates(player)->position;
            probe.x += 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 5;
            return 3;
        case 6:
            probe = PlayerCue_Coordinates(player)->position;
            probe.x -= 30;
            probe.z += 30;
            probe.x -= 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 5;
            probe.x += 100;
            probe.z += 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 7;
            probe = PlayerCue_Coordinates(player)->position;
            probe.x -= 100;
            if (Player_IsTurnTerrainBlocked(player, &probe))
                return 5;
            return 7;
    }
    return -1;
}
