#include "global.h"
#include "objects/deck_cannons/deck_cannon_battery.h"

extern void (*const gDeckCannonStateCallbacks[])(struct CallbackSlot *);

void DeckCannon_UpdateCannon(struct CallbackSlot *cannon)
{
    Callback_InvokeActor(cannon, gDeckCannonStateCallbacks[cannon->state]);
    Collider_SetPosition(&cannon->collider, &cannon->position, 0);
}
