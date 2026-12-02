#include "npc/story_character/scene_character.h"
void SceneNpc_SetKindMotionVector(struct SceneNpc *p, s32 kind)
{
    s32 height;
    struct SceneActorBody *body;
    switch (kind) {
        case 19:
        case 20:
        case 21:
            height = SCENE_NPC_MEDIUM_MOTION_OFFSET;
            break;
        case 28:
        case 43:
            height = SCENE_NPC_SHORT_MOTION_OFFSET;
            break;
        case 29:
            height = p->effects.tag == 1 ? SCENE_NPC_EXTENDED_MOTION_OFFSET : SCENE_NPC_DEFAULT_MOTION_OFFSET;
            break;
        case 9:
            height = SCENE_NPC_EXTENDED_MOTION_OFFSET;
            break;
        default:
            height = SCENE_NPC_DEFAULT_MOTION_OFFSET;
            break;
    }
    body = &p->body;
    body->positionOffset.x = 0;
    body->positionOffset.y = height;
    body->positionOffset.z = 0;
}
