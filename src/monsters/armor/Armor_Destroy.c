#include "monsters/armor/armor_palette.h"
#include "player/target_registry/target_registration.h"

void Armor_DestroySpriteColliders(struct ArmorLaunchGroup *);
u32 ScaledShadow_Destroy(struct ScaledShadow *);
s32 SceneBody_Unregister(struct SceneActorBody *);
s32 SceneMessages_UnregisterReceiver(struct SceneMessageReceiver *);

static inline void Armor_DestroyParticle(struct BouncingSceneParticle *particle)
{
    particle->update = NULL;
    if (particle->destroy) {
        Callback_InvokeActor(particle, particle->destroy);
        particle->destroy = NULL;
    }
}

s32 Armor_Destroy(struct SceneCombatActor *actor)
{
    s32 i;
    ArmorPalette_EndEffect(&actor->paletteController);
    Armor_DestroyParticle(&actor->looseParticles[0]);
    Armor_DestroyParticle(&actor->looseParticles[1]);
    Armor_DestroyParticle(&actor->facingMarker);
    for (i = 0; i < 9; i++)
        Armor_DestroyParticle(&actor->fragments[i]);
    Armor_DestroySpriteColliders(&actor->parts);
    ScaledShadow_Destroy(&actor->shadow);
    Collider_Remove(&actor->colliderGroup.colliders[1]);
    Collider_Remove(&actor->colliderGroup.colliders[2]);
    Collider_Remove(&actor->colliderGroup.colliders[3]);
    Collider_Remove(&actor->colliderGroup.colliders[0]);
    SceneLink_RemoveNode(&actor->colliderGroup.motionTarget);
    SceneBody_Unregister(&actor->body);
    if (actor->anim.active) {
        Anim_Remove(&actor->anim);
    }
    SceneMessages_UnregisterReceiver(&actor->messages);
    return 0;
}
