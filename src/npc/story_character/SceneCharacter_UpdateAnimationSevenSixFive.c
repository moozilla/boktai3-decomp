#include "npc/manager/scene_actor_lifecycle.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void SceneCharacter_UpdateAnimationSevenSixFive(void *unused, struct SceneActor *p)
{
    if (p->animationEntered) {
        s32 r;
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->variant) {
            case 15:
                r = 7;
                break;
            case 4:
            case 7:
            case 6:
            case 5:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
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
        Actor_PlayAnimationEntry(p, r, 2, 0, 4);
        p->animationPhase = 0;
    }
    if (DisplayAnimation_TestFinished(&p->drawable.common)) {
        switch (p->animationPhase) {
            case 0: {
                s32 r;
                switch (p->variant) {
                    case 15:
                        r = 6;
                        break;
                    case 4:
                    case 7:
                    case 6:
                    case 5:
                    case 8:
                    case 9:
                    case 10:
                    case 11:
                    case 12:
                    case 13:
                    case 14:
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
                Actor_PlayAnimationEntry(p, r, 2, 0, 4);
                p->animationPhase++;
                break;
            }
            case 1: {
                s32 r;
                switch (p->variant) {
                    case 15:
                        r = 5;
                        break;
                    case 4:
                    case 7:
                    case 6:
                    case 5:
                    case 8:
                    case 9:
                    case 10:
                    case 11:
                    case 12:
                    case 13:
                    case 14:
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
                Actor_PlayAnimationEntry(p, r, 2, 0, 4);
                p->animationPhase++;
                break;
            }
            case 2:
                p->finished = 1;
                p->animationPhase++;
                break;
            default:
                return;
        }
    }
}
