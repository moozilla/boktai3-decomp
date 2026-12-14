#include "scene/actor/scene_actor_behavior.h"
void SceneActorBehavior_PlayReactionSound(struct RoomActor *actor)
{
    u32 m = 6;
    if (actor->motionFlags & m) {
        Sound_PlaySong(0x13e);
        return;
    }
    switch (actor->category) {
        case 4:
            Sound_PlaySong(0xd4);
            break;
        case 1:
            Sound_PlaySong(0xfd);
            break;
        case MONSTER_CATEGORY_GOLEM:
            switch (actor->paletteOffset) {
                case 0:
                case 1:
                case 3:
                case 5:
                    Sound_PlaySong(0x18d);
                    break;
            }
            break;
        case MONSTER_CATEGORY_OCTOPUS:
            Sound_PlaySong(0x1dc);
            break;
        case MONSTER_CATEGORY_VORN:
            Sound_PlaySong(0x1cb);
            break;
    }
}
