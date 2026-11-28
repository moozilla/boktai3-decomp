#include "engine/word_flags.h"
#include "global.h"
#include "system/game_state/game_state.h"
#include "scene/areas/area_effect.h"
#include "engine/ram.h"
s32 AreaEffect_FindContainingEntry(struct SceneVec *);
s32 AreaEffect_TestPlayerCoverage(struct Player *player)
{
    struct GameState *s = gGameState;
    if (s->unk876 == 0)
        goto no;
    if (WordFlags_Has(2, &s->flags868))
        goto yes;
    if (gAreaEffectManager == 0)
        goto no;
    if (AreaEffect_FindContainingEntry(&player->position) >= 0)
        goto yes;
    {
        u32 v = gPlayerActionPending;
        u32 r = 0;
        if (v == 1)
            r = 1;
        if (r != 0)
            goto yes;
    }
no:
    return 0;
yes:
    return 1;
}
