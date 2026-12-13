#include "bosses/vanargand/vanargand_head_cooldown.h"
#include "system/game_state/game_state.h"

struct VanargandHeadAction {
    u8 pad0[0x3e];
    u16 phase;
    u8 pad40[3];
    u8 state;
    u16 cooldown;
};
void Collision_CalculateDamageResponse(void *, void *);
s32 Div(s32, s32);

void VanargandHead_BeginScaledCooldown(void *event, struct VanargandHeadAction *action,
                                       struct VanargandHeadActorView *actor)
{
    s16 level;
    s32 scaledLevel;
    Collision_CalculateDamageResponse(event, action);
    if (action->cooldown) {
        action->phase = 0;
        action->state = 0;
    } else {
        level = gGameState->sunLevel;
        scaledLevel = level - 3;
        scaledLevel = Div(scaledLevel * 10, 6);
        if (scaledLevel <= 2) {
            actor->duration = actor->baseDuration;
        } else if (scaledLevel <= 5) {
            actor->duration = VanargandHead_IncreaseDuration(actor->baseDuration, 2);
        } else {
            actor->duration = VanargandHead_IncreaseDuration(actor->baseDuration, 1);
        }
        action->cooldown = 30;
        actor->flashTimer = 15;
    }
}
