#include "monsters/armor/scene_combat_colliders.h"

/* tentative: 4-state armor defeat sequence with particle bursts */

void Sound_PlaySongChecked(u32);
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Armor_SpawnRandomDirectionalParticle(void *);
void Armor_SpawnDirectionalParticleFan(void *);
void Anim_UnlinkFromList(void *, u32);
void ScaledShadow_Disable(void *);
void ActorMarker_InitMovingSprite(void *);
void SceneCombatActor_SpawnBouncingEffect(void *);
void ActorMarker_LaunchFragments(u8 *, u32);
void SpriteColliderGroup_ResetActiveParts(struct ArmorLaunchGroup *);
void ActorMarker_InitOffsetPosition(void *);
static inline void ActorMarker_RefreshIfFlagged(struct SceneCombatActor *actor)
{
    if (actor->flags & ARMOR_FLAG_ARMORED)
        ActorMarker_InitOffsetPosition(actor);
}
const struct ArmorAnimationRequest gArmorDefeatAnimations[4] = {
    {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}};

void Armor_UpdateDefeatSequence(struct SceneCombatActor *actor)
{
    struct ContactCollider *collider;

    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor, &gArmorDefeatAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            collider = &actor->colliderGroup.colliders[2];
            collider->flags |= CONTACT_COLLIDER_DISABLED;
            collider = &actor->colliderGroup.colliders[1];
            collider->flags |= CONTACT_COLLIDER_DISABLED;
            collider = &actor->colliderGroup.colliders[3];
            collider->flags |= CONTACT_COLLIDER_DISABLED;
            collider = &actor->colliderGroup.colliders[0];
            collider->flags |= CONTACT_COLLIDER_DISABLED;
            MotionTarget_SetFlag(&actor->colliderGroup.motionTarget, MOTION_TARGET_UNAVAILABLE);
            actor->flags &= ~ARMOR_FLAG_MOVING;
            ActorMarker_RefreshIfFlagged(actor);
            /* fall through */
        case 1:
            if (!(actor->actionCounter & 7))
                Armor_SpawnRandomDirectionalParticle(actor);
            if (actor->actionCounter > 14)
                actor->actionPhase++;
            break;
        case 2:
            actor->anim.flags |= 1;
            Anim_UnlinkFromList(&actor->anim, 0);
            ScaledShadow_Disable(&actor->shadow);
            Armor_SpawnDirectionalParticleFan(actor);
            Armor_SpawnDirectionalParticleFan(actor);
            Armor_SpawnDirectionalParticleFan(actor);
            ActorMarker_InitMovingSprite(actor);
            SceneCombatActor_SpawnBouncingEffect(actor);
            ActorMarker_LaunchFragments(actor, 0);
            SpriteColliderGroup_ResetActiveParts(&actor->parts);
            actor->actionPhase++;
            actor->actionCounter = 0;
            /* fall through */
        case 3:
            if (!(actor->actionCounter & 3)) {
                Armor_SpawnRandomDirectionalParticle(actor);
                Sound_PlaySongChecked(0x16e);
            }
            if (actor->actionCounter > 0x1d)
                actor->actionPhase = ARMOR_PHASE_DONE;
            break;
    }
}
