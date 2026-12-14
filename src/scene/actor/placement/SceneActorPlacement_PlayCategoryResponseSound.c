#include "scene/actor/scene_actor_placement.h"
void SceneActorPlacement_PlayCategoryResponseSound(struct ChaseActor *argument)
{
    struct RoomActor *actor = (void *)argument;
    u32 mask = 0x400000;
    if (mask & actor->statusFlags) {
        actor->statusFlags &= ~0x400000;
        return;
    }
    {
        unsigned long long soundFlags = actor->hitResultFlags;
        if (SceneActorPlacement_TestMask(4, soundFlags)) {
            return;
        }
    }
    switch (actor->category) {
        case MONSTER_CATEGORY_GHOUL:
            Sound_PlaySong(212);
            break;
        case MONSTER_CATEGORY_MUMMY:
            Sound_PlaySong(253);
            break;
        case MONSTER_CATEGORY_GOLEM:
            SceneActorPlacement_PlayVariantEventSound(actor, 1);
            break;
        case MONSTER_CATEGORY_SPIDER:
            Sound_PlaySong(274);
            break;
        case MONSTER_CATEGORY_TENTACLE:
            Sound_PlaySong(412);
            break;
        case MONSTER_CATEGORY_BAT:
            Sound_PlaySong(264);
            break;
        case MONSTER_CATEGORY_SLIME:
            Sound_PlaySong(959);
            break;
        case MONSTER_CATEGORY_SKELETON:
        case MONSTER_CATEGORY_SKELETON_GUARD:
        case MONSTER_CATEGORY_SKELETON_ARMED:
        case MONSTER_CATEGORY_MIMIC:
        case 11:
        case MONSTER_CATEGORY_AXE:
        case MONSTER_CATEGORY_AXE_VARIANT:
        case MONSTER_CATEGORY_OCTOPUS:
        case MONSTER_CATEGORY_LUN:
        case MONSTER_CATEGORY_BEE:
        case MONSTER_CATEGORY_DOG:
        case MONSTER_CATEGORY_GHOST:
        case MONSTER_CATEGORY_IVY:
            Sound_PlaySong(318);
            break;
        case MONSTER_CATEGORY_CROW:
            Sound_PlaySong(265);
            break;
        case MONSTER_CATEGORY_VORN:
            Sound_PlaySong(459);
            break;
    }
}
