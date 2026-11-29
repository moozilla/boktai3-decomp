#include "link/session/room_actor.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_palette.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_status.h"

static inline void BindPalette(struct RoomActor *actor, u16 *colors)
{
    if (ActorStatus_BehaviorFlags(actor, 0x02008000))
        return;
    if (actor->drawableKind == 0)
        ((struct SceneActorAnimationSequenceDrawable *)actor->drawable)->graphics.palette = colors;
    else
        ((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile.palette = colors;
}

static inline void AdvancePaletteTransition(struct SceneActorPaletteTransition *transition)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        transition->red[i] += transition->deltaRed[i];
        transition->green[i] += transition->deltaGreen[i];
        transition->blue[i] += transition->deltaBlue[i];
        transition->colors[i] = (transition->red[i] >> 5) |
                                ((u32)(transition->green[i] >> 5) << 5) |
                                ((u32)(transition->blue[i] >> 5) << 10);
    }
    transition->remaining--;
}

u32 SceneActorPalette_ApplyTransition(struct SceneActorRegistryManager *manager,
                                      struct ChaseActor *actor)
{
    struct SceneActorPaletteTransition *transition;
    u32 alreadyAdvanced;
    u32 category;
    if (ActorStatus_IsDown(actor))
        return 0;
    if (!WordFlags_Has(REGISTRY_PALETTE_ACTIVE, &manager->flags))
        return 0;
    alreadyAdvanced = 0;
    category = actor->base.category;
    switch (category) {
        case MONSTER_CATEGORY_GHOST:
            transition = &manager->category23;
            if (WordFlags_Has(REGISTRY_PALETTE_ADVANCED_GHOST, &manager->flags))
                alreadyAdvanced = 1;
            break;
        case MONSTER_CATEGORY_MIMIC:
            transition = &manager->category10;
            if (WordFlags_Has(REGISTRY_PALETTE_ADVANCED_MIMIC, &manager->flags))
                alreadyAdvanced = 1;
            break;
        default:
            return 1;
    }
    if (!transition->remaining) {
        BindPalette(&actor->base, transition->colors);
        return 1;
    }
    if (!alreadyAdvanced) {
        AdvancePaletteTransition(transition);
        switch (category) {
            case MONSTER_CATEGORY_GHOST:
                WordFlags_Set(REGISTRY_PALETTE_ADVANCED_GHOST, &manager->flags);
                break;
            case MONSTER_CATEGORY_MIMIC:
                WordFlags_Set(REGISTRY_PALETTE_ADVANCED_MIMIC, &manager->flags);
                break;
        }
    }
    BindPalette(&actor->base, transition->colors);
    if (!transition->remaining)
        return 1;
    return 0;
}
