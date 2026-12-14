#include "engine/word_flags.h"
#include "scene/actor/scene_actor_part_burst.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_palette.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/actor/scene_actor_health.h"

enum { CONTACT_PARTS = 0x2000, SKIP_REGISTRY_EFFECTS = 0x4000, TOWARD_ACTOR_PALETTE = 0x200000 };

static inline u8 RemovalRequested(struct ChaseActor *actor)
{
    u16 mask = 0x1000;

    if (mask & actor->base.reactionFlags)
        return 1;
    return 0;
}

static inline u8 CurrentRegion(struct ChaseActor *actor)
{
    u16 region = actor->base.regionId;

    if (gGameState->region == region)
        return 1;
    return 0;
}

static inline u8 PlayerActionPending(void)
{
    u16 pending = gPlayerActionPending;

    return pending == 1;
}

static inline u8 MissingObject(struct ChaseActor *actor)
{
    if (!actor->base.object)
        return 1;
    return 0;
}

static inline void DisableActor(struct ChaseActor *actor)
{
    actor->base.colliderA.responseValue = 0;
    actor->base.hitLockTimer = 0;
    ActorStatus_ClearDrawableFlags(actor, 1);
    SceneActorHealth_Set(actor, 0);

    if (ActorStatus_MotionFlags(actor, CONTACT_PARTS))
        SceneActorEffects_SpawnContactParts(actor);
    ActorStatus_ClearMotionFlags(actor, CONTACT_PARTS);
    MonsterInit_SetBehaviorFlags(actor, 0x1000);
}

static inline void UpdateActorPalette(struct SceneActorRegistryManager *manager,
                                      struct ChaseActor *actor)
{
    unsigned category;

    if (ActorStatus_MotionFlags(actor, SKIP_REGISTRY_EFFECTS) ||
        !WordFlags_Has(REGISTRY_PALETTE_ACTIVE, &manager->flags))
        return;
    category = actor->base.category;

    if (category != MONSTER_CATEGORY_MIMIC && category != MONSTER_CATEGORY_GHOST)
        return;
    if (!ActorStatus_BehaviorFlags(actor, 0x02008000)) {
        if (actor->base.drawableKind == 0) {
            struct SceneActorAnimationSequenceDrawable *sequence = actor->base.drawable;
            sequence->graphics.paletteKey = actor->base.paletteBank;
        } else {
            struct AnimSprite *tile =
                &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile;
            tile->paletteBank = actor->base.paletteOffset;
        }
    }

    if ((u8)SceneActorPalette_ApplyTransition(manager, actor)) {
        u32 targetPalette;

        if (WordFlags_Has(REGISTRY_PALETTE_AUXILIARY, &manager->flags)) {
            manager->flags &= ~(REGISTRY_PALETTE_ACTIVE | REGISTRY_PALETTE_AUXILIARY);
            SceneActorChase_ClearWordFlags(&actor->base.statusFlags, TOWARD_ACTOR_PALETTE);
            targetPalette = ActorStatus_DefaultPalette(actor);
            ActorStatus_SetPalette(actor, targetPalette);
        } else if (ActorStatus_StatusFlags(actor, TOWARD_ACTOR_PALETTE)) {
            u16 bank = actor->base.paletteBank;

            SceneActorPalette_BeginTransition(bank, ActorStatus_DefaultPalette(actor), 0, category,
                                              0);
            SceneActorChase_ClearWordFlags(&actor->base.statusFlags, TOWARD_ACTOR_PALETTE);
        } else {
            u32 from = ActorStatus_DefaultPalette(actor);

            targetPalette = actor->base.paletteBank;
            SceneActorPalette_BeginTransition(from, targetPalette, 0, category, 0);
            actor->base.statusFlags |= TOWARD_ACTOR_PALETTE;
        }
    }
}

// confidence=high: walks the registry, runs actor callbacks and updates palette transitions.
void SceneActorRegistry_UpdateActors(struct SceneActorRegistryManager *manager)
{
    struct SceneActorRegistryNode *node = gSceneActorRegistryNode;
    struct ChaseActor *actor;

    if (!node)
        return;

    actor = node->actor;
    while (actor) {
        SceneActorResultCallback *update;

        if (RemovalRequested(actor)) {
            void *context;

            node = node->next;
            context = actor->base.context;
            Callback_InvokeActor(context, actor->base.destroy);
            Heap_Free(context);
            actor = node->actor;
            continue;
        }

        update = &actor->base.update;
        Callback_InvokeActor(actor->base.context, *update);

        if (!MissingObject(actor) && !SceneActorChase_Test(gEngineFlags, 0x4800) &&
            !ActorStatus_MotionFlags(actor, SKIP_REGISTRY_EFFECTS) &&
            !ActorStatus_StatusFlags(actor, 8) && actor->base.enabled &&
            !ActorStatus_BehaviorFlags(actor, 2) && (gGameState->flags868 & 2) &&
            CurrentRegion(actor) && !ActorStatus_IsDown(actor) && gGameState->sunLevel > 0 &&
            !PlayerActionPending()) {
            DisableActor(actor);
        }

        UpdateActorPalette(manager, actor);

        node = node->next;
        actor = node->actor;
    }
}
