#include "bosses/vanargand/vanargand_head_cooldown.h"
#include "system/game_state/game_state.h"

void Collision_CalculateDamageResponse(void *, void *);
s32 Div(s32, s32);

void VanargandHead_ReceiveHit(void *event, struct ContactCollider *action,
                                       struct DepartureActor *actor)
{
    s16 level;
    s32 scaledLevel;
    Collision_CalculateDamageResponse(event, action);
    if (action->responseValue) {
        action->cost = 0;
        action->costFlags = 0;
    } else {
        level = gGameState->sunLevel;
        scaledLevel = level - 3;
        scaledLevel = Div(scaledLevel * 10, 6);
        if (scaledLevel <= 2) {
            actor->pendingDamage = actor->healthSeventh;
        } else if (scaledLevel <= 5) {
            actor->pendingDamage = VanargandHead_AddFraction(actor->healthSeventh, 2);
        } else {
            actor->pendingDamage = VanargandHead_AddFraction(actor->healthSeventh, 1);
        }
        action->responseValue = 30;
        actor->slowdownTimer = 15;
    }
}
