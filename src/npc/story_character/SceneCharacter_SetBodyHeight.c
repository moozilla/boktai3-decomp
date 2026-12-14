#include "npc/story_character/scene_character.h"
void SceneCharacter_SetBodyHeight(struct SceneActor *p, s32 kind)
{
    s32 height;
    struct SceneActorBody *body;
    switch (kind) {
        case SCENE_CHARACTER_VIOLET:
        case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
        case SCENE_CHARACTER_UNPLACED_DFFE:
            height = SCENE_CHARACTER_HEIGHT_CHILD;
            break;
        case SCENE_CHARACTER_TRINITY_BOUND:
        case SCENE_CHARACTER_SEQUENCE_FIGURE:
            height = SCENE_CHARACTER_HEIGHT_LYING;
            break;
        case SCENE_CHARACTER_PHANTOM_SABATA:
            height = p->work.effects.tag == 1 ? SCENE_CHARACTER_HEIGHT_FLOATING : SCENE_CHARACTER_HEIGHT_DEFAULT;
            break;
        case SCENE_CHARACTER_CARMILLA:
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
