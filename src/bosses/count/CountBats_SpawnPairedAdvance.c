#include "scene/collision/contact_swarm.h"
/* CountBats_SpawnPairedAdvance: Fills free slots in the advance state with alternating paired headings and randomized timing then starts palette fading. */
void CountBats_SetDirectionalSequence(struct ContactSwarm *, struct ContactSwarmSlot *, u32);
void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);
void Palette_InterpolateBanks(void *, void *, void *, s32, s32);
s32 CountBats_SpawnPairedAdvance(struct ContactSwarm *pool, const struct ContactPosition *position,
                                 s32 direction, u32 speed, u32 resourceId, u32 cost, u32 option)
{
    s32 headings[2];
    struct ContactSwarmSlot *slot;
    s32 index;
    u32 randomIndex;
    u32 firstWord;
    u32 secondWord;
    u8 *fadeActive;
    u32 zero;
    void *first;
    void *second;
    headings[0] = direction - 96;
    headings[1] = direction + 96;
    slot = pool->slots;
    for (index = 0; index < 16; index++, slot++) {
        if (!(pool->activeMask & (1 << index))) {
            const void *table;
            slot->state = 1;
            slot->enter = 1;
            slot->stateFrame = 0;
            table = gRandomTable;
            randomIndex = (gRandomIndex + 1) & 1023;
            firstWord = ((const u16 *)table)[randomIndex];
            slot->advanceFrames = (firstWord & 31) + 4;
            slot->advanceSpeed = 20;
            slot->trackingFrames = index * 8 + 15;
            randomIndex++;
            randomIndex &= 1023;
            gRandomIndex = randomIndex;
            secondWord = ((const u16 *)table)[randomIndex];
            table = headings;
            slot->direction = (((const s32 *)table)[(index & 1)]) + (secondWord & 63) - 32;
            slot->speed = speed;
            slot->display.animation.draw.sprite.position = *position;
            slot->display.animation.draw.sprite.flags &= ~1;
            CountBats_SetDirectionalSequence(pool, slot, 0);
            AnimData_SelectPaletteBank(&slot->display.animation.draw.graphics, 0x2D7);
            slot->display.animation.draw.graphics.paletteData = pool->palette;
            ActorShadow_Enable(slot->shadow);
            Collider_SetPosition(&slot->resourceCollider,
                                 &slot->display.animation.draw.sprite.position, 0);
            Collider_SetAttackProperties(&slot->resourceCollider, resourceId, cost, 0x8000, 0,
                                         option);
            Collider_SetPosition(&slot->display.healthCollider,
                                 &slot->display.animation.draw.sprite.position, 0);
            ContactCollider_SetFlags(&slot->display.healthCollider, 4);
            pool->activeMask |= 1 << index;
        }
    }
    fadeActive = &pool->fadeActive;
    zero = 0;
    *fadeActive = 1;
    pool->fadeLevel = 20;
    pool->fadeReverse = zero;
    first = gPaletteBankData + 0x5A60;
    second = gPaletteBankData + 0x5AE0;
    Palette_InterpolateBanks(pool->palette, first, second, pool->fadeLevel, 5);
    return 0;
}
