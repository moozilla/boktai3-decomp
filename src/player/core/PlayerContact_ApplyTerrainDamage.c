#include "global.h"
#include "ui/town/scene_consumable_definition.h"
#include "system/game_state/game_state_flags.h"
#include "player/cutscene/player_cue_actions.h"
#include "player/terrain_damage.h"
#include "player/equipment_flags.h"

s32 Player_BeginTerrainRecovery(struct Player *);
s32 Player_BeginTerrainFacingAction(struct Player *);
s32 Player_BeginTerrainCellRecovery(struct Player *);
s32 Inventory_HasItem(s32);
void Inventory_RemoveItem(s32);
void HealthRestoreEffect_Create(struct Player *);

/* Settle the heaviest hit this frame together with terrain and status damage. */
s32 PlayerContact_ApplyTerrainDamage(struct Player *player)
{
    s32 skipDamage;
    u32 flags = Player_TerrainFlags(player);

    if ((flags & TERRAIN_CELL_BLOCKS_MOVEMENT) && !player->tetherStatusFlags) {
        if (GameState_TestWorldFlags(0x4000)) {
            ActorSequence_Begin(player, 0x22, 0);
            return 1;
        }
        ActorSequence_Begin(player, 0x21, 0);
        return 1;
    }
    if (gGameState->playerParticleRate > 4999) {
        ActorSequence_Begin(player, 0x23, 0);
        return 1;
    }

    skipDamage = 0;
    if (player->terrainClampApplied) {
        player->pendingDamage += Player_BeginTerrainRecovery(player);
        if (Player_TestEquipmentFlag(player, EQUIPMENT_LAVA_GUARD))
            skipDamage = 1;
    } else if (player->actionPhase488)
        player->pendingDamage += Player_BeginTerrainFacingAction(player);
    else if (player->terrainRecoveryPhase)
        player->pendingDamage += Player_BeginTerrainCellRecovery(player);

    if (!player->positionResetValue) {
        Player_AccumulateTerrainDamage(player);
        /* Effect 86 trades life for an attack bonus based on remaining life. */
        if (Player_TestEquipmentFlag(player, EQUIPMENT_LIFE_POWER) &&
            ++player->lifePowerTimer >= 15) {
            ++player->pendingDamage;
            player->lifePowerTimer = 0;
        }
    }

    if (!skipDamage && player->pendingDamage && !Player_IsActiveInSceneMode(player, 3))
        Player_ApplyPendingDamage(player);
    player->pendingDamage = 0;
    player->movementRequestTarget.x = 0;
    player->movementRequestTarget.y = 0;
    player->movementRequestTarget.z = 0;

    /* Judgment revives the player automatically. */
    if (player->tetherMode != 0x18 && !player->life) {
        if (gEngineFlags & 0x1000)
            return 1;
        if (!Inventory_HasItem(CONSUMABLE_TAROT_JUDGMENT))
            return 1;
        player->contactActionTag = 0;
        if (!player->directionFrame) {
            player->facing |= 1;
            player->directionFrame = 1;
        }
        Inventory_RemoveItem(CONSUMABLE_TAROT_JUDGMENT);
        HealthRestoreEffect_Create(player);
    }
    return 0;
}
