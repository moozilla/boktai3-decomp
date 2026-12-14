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

/* Settles the frame: falls into blocking terrain (states 0x21/0x22), the heaviest hit, terrain
 * and life-power damage. Returns 1 when the player is defeated; at 0 life the Judgment tarot
 * is used up instead and life is restored (measured in ShinBok2). */
s32 Player_ApplyFrameDamage(struct Player *player)
{
    s32 skipDamage;
    u32 flags = Player_TerrainFlags(player);

    if ((flags & TERRAIN_CELL_BLOCKS_MOVEMENT) && !player->tetherStatusFlags) {
        if (GameState_TestWorldFlags(0x4000)) {
            Player_EnterState(player, 0x22, 0);
            return 1;
        }
        Player_EnterState(player, 0x21, 0);
        return 1;
    }
    if (gGameState->playerParticleRate > 4999) {
        Player_EnterState(player, 0x23, 0);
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
    if (player->state != 0x18 && !player->life) {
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
