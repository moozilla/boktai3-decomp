#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"

void StoryCharacter_StartKind9Animation6Then5(u32 ctx, struct SceneActor *p)
{
    u32 r;
    s32 phase;

    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->variant) {
            case 9:
                r = 6;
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
        Actor_PlayAnimationEntry(p, r, 2, 1, 4);
        p->animationPhase = 0;
    }

    phase = p->animationPhase;
    if (phase == 1)
        goto phase1;
    if (phase > 1)
        return;
    if (phase)
        return;
    if (!DisplayAnimation_TestFinished(&p->drawable.common))
        return;
    switch (p->variant) {
        case 9:
            r = 5;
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
    Actor_PlayAnimationEntry(p, r, 1, 1, 4);
    p->animationPhase = 1;
    return;
phase1:
    if (!DisplayAnimation_TestFinished(&p->drawable.common))
        return;
    p->finished = phase;
    p->animationPhase = 2;
}
