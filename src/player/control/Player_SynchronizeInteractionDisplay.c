#include "global.h"
#include "player/player.h"
void Obj_StepPosition(void *);
void Actor_EmitTowardNearbyActors(void *);
u32 Player_GetControlFlags(struct Player *, u16);
void Collider_SetPosition(void *, void *, u32);
void ActorShadow_Disable(void *);
void ActorShadow_Enable(void *);
void Player_SynchronizeInteractionDisplay(struct Player *p)
{
    Obj_StepPosition(&p->body);
    Actor_EmitTowardNearbyActors(&p->body);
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
    p->body.position.y += p->actionCountdown;
    p->colliderPosition = p->body.position;
    p->colliderPosition.y += p->terrainRecoveryCounter;
}
