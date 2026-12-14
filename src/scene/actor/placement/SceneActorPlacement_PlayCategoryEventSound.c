#include "scene/actor/scene_actor_placement.h"
void SceneActorPlacement_PlayCategoryEventSound(struct ChaseActor *argument)
{
    struct RoomActor *actor = (void *)argument;
    u32 mask = 0x400000;
    if (mask & actor->statusFlags) {
        actor->statusFlags &= ~0x400000;
        return;
    }
    switch (actor->category) {
        case MONSTER_CATEGORY_GHOUL:
            Sound_PlaySong(215);
            break;
        case MONSTER_CATEGORY_MUMMY:
            Sound_PlaySong(256);
            break;
        case MONSTER_CATEGORY_GOLEM:
            SceneActorPlacement_PlayVariantEventSound(actor, 0);
            break;
        case MONSTER_CATEGORY_SPIDER:
            Sound_PlaySong(275);
            break;
        case MONSTER_CATEGORY_SKELETON:
        case MONSTER_CATEGORY_SKELETON_GUARD:
        case MONSTER_CATEGORY_SKELETON_ARMED:
            Sound_PlaySong(940);
            break;
        case MONSTER_CATEGORY_TENTACLE:
            Sound_PlaySong(981);
            break;
        case MONSTER_CATEGORY_LUN:
            Sound_PlaySong(228);
            break;
        case MONSTER_CATEGORY_BAT:
            Sound_PlaySong(232);
            break;
        case MONSTER_CATEGORY_CROW:
            Sound_PlaySong(248);
            break;
        case MONSTER_CATEGORY_DOG:
            Sound_PlaySong(930);
            break;
        case MONSTER_CATEGORY_SLIME:
            Sound_PlaySong(960);
            break;
        case MONSTER_CATEGORY_BEE:
            Sound_PlaySong(965);
            break;
        case MONSTER_CATEGORY_GHOST:
            if (SceneActorPlacement_ReadFlags16(actor, 0x4000))
                Sound_PlaySong(542);
            else
                Sound_PlaySong(970);
            break;
        case MONSTER_CATEGORY_OCTOPUS:
        case MONSTER_CATEGORY_IVY:
            Sound_PlaySong(471);
            break;
        case MONSTER_CATEGORY_VORN:
            Sound_PlaySong(458);
            break;
    }
}
