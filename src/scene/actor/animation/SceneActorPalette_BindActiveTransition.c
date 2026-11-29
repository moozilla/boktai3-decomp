#include "link/session/room_actor.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_palette.h"
/* SceneActorPalette_BindActiveTransition: Binds the active category transition colors and actor palette offset to the actor drawable without advancing the transition */
void SceneActorPalette_BindActiveTransition(struct ChaseActor *actor)
{
    struct SceneActorRegistryManager *manager = gSceneActorRegistryManager;
    struct SceneActorRegistryManager *view = manager;
    struct SceneActorPaletteTransition *transition;

    if (!manager)
        return;
    switch (actor->base.category) {
        case MONSTER_CATEGORY_GHOST:
            transition = &manager->category23;
            break;
        case MONSTER_CATEGORY_MIMIC:
            transition = &view->category10;
            break;
        default:
            return;
    }
    if (!transition->remaining)
        return;
    if (actor->base.drawableKind == 0) {
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics.paletteKey =
            actor->base.paletteOffset;
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->graphics.palette =
            transition->colors;
    } else {
        struct SceneActorAnimationTileDrawable *drawable = actor->base.drawable;
        struct AnimSprite *tile = &drawable->tile;
        tile->paletteBank = actor->base.paletteOffset;
        ((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.palette =
            transition->colors;
    }
}
