#include "global.h"
#include "player/player.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
// confidence=low: varying height offset suggests hovering during interaction.
void Player_ClampInteractionVelocity(struct Player *);
void Obj_StepPosition(void *);
void Actor_EmitTowardNearbyActors(void *);
u32 Player_GetControlFlags(struct Player *, u16);
void Collider_SetPosition(void *, void *, u32);
void ActorShadow_Disable(void *);
void ActorShadow_Enable(void *);
s32 Mod(s32, s32);
static inline s32 randomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(const u16 *)(offset + RANDOM_TABLE_ADDR);
}
static inline s32 hoverTarget(void)
{
    return Mod(randomValue() >> 3, 100) - 116;
}
void Player_UpdateInteractionHoverDisplay(struct Player *p)
{
    Player_ClampInteractionVelocity(p);
    Obj_StepPosition(&p->body);
    Actor_EmitTowardNearbyActors(&p->body);
    if (p->tetherMode <= 1) {
        if (!p->colliderHeightRetargetTimer) {
            p->colliderHeightTarget = hoverTarget();
            p->colliderHeightRetargetTimer = 16;
        } else
            --p->colliderHeightRetargetTimer;
        if (p->colliderHeightOffset <= p->colliderHeightTarget - 4)
            p->colliderHeightOffset += 4;
        else if (p->colliderHeightOffset >= p->colliderHeightTarget + 8)
            p->colliderHeightOffset -= 8;
        else
            p->colliderHeightOffset = p->colliderHeightTarget;
    }
    p->colliderPosition.y =
        p->body.position.y + p->colliderHeightOffset + p->terrainRecoveryCounter;
    if (Player_GetControlFlags(p, PLAYER_CONTROL_SUSPEND_COLLIDER))
        p->collider.flags |= 4;
    else {
        p->collider.flags &= ~4;
        Collider_SetPosition(&p->collider, &p->body.position, 0);
    }
    if (Player_GetControlFlags(p, PLAYER_CONTROL_HIDE_SPRITE))
        p->secondaryDrawFlags |= 1;
    else
        p->secondaryDrawFlags &= ~1;
    if (Player_GetControlFlags(p, PLAYER_CONTROL_SHOW_SECONDARY))
        p->animation.flags &= ~1;
    else
        p->animation.flags |= 1;
    if (Player_GetControlFlags(p, PLAYER_CONTROL_HIDE_SHADOW))
        ActorShadow_Disable(p->shadow);
    else
        ActorShadow_Enable(p->shadow);
}
