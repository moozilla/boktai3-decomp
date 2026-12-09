#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "player/player_slot_status.h"

extern void (*const gHresvelgrActiveModeHandlers[])(struct HresvelgrTravelActor *);

s32 Hresvelgr_TryStartReaction(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateActiveMode(struct HresvelgrTravelActor *actor)
{
    if (!PlayerSlot_ReadStatus(0, 4)) {
        if (Hresvelgr_TryStartReaction(actor) == 0) {
            gHresvelgrActiveModeHandlers[actor->actionIndex](actor);
        }
    }
}
