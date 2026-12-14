#include "scene/areas/area_effect.h"
#include "engine/input.h"
#include "engine/word_flags.h"
void Player_AddEnergy(struct Player *, s32);
void AreaEffect_AccumulatePlayerResource(struct AreaEffectManager *manager, s32 mode)
{
    if (gEngineFlags & 0x100) {
        manager->idleFrame = 0;
    } else if (gPadState[0].held) {
        manager->idleFrame = 0;
    } else if (manager->idleFrame <= 899) {
        manager->idleFrame++;
    }
    if (((gEngineFlags & 0x300) == 0x200) || Flags_MaskedWord(4, gPlayerSlotStatus))
        return;
    if (manager->player->actionMode == PLAYER_MODE_SABATA) {
        if (mode == 2) {
            manager->resourceFraction += 40;
        } else if (mode == 0 && manager->idleFrame <= 899) {
            manager->resourceFraction += 5;
        }
    } else if (mode == 2) {
        s32 gain = gGameState->sunLevel << 3;
        manager->resourceFraction += gain;
    } else if (mode == 1 && manager->idleFrame <= 899) {
        s32 gain = gGameState->sunLevel;
        manager->resourceFraction += gain;
    }
    if (manager->player->actionMode == PLAYER_MODE_SOL_TRANCE)
        manager->resourceFraction <<= 2;
    {
        s32 amount = 0;
        while (manager->resourceFraction >= 120) {
            manager->resourceFraction -= 120;
            amount++;
        }
        if (amount > 0)
            Player_AddEnergy(manager->player, amount);
    }
}
