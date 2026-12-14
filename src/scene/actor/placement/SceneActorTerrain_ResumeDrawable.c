#include "scene/motion/scene_actor_terrain.h"
#include "npc/manager/scene_actor_animation.h"
void SceneActorTerrain_ResumeDrawable(struct RoomActor *actor)
{
    u32 *flags = &actor->behaviorFlags;
    u32 mask = -4;
    *flags &= mask;
    if (!actor->drawableKind) {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->drawable;
        drawable->sprite.flags &= mask + 2;
    } else {
        struct AnimSprite *tile =
            &((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile;
        u32 clear = -2;
        tile->flags &= clear;
    }
}
