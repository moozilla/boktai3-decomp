#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"
#include "player/player.h"
#include "scene/areas/area_effect.h"
s32 AreaEffect_TestParticleMode(struct AreaEffectManager *);
void AreaEffect_UpdateActionParticles(struct AreaEffectManager *);
void AreaEffect_HideSprites(struct AreaEffectManager *);
void AreaEffect_UpdateResourceFromPlayerFlags(struct AreaEffectManager *);
void AreaEffect_ShowEnabledSprites(struct AreaEffectManager *);
s32 AreaEffect_Tick(struct AreaEffectManager *manager)
{
    if (manager->override != 0)
        manager->override = 0;
    manager->player = gPlayers[0];
    if (manager->player != 0) {
        if (gGameState->sunIntensity == 0) {
            if (AreaEffect_TestParticleMode(manager) != 0)
                AreaEffect_UpdateActionParticles(manager);
            else
                AreaEffect_HideSprites(manager);
        } else {
            if (gGameState->flags868 & 2)
                AreaEffect_UpdateResourceFromPlayerFlags(manager);
            else
                AreaEffect_ShowEnabledSprites(manager);
        }
        {
            u16 action = gPlayerActionPending;
            bool32 acting = action == 1;
            if (acting && gPlayerEffectPendingCount != 0)
                manager->override = 1;
        }
    }
    return 0;
}
