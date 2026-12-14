#include "npc/story_character/scene_character.h"
void SceneCharacter_SetBodyHeight(struct SceneActor *p, s32 kind)
{
    s32 height;
    struct SceneActorBody *body;
    switch (kind) {
        case 19:
        case 20:
        case 21:
            height = SCENE_CHARACTER_HEIGHT_CHILD;
            break;
        case 28:
        case 43:
            height = SCENE_CHARACTER_HEIGHT_LYING;
            break;
        case 29:
            height = p->work.effects.tag == 1 ? SCENE_CHARACTER_HEIGHT_FLOATING : SCENE_CHARACTER_HEIGHT_DEFAULT;
            break;
        case 9:
            height = SCENE_CHARACTER_HEIGHT_FLOATING;
            break;
        default:
            height = SCENE_CHARACTER_HEIGHT_DEFAULT;
            break;
    }
    body = &p->body;
    body->positionOffset.x = 0;
    body->positionOffset.y = height;
    body->positionOffset.z = 0;
}
