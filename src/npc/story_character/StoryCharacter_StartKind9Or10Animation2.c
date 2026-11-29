#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"

void StoryCharacter_StartKind9Or10Animation2(u32 ctx, struct SceneActor *p)
{
    u32 r;
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        if (p->variant == 9) {
            switch (p->variant) {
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
            Actor_PlayAnimationEntry(p, r, 2, 0, 2);
        } else {
            switch (p->variant) {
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
            Actor_PlayAnimationEntry(p, r, 2, 0, 2);
        }
        p->animationPhase = 0;
    }
    if (p->animationPhase)
        return;
    if (!DisplayAnimation_TestFinished(&p->drawable.common))
        return;
    Actor_PlayAnimationEntry(p, 0, 1, 0, 4);
    p->finished = 1;
    p->animationPhase = 1;
}
