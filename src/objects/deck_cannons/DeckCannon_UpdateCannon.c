#include "global.h"
#include "objects/deck_cannons/deck_cannon_battery.h"

extern void (*const DeckCannon_StateCallbacks[])(struct CallbackSlot *);

void DeckCannon_UpdateCannon(struct CallbackSlot *cannon)
{
    Callback_InvokeActor(cannon, DeckCannon_StateCallbacks[cannon->state]);
    Collider_SetPosition(&cannon->collider, &cannon->position, 0);
}
