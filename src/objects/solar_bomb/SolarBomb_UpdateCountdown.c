#include "scene/terrain/terrain_cell_probe.h"
#include "objects/solar_bomb.h"
#include "link/session/link_session_state.h"
#include "scene/motion/scene_actor_terrain.h"
// Countdown state: settles on terrain and blinks faster as the timer drops then spawns five explosions and kills the task

s32 Div(s32, s32);
struct ExplosionEffect *ExplosionEffect_CreateConfigured(struct ContactPosition *, u32, s32, s32,
                                                         s32, s32, s32, u32);
void SceneStimulus_AddTagged(s32, s32, s32, s32, s32, u32);

static inline u8 LinkLevel(s32 player)
{
    if (!gLinkSession || player < 0)
        return 0;
    return gLinkSession->playerValues[player];
}

void SolarBomb_UpdateCountdown(struct SolarBomb *bomb)
{
    s32 level;
    u16 cellFlags;
    if (gEngineFlags & 0x800)
        level = LinkLevel(bomb->owner->slot);
    else
        level = gGameState->sunLevel;
    if (bomb->timer) {
        if (bomb->primed)
            bomb->timer--;
        else {
            if (level > 0)
                bomb->timer--;
            if (bomb->linger)
                bomb->linger--;
        }
    }
    cellFlags = cellProps(SceneActorTerrain_GetCellIndex(&bomb->source))->flags;
    if (cellFlags & TERRAIN_CELL_BLOCKS_MOVEMENT) {
        SolarBomb_SetState(bomb, MovingEffect_AdvanceLifetime);
    } else {
        struct ContactPosition *source = &bomb->source;
        s32 height = SceneActorTerrain_GetHeight(SceneActorTerrain_GetCellIndex(source), source);
        if (height > bomb->source.y)
            bomb->timer = 0;
        else if (height < bomb->source.y) {
            if ((bomb->source.y -= 30) < height)
                bomb->source.y = height;
            bomb->sprite.position = bomb->source;
        }
    }
    if (bomb->timer < bomb->threshold)
        bomb->sprite.frame = (bomb->age & 3) + 0x14;
    else if (bomb->timer < bomb->threshold * 2)
        bomb->sprite.frame = (bomb->age & 3) + 0x10;
    else
        bomb->sprite.frame = (bomb->age & 3) + 0xC;
    bomb->age++;
    if (bomb->timer == 0) {
        s32 damage;
        s32 i;
        if (bomb->primed)
            damage = 0x7D;
        else if (gEngineFlags & 0x800)
            damage = bomb->owner->derivedStats[1] * 3 + level * 10;
        else
            damage = Div(bomb->owner->derivedStats[1], 10) * level;
        for (i = 0; i < 5; i++) {
            struct ContactPosition position = bomb->source;
            position.y += 0x80;
            position.x += 0x40;
            position.z += 0x40;
            switch (i) {
                case 1:
                    position.x += 0x60;
                    break;
                case 2:
                    position.z += 0x60;
                    break;
                case 3:
                    position.z -= 0x60;
                    break;
                case 4:
                    position.x -= 0x60;
                    break;
            }
            ExplosionEffect_CreateConfigured(&position, 0, damage, 0x32, SOLAR_BOMB_BLAST_FLAGS,
                                             0x1E, 0, i * 4);
        }
        SceneStimulus_AddTagged(bomb->source.x, bomb->source.z, 0x400, 0, 1, 0xB546);
        bomb->owner->unk4EF--;
        Task_Kill(bomb);
    } else if (bomb->linger == 0) {
        bomb->owner->unk4EF--;
        Task_Kill(bomb);
    }
}
