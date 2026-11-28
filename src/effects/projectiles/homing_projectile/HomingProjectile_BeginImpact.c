#include "effects/projectiles/homing_projectile.h"

u32 Anim_SetSequence(struct DisplaySequenceState *, void *, u16, u8, u8);
void Sound_PlaySong(u32);

void HomingProjectile_BeginImpact(void *unused, void *contact, struct HomingSlot *p)
{
    struct HomingParams *params = &p->params;
    s32 sequence;
    u8 direction;
    u8 flips[2];
    u8 *first;
    u8 *second;
    u8 *saved;
    u32 check;
    struct HomingCollider *collider;
    p->state = 3;
    p->lifetime = p->slotIndex * 30 + 170;
    collider = &p->primaryCollider;
    collider->flags |= 4;
    sequence = params->variant == 0 ? 2 : 3;
    direction = (((u16)params->angle + 0x60) >> 6) & 3;
    first = &flips[0];
    second = &flips[1];
    check = (u8)(direction - 1);
    saved = second;
    if (check <= 1)
        *first = 1;
    else
        *first = 0;
    if (direction > 1)
        *second = 1;
    else
        *second = 0;
    Anim_SetSequence(&p->sequence, p->graphics.resource, sequence, flips[0], *saved);
    p->sequence.flags |= 8;
    Sound_PlaySong(0x56f);
    p->flashTimer = 16;
}
