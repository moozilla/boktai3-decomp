#include "monsters/armor/armor_part_entry.h"

static const struct ContactPosition sPartDescentVector = {10, 0x70, 10};

static inline void Armor_SetDescentBodyBounds(struct ContactCollider *collider)
{
    collider->bounds = sPartDescentVector;
}

s32 ScaledShadow_Initialize(void *, struct ContactPosition *, s32, s32, s32, s32, s32, s32, s32,
                            s32, s32);
void Armor_UpdatePartDescent(struct ArmorLaunchPart *);
void Armor_InitPartDescent(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeEntry(part)) {
        part->health = 1;
        part->spriteFlags &= ~513;
        part->rotation = 128;
        part->stretchX = 64;
        part->stretchY = 64;
        part->bodyCollider.flags |= CONTACT_COLLIDER_DISABLED;
        part->attackFlags &= ~CONTACT_COLLIDER_DISABLED;
        part->bodyCollider.contactFlags = 16;
        part->attackContactFlags = 16;
        part->attackBounds = sPartDescentVector;
        Armor_SetDescentBodyBounds(&part->bodyCollider);
        ScaledShadow_Initialize(part->shadow, &part->position, 32, 32, 32, 32, 0, 0, 0, 0, 0);
        part->update = Armor_UpdatePartDescent;
    }
}
