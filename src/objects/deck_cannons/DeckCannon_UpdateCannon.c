#include "global.h"
#include "objects/deck_cannons/deck_cannon_battery.h"

void SceneEffect_UpdatePulsePalette(struct CallbackSlot *);
void CallbackSlot_BeginPaletteTransition(struct CallbackSlot *);
void CallbackSlot_UpdateRecoilKick(struct CallbackSlot *);
void CallbackSlot_RestorePosition(struct CallbackSlot *);
static void (*const sDeckCannonStateCallbacks[])(struct CallbackSlot *) = {
    SceneEffect_UpdatePulsePalette,
    CallbackSlot_BeginPaletteTransition,
    CallbackSlot_UpdateRecoilKick,
    CallbackSlot_RestorePosition,
};

void DeckCannon_UpdateCannon(struct CallbackSlot *cannon)
{
    Callback_InvokeActor(cannon, sDeckCannonStateCallbacks[cannon->state]);
    Collider_SetPosition(&cannon->collider, &cannon->position, 0);
}
