#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

void Collider_SetPosition(void *, void *, u32);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
s32 Collider_Refresh(void *);

void Sabata_ConfigureAttackCollider(struct Sabata *volume, s32 radius, s32 attack,
                                         s32 height)
{
    struct ContactCollider *collider = &volume->attackCollider;
    u32 mask = 0x100;
    collider->flags |= mask;
    Collider_SetPosition(collider, volume->base.playerPositions[0], 0);
    Collider_SetAttackProperties(collider, 0, radius, 0, 0x40, height);
    volume->attackCollider.direction = attack;
    Collider_Refresh(collider);
}
