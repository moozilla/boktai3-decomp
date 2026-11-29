#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_control.h"
#include "scene/actor/actor_attachment_manager.h"
#include "effects/particles/scene_particle_burst.h"
#include "engine/word_flags.h"
#include "engine/word_flags.h"
struct SceneActorControlManager *SceneActorControl_EnsureSingleton(void);
struct ActorAttachmentManagerView *ActorAttachment_CreateManager(void);
struct SceneParticleBurstPool *SceneParticleBurst_EnsureSingleton(u32, u32);
struct Task *SceneColliderEffect_EnsurePool(void);
struct Task *SpriteEffectSet_EnsureSingleton(void);
void SceneActorRegistry_EnsureActorSubsystems(struct SceneActorRegistryManager *manager,
                                              struct ChaseActor *actor)
{
    u32 category = actor->base.category;
    if (category == 2) {
        if (!WordFlags_Has(8, &manager->flags)) {
            struct Task *task = (void *)SceneActorControl_EnsureSingleton();
            manager->controlTask = task;
            if (!task)
                return;
            WordFlags_Set(8, &manager->flags);
            manager->controlTaskId = task->id;
        }
        if (actor->base.paletteOffset == 1 && !WordFlags_Has(0x10, &manager->flags)) {
            struct Task *task = SceneColliderEffect_EnsurePool();
            manager->variantTask = task;
            if (!task)
                return;
            WordFlags_Set(0x10, &manager->flags);
            manager->variantTaskId = task->id;
        }
    } else if (!WordFlags_Has(0x20, &manager->flags)) {
        struct Task *task = (void *)ActorAttachment_CreateManager();
        manager->attachmentTask = task;
        if (!task)
            return;
        WordFlags_Set(0x20, &manager->flags);
        manager->attachmentTaskId = task->id;
    }
    if (category == 3)
        SceneParticleBurst_EnsureSingleton(0, 0);
    if (category == 14 && !WordFlags_Has(0x1000, &manager->flags)) {
        struct Task *task = SpriteEffectSet_EnsureSingleton();
        manager->category14Task = task;
        if (!task)
            return;
        WordFlags_Set(0x1000, &manager->flags);
        manager->category14TaskId = task->id;
    }
}
