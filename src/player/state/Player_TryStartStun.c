#include "global.h"
#include "engine/ram.h"
#include "player/player.h"
void Player_AddControlFlags(void *, u32);
void Sound_PlaySong(u32);
// confidence=low: forced variant clears movement state before starting or refreshing stun.
s32 Player_TryStartStun(struct Player *p, s32 duration, s32 force)
{
    if (force == 1) {
        s32 resetDuration = p->positionResetValue;
        if (resetDuration > 0)
            return 0;
        Player_AddControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER);
        p->collider.flags |= 4;
        p->directionFrame = 0;
        p->contactSpecial = 0;
        p->positionResetTimer = 0;
        p->positionResetCounter = 0;
        p->positionResetState = 0;
        p->pendingDamage = 0;
        gPlayerGrabTarget = NULL;
        gPlayerGrabReleasePending = 0;
    }
    if (p->kind == PLAYER_KIND_CONTROLLED && p->state != 0x1A) {
        if (!p->positionResetTimer) {
            p->positionResetTimer = duration;
            p->positionResetRequested = 1;
            p->positionResetCounter = 1;
            Sound_PlaySong(0xE6);
            return 1;
        }
        p->positionResetRequested = 1;
    }
    return 0;
}
