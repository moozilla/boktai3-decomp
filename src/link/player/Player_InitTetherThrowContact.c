#include "global.h"
#include "player/player.h"
// Sets the throw contact origin and heading and swing timing and arms the attack collider for the tether throw
u32 Player_GetConfiguredActionPower(struct Player *);
u32 Player_CollectCallbackFlags(struct Player *);
void Player_ConsumeActionResource(struct Player *);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
void Player_InitTetherThrowContact(struct Player *p)
{
    struct PlayerStatModifierContext *q = &p->statModifierContext;
    u32 resource, flags;
    q->contactOrigin = p->body.position;
    q->contactOrigin.y += 230;
    q->contactHeading = ((p->facing + 5) & 7) << 5;
    resource = Player_GetConfiguredActionPower(p);
    flags = Player_CollectCallbackFlags(p);
    if (p->actionMode == PLAYER_MODE_DARK_TRANCE) {
        q->motionSpeed = 29;
        q->windupFrames = 7;
        q->swingFrames = 4;
        q->holdFrames = 6;
        flags |= 0x40000;
    } else {
        q->motionSpeed = 19;
        q->windupFrames = 11;
        q->swingFrames = 6;
        q->holdFrames = 9;
    }
    if (q->savedActionIndex >= 0) {
        flags |= 1 << q->savedActionIndex;
        Player_ConsumeActionResource(p);
    }
    Collider_SetAttackProperties(&q->attackCollider, resource, q->actionTimer, 4, flags,
                                 q->contactParameter);
    q->attackCollider.direction = q->contactHeading;
    q->contactTimer = 0;
}
