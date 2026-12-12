#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state_flags.h"
#include "player/player.h"
#include "player/cues/player_cue.h"
#include "link/session/link_session_state.h"
#include "scene/collision/scene_actor_damage_visibility.h"
#include "player/terrain_damage.h"

void Player_SetTetherMode(struct Player *, s32, s32);
s32 LinkPlayer_BeginTerrainRecovery(struct Player *);
void SceneHud_SetTimedState(u32, s32, s32, u32, u32, s32);

s32 Player_ApplyTerrainDamage(struct Player *player)
{
    u32 flags = Player_TerrainFlags(player);
    u32 flashLife;

    if ((flags & TERRAIN_CELL_BLOCKS_MOVEMENT) && !player->tetherStatusFlags) {
        if (GameState_TestWorldFlags(0x4000))
            Player_SetTetherMode(player, 0x22, 0);
        else
            Player_SetTetherMode(player, 0x21, 0);
        player->pendingDamage = 0;
    } else {
        flashLife = 0;
        if (player->pendingDamage) {
            s32 bit = SceneActorDamage_LocalPlayer();
            if (((s16)player->lastContactFlags >> bit) & 1)
                flashLife = 1;
        }

        if (player->terrainClampApplied)
            player->pendingDamage += LinkPlayer_BeginTerrainRecovery(player);
        if (!player->positionResetValue)
            Player_AccumulateTerrainDamage(player);
        if (player->pendingDamage && !Player_IsActiveInSceneMode(player, 3))
            Player_ApplyPendingDamage(player);
        player->pendingDamage = 0;

        if (flashLife)
            SceneHud_SetTimedState(PlayerCue_Messages(player)->receiverIdentifier, player->life,
                                   player->maxLife, 10, 0, -1);
        if (player->life)
            return 0;
    }
    return 1;
}
