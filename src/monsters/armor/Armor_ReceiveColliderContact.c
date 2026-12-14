#include "monsters/armor/scene_combat_actor.h"
#include "monsters/armor/armor_action.h"
#include "scene/collision/contact_collider.h"
#include "script/script_call_arguments_layout.h"

void Collision_CalculateDamageResponse(struct ContactCollider *, struct ContactCollider *);
void PlayerStats_AddContactHundredths(void *, void *, s32);
s32 ActorController_SetBehavior(struct SceneCombatActor *, s32);
void ActorPalette_Reset(void *);
void ActorMarker_EmitRingEffects(void *);
void Armor_UpdateBehaviorAfterContact(void *, s32, u32, s32);
void SceneHud_SetTimedState(u32, s32, u32, u32, u32, u32);
s32 DamageNumberDisplay_Show(void *, u32, u32, const struct ContactPosition *,
                             const struct ContactPosition *, s32);
void Sound_PlaySongChecked(u32);

void Armor_ReceiveColliderContact(struct ContactCollider *attack, struct ContactCollider *contact,
                                  void *object)
{
    struct ScriptCallArguments args;
    struct SceneCombatActor *p;
    s32 originalDamage;
    s32 damage;
    s32 knockback;
    s32 critical;
    s32 direction;
    s32 broken;
    s32 sound;
    u32 savedProperties, savedCategory;
    broken = 0;
    p = object;
    if (p->flags & ARMOR_FLAG_DEFEATED)
        return;
    if (p->contactCooldown > 0)
        return;
    p->contactCooldown = attack->responseValue;
    Collision_CalculateDamageResponse(attack, contact);
    PlayerStats_AddContactHundredths(attack, contact, p->contactHundredths);
    critical = 0;
    damage = originalDamage = contact->cost;
    knockback = 30;
    if (attack->flags & 0x100) {
        s32 adjustedFacing;
        direction = attack->direction;
        adjustedFacing = direction + ARMOR_CONTACT_REVERSE_FACING_BIAS;
        p->heading = adjustedFacing & -ARMOR_CONTACT_CARDINAL_STEP;
    } else {
        direction = (p->heading + ARMOR_CONTACT_REVERSE_FACING_BIAS) &
                    (ARMOR_CONTACT_FULL_TURN - ARMOR_CONTACT_CARDINAL_STEP);
    }
    if (p->flags & ARMOR_FLAG_GUARDING) {
        if (contact->costFlags & 8) {
            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FLINCH_CRITICAL);
            ActorPalette_Reset(p);
            if (contact->costFlags & 4)
                ActorMarker_EmitRingEffects(p);
            sound = 1;
        } else {
            p->guardHealth -= damage;
            if (p->guardHealth <= 0) {
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_BREAK_ARMOR);
                ActorPalette_Reset(p);
                broken = 1;
                sound = 3;
            } else {
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_BLOCK);
                ActorPalette_Reset(p);
                sound = 2;
            }
            if (!broken) {
                savedProperties = contact->reactionFlags;
                savedCategory = contact->statRewardFlags;
                switch (p->kind) {
                    case ARMOR_KIND_EARTH_PLUS:
                    case ARMOR_KIND_CLOUD:
                        contact->reactionFlags = 0x1F;
                        contact->statRewardFlags = 0x20;
                        Collision_CalculateDamageResponse(attack, contact);
                        if (ContactCollider_TestReactionFlags(attack, 0x10))
                            damage = -damage;
                        else if (attack->reactionFlags & 0x20)
                            ActorMarker_EmitRingEffects(p);
                        else {
                            knockback >>= 2;
                            damage >>= 1;
                        }
                        break;
                    case ARMOR_KIND_CLOUD_PLUS:
                        contact->reactionFlags = 0x2F;
                        contact->statRewardFlags = 0x10;
                        Collision_CalculateDamageResponse(attack, contact);
                        contact->reactionFlags = savedProperties;
                        contact->statRewardFlags = savedCategory;
                        if (ContactCollider_TestReactionFlags(attack, 0x20))
                            damage = -damage;
                        else if (attack->reactionFlags & 0x10)
                            ActorMarker_EmitRingEffects(p);
                        else {
                            knockback >>= 2;
                            damage >>= 1;
                        }
                        break;
                    case ARMOR_KIND_FLAME_PLUS:
                    case ARMOR_KIND_DUAL_PLUS:
                        contact->reactionFlags = 0x3B;
                        contact->statRewardFlags = 4;
                        Collision_CalculateDamageResponse(attack, contact);
                        if (ContactCollider_TestReactionFlags(attack, 8))
                            damage = -damage;
                        else if (attack->reactionFlags & 4)
                            ActorMarker_EmitRingEffects(p);
                        else {
                            knockback >>= 2;
                            damage >>= 1;
                        }
                        break;
                    case ARMOR_KIND_FROST_PLUS:
                    case ARMOR_KIND_DUAL_PLUS_REVERSED:
                        contact->reactionFlags = 0x37;
                        contact->statRewardFlags = 8;
                        Collision_CalculateDamageResponse(attack, contact);
                        if (ContactCollider_TestReactionFlags(attack, 4))
                            damage = -damage;
                        else if (attack->reactionFlags & 8)
                            ActorMarker_EmitRingEffects(p);
                        else {
                            knockback >>= 2;
                            damage >>= 1;
                        }
                        break;
                    case ARMOR_KIND_BLACK_KNIGHT_UNUSED:
                        contact->reactionFlags = 0x3E;
                        contact->statRewardFlags = 1;
                        Collision_CalculateDamageResponse(attack, contact);
                        if (ContactCollider_TestReactionFlags(attack, 2))
                            damage = -damage;
                        else if (attack->reactionFlags & 1)
                            ActorMarker_EmitRingEffects(p);
                        else {
                            knockback >>= 2;
                            damage >>= 1;
                        }
                        break;
                    case ARMOR_KIND_BLACK_KNIGHT:
                        contact->reactionFlags = 0x3D;
                        contact->statRewardFlags = 2;
                        Collision_CalculateDamageResponse(attack, contact);
                        if (ContactCollider_TestReactionFlags(attack, 1))
                            damage = -damage;
                        else if (!(attack->reactionFlags & 2)) {
                            knockback >>= 2;
                            damage >>= 1;
                        } else
                            ActorMarker_EmitRingEffects(p);
                        break;
                    default:
                        knockback >>= 2;
                        damage >>= 1;
                        break;
                }
                contact->reactionFlags = savedProperties;
                contact->statRewardFlags = savedCategory;
            }
        }
    } else {
        if (contact->costFlags & 8) {
            critical = 1;
            sound = 1;
        } else {
            knockback >>= 1;
            sound = 0;
        }
        if (contact->costFlags & 4)
            ActorMarker_EmitRingEffects(p);
        if ((u8)(p->kind - 2) <= 1 && p->state.common.step == 16) {
            knockback = 0;
        } else {
            if (critical)
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FLINCH_CRITICAL);
            else
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FLINCH);
            ActorPalette_Reset(p);
        }
    }
    if (!(ContactCollider_TestReactionFlags(attack, 0x40))) {
        if (damage <= 0)
            damage = 1;
    }
    if (damage == 0)
        sound = 3;
    p->health -= damage;
    if (knockback > 0)
        Armor_SetPlanarVelocity(p, direction, knockback);
    if (p->health <= 0) {
        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_DEFEAT);
        p->flags |= ARMOR_FLAG_DEFEATED;
        p->health = 0;
    } else {
        if (p->health > p->maxHealth)
            p->health = p->maxHealth;
        if ((p->flags & ARMOR_FLAG_ARMORED) && p->health < p->guardThreshold) {
            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_BREAK_ARMOR);
            broken = 1;
            sound = 3;
        }
        Armor_UpdateBehaviorAfterContact(p, originalDamage, attack->reactionFlags, broken);
    }
    SceneHud_SetTimedState(p->actorId, p->health, p->maxHealth, 5, critical, -1);
    if (damage < 0) {
        DamageNumberDisplay_Show(contact, -damage, 1, &contact->position, &contact->offset, 1);
    } else {
        DamageNumberDisplay_Show(contact, damage, 0, &contact->position, &contact->offset, 1);
        p->lastContactFlags = attack->contactFlags;
    }
    switch (sound) {
        case 0:
            Sound_PlaySongChecked(0x13E);
            break;
        case 1:
            Sound_PlaySongChecked(0x13E);
            Sound_PlaySongChecked(0x16E);
            break;
        case 2:
            Sound_PlaySongChecked(0xBC);
            break;
        case 3:
            Sound_PlaySongChecked(0xBD);
            break;
    }
    if ((p->flags & ARMOR_FLAG_ARMOR_BROKE) && p->contactScript) {
        args.count = 0;
        Script_Call(p->contactScript, &args);
    }
    if (broken)
        p->flags |= ARMOR_FLAG_ARMOR_BROKE;
    else
        p->flags &= ~ARMOR_FLAG_ARMOR_BROKE;
}
