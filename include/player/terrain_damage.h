#ifndef GUARD_PLAYER_TERRAIN_DAMAGE_H
#define GUARD_PLAYER_TERRAIN_DAMAGE_H

#include "player/player_status_flags.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "ui/hud/damage_number_display.h"

s32 Div(s32, s32);

static inline u32 Player_TerrainFlags(const struct Player *player)
{
    s32 x = player->position.x >> 8;
    s32 z = player->position.z >> 8;
    s32 cell;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    return cellProps(cell)->flags;
}

/* A stronger movement modifier shortens the wait between hits. */
static inline void Player_AccumulateTerrainDamage(struct Player *player)
{
    if (player->movementModifierKind == 1 && player->movementModifierActive) {
        Player_AddStatusFlags(player, 0x200);
        if (++player->terrainDamageTimer >= Div(60, player->movementModifierActive)) {
            player->pendingDamage += 10;
            player->terrainDamageTimer = 0;
        }
    }
}

static inline void Player_ApplyPendingDamage(struct Player *player)
{
    DamageNumberDisplay_Show((struct DamageNumberSource *)&player->collider, player->pendingDamage,
                             0, (const struct ContactPosition *)&player->position,
                             (const struct ContactPosition *)&player->movementRequestTarget, 0);
    if (player->life < player->pendingDamage)
        player->life = 0;
    else
        player->life -= player->pendingDamage;
}

#endif
