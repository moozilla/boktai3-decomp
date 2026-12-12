#include "npc/manager/scene_actor_actions.h"

s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);

static inline void StoryCharacter_PlayEntry(struct SceneActor *actor, s8 entry)
{
    Actor_PlayAnimationEntry(actor, entry, 2, 0, 4);
}

void StoryCharacter_RunEntryAnimSequence(u32 context, struct SceneActor *p, s32 frame)
{
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        StoryCharacter_PlayEntry(p, 0);
        p->animationPhase = 0;
        p->stateFrame = 0;
    }
    switch (p->animationPhase) {
        case 0: {
            s8 entry;

            if (p->stateFrame <= 10)
                break;
            switch (p->variant) {
                case 27:
                    entry = 0x15;
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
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
                case 28:
                case 29:
                default:
                    entry = 0;
                    break;
            }
            StoryCharacter_PlayEntry(p, entry);
            p->animationPhase++;
            break;
        }
        case 1:
            if (DisplayAnimation_TestFinished(&p->drawable.common)) {
                StoryCharacter_PlayEntry(p, 0);
                p->animationPhase++;
                p->stateFrame = 0;
            }
            break;
        case 2:
            if (frame > 10) {
                p->finished = 1;
            }
            break;
    }
}
