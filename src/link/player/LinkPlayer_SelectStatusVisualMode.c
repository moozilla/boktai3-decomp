#include "global.h"
#include "player/player.h"
// Maps the active movement modifier to a visual mode and flashes the saved mode for 64 frames after it ends

extern const u8 gLinkPlayerStatusThresholds[];
s32 LinkPlayer_GetElapsedActionTicks(struct Player *);
void LinkPlayer_EmitStatusParticles(struct Player *);

s32 LinkPlayer_SelectStatusVisualMode(struct Player *p, s32 mode)
{
    s32 result = mode;

    if (p->movementModifierActive != 0) {
        if (LinkPlayer_GetElapsedActionTicks(p) >= gLinkPlayerStatusThresholds[p->movementModifierKind - 1]) {
            LinkPlayer_EmitStatusParticles(p);
            p->savedEffectTick = p->facingChangeEffects;
        }
        if (p->movementModifierActive != 0) {
            if (p->movementModifierKind == 1)
                result = 3;
            else if (p->movementModifierKind == 2)
                result = 4;
            else if (p->movementModifierKind == 3)
                result = 5;
        }
    }
    if (result == mode) {
        if (p->visualFlashTimer != 0) {
            if (((u16)p->visualFlashTimer >> 2) & 1)
                result = p->savedVisualMode;
            p->visualFlashTimer--;
        }
    } else {
        p->savedVisualMode = result;
        p->visualFlashTimer = 0x40;
    }
    return result;
}
