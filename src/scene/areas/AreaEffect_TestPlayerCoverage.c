#include "engine/word_flags.h"
#include "global.h"
#include "system/game_state/game_state.h"
#include "scene/areas/area_effect.h"
#include "engine/ram.h"
s32 AreaEffect_FindContainingEntry(struct ContactPosition *);
s32 AreaEffect_TestPlayerCoverage(struct Player *player)
{
    struct GameState *state = gGameState;
    if (state->sunLevel == 0)
        return 0;
    if (!WordFlags_Has(2, &state->flags868)) {
        if (gAreaEffectManager == 0)
            return 0;
        if (AreaEffect_FindContainingEntry(&player->body.position) < 0) {
            u16 action = gPlayerActionPending;
            bool32 acting = action == 1;
            if (!acting)
                return 0;
        }
    }
    return 1;
}
