#include "global.h"
#include "player/player.h"
extern const u8 gLinkPlayerDefaultActionState[];
void Player_InitializeActionState(void *, const void *);
void CellObject_Init(void *, void *);
void Player_UpdateActionFacingSide(void *);
u32 ActorVariant_GetTableValue(u32, u32);
void Player_SetAnimationIndex(void *, u32, u32);
void Player_SetState(void *, u32, u32);
// confidence=low: restores saved position and resource values while resetting the linked action state.
void Player_RestoreLinkedActionState(struct Player *p)
{
    void *cell;
    if (p->actionMode != PLAYER_MODE_SABATA)
        Player_InitializeActionState(p, gLinkPlayerDefaultActionState);
    p->kind = PLAYER_KIND_CONTROLLED;
    p->life = p->maxLife;
    p->energy = p->maxEnergy;
    p->body.position = p->savedLinkPosition;
    cell = &p->surface;
    CellObject_Init(cell, &p->body.position);
    p->body.movementProbe = cell;
    p->collider.cost = 0;
    p->directionFrame = 0;
    p->terrainClampBlocked = 0;
    p->positionResetValue = 90;
    p->terrainRecoveryCounter = 0;
    p->linkPositionRestored = 1;
    p->facing = p->savedLinkFacing;
    Player_UpdateActionFacingSide(p);
    Player_SetAnimationIndex(p, ActorVariant_GetTableValue(p->actionMode, 0), 64);
    Player_SetState(p, 0, 0);
}
