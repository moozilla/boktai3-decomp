#include "global.h"
#include "scene/areas/area_effect.h"
#include "system/game_state/game_state.h"
void AreaEffect_KeepLinkVisibility(struct AreaEffectManager *);
void AreaEffect_UpdateLinkVisibility(struct AreaEffectManager *);
void AreaEffect_UpdateLinkPlayerResources(struct AreaEffectManager *);

s32 AreaEffect_TickLink(struct AreaEffectManager *manager)
{
    if (gGameState->flags868 & 2)
        AreaEffect_KeepLinkVisibility(manager);
    else
        AreaEffect_UpdateLinkVisibility(manager);
    AreaEffect_UpdateLinkPlayerResources(manager);
    return 0;
}
