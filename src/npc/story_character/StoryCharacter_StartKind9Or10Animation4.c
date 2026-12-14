#include "global.h"
#include "npc/story_character/scene_character.h"


void StoryCharacter_StartKind9Or10Animation4(u32 ctx, struct SceneActor *p)
{
    u32 r;
    if (p->animationEntered == 0)
        return;
    p->animationEntered = 0;
    p->finished = 0;
    if (p->kind == 9) {
        switch (p->kind) {
            case 9:
                r = 4;
                break;
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23:
            case 24:
            case 25:
            case 26:
            case 27:
            case 28:
            case 29:
            default:
                r = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, r, 1, 0, 4);
    } else {
        switch (p->kind) {
            case 10:
                r = 4;
                break;
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23:
            case 24:
            case 25:
            case 26:
            case 27:
            case 28:
            case 29:
            default:
                r = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, r, 1, 0, 4);
    }
    p->finished = 1;
}
