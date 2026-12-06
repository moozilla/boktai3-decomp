#include "player/cues/player_cue_coordinates.h"
#include "global.h"
#include "player/player.h"
// Applies secondary action flags to follow target collider visibility shadow and draw flags then updates the animation position
u32 Player_GetSecondaryActionFlags(struct Player *, u16);
void CellObject_Init(void *, void *);
void Obj_StepPosition(void *);
void Collider_SetPosition(void *, void *, s32);
void ActorShadow_Disable(void *);
void ActorShadow_Enable(void *);

void Player_ApplySecondaryActionFlags(struct Player *p)
{
    if (p->tetherStatusFlags == 0) {
        if (Player_GetSecondaryActionFlags(p, 16))
            p->followTarget = 0;
        else if (!p->followTarget) {
            CellObject_Init(&p->movementContactFlags, &p->position);
            p->followTarget = &p->movementContactFlags;
        }
    }
    Obj_StepPosition(&p->positionalEffectGroup);
    if (Player_GetSecondaryActionFlags(p, 8))
        p->collider.flags |= 4;
    else {
        p->collider.flags &= ~4;
        Collider_SetPosition(&p->collider, &p->position, 0);
    }
    if (Player_GetSecondaryActionFlags(p, 1))
        p->animation.flags |= 1;
    else
        p->animation.flags &= ~1;
    if (Player_GetSecondaryActionFlags(p, 2))
        p->animation.flags |= 0x200;
    else
        p->animation.flags &= ~0x200;
    if (Player_GetSecondaryActionFlags(p, 64))
        p->secondaryDrawFlags &= ~1;
    else
        p->secondaryDrawFlags |= 1;
    if (Player_GetSecondaryActionFlags(p, 4))
        ActorShadow_Disable(p->shadow);
    else
        ActorShadow_Enable(p->shadow);
    p->position.y += p->actionCountdown;
    p->animation.position = PlayerCue_Coordinates(p)->position;
    p->animation.position.y += p->terrainRecoveryCounter;
}
