#include "monsters/armor/scene_combat_actor.h"
#include "scene/collision/contact_collider.h"
static const struct ContactPosition sArmorColliderOffset = {-24, 230, -24};
static const struct ContactPosition sArmorColliderBounds = {112, 150, 112};
static const struct ContactPosition sArmorExtendedColliderBounds = {224, 150, 224};
void Armor_InitCollider(void *, u32, void *, const void *, const void *, void *, void *);
void Armor_InitExtendedCollider(void *, u32, s32, void *, const void *, const void *, void *,
                                void *);
void Collider_SetAttackProperties(void *, s32, s32, u32, u32, s32);
void Armor_ReceiveColliderContact(void);
void Armor_TriggerBehavior35(void);
static inline void addCategory(struct ContactCollider *p, u32 mask)
{
    p->statRewardFlags |= mask;
}
void Armor_InitCombatColliders(struct SceneCombatActor *actor, u32 id)
{
    s32 value, power;
    struct ContactCollider *c;

    Armor_InitCollider(&actor->colliderGroup.colliders[1], id, &actor->anim.position,
                       &sArmorColliderOffset, &sArmorColliderBounds, 0, 0);
    value = actor->attack << 10;
    if (value >= 0) {
        power = value >> 12;
    } else {
        power = -(-value >> 12);
    }
    c = &actor->colliderGroup.colliders[1];
    Collider_SetAttackProperties(c, power, 50, 0, 0x40000, 30);
    c->flags |= 4;
    Armor_InitExtendedCollider(&actor->colliderGroup.colliders[2], id, actor->defense,
                               &actor->anim.position, &sArmorColliderOffset, &sArmorColliderBounds,
                               Armor_ReceiveColliderContact, actor);
    ContactCollider_SetFlags(&actor->colliderGroup.colliders[2], 0x100C);
    c = &actor->colliderGroup.colliders[3];
    Armor_InitExtendedCollider(c, id, 0, &actor->anim.position, &sArmorColliderOffset,
                               &sArmorExtendedColliderBounds, Armor_TriggerBehavior35, actor);
    c->flags |= 6;
    Armor_InitCollider(&actor->colliderGroup.colliders[0], id, &actor->anim.position,
                       &sArmorColliderOffset, &sArmorColliderBounds, 0, actor);
    value = actor->attack << 11;
    if (value >= 0) {
        power = value >> 12;
    } else {
        power = -(-value >> 12);
    }
    c = &actor->colliderGroup.colliders[0];
    Collider_SetAttackProperties(c, power, 50, 0x2000, 0x60000, 30);
    c->flags |= 4;
    switch (actor->kind) {
        case 0:
        case 1:
        default:
            break;
        case 2:
        case 3:
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[2], 0x20);
            addCategory(&actor->colliderGroup.colliders[2], 0x10);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[0], 0x20);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[1], 0x20);
            break;
        case 4:
        case 5:
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[2], 0x10);
            addCategory(&actor->colliderGroup.colliders[2], 0x20);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[0], 0x10);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[1], 0x10);
            break;
        case 6:
        case 7:
        case 12:
        case 13:
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[2], 4);
            addCategory(&actor->colliderGroup.colliders[2], 8);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[0], 4);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[1], 4);
            break;
        case 8:
        case 9:
        case 14:
        case 15:
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[2], 8);
            addCategory(&actor->colliderGroup.colliders[2], 4);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[0], 8);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[1], 8);
            break;
        case 10:
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[2], 1);
            addCategory(&actor->colliderGroup.colliders[2], 2);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[0], 1);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[1], 1);
            break;
        case 11:
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[2], 2);
            addCategory(&actor->colliderGroup.colliders[2], 1);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[0], 2);
            ContactCollider_SetReactionFlags(&actor->colliderGroup.colliders[1], 2);
            break;
    }
}
