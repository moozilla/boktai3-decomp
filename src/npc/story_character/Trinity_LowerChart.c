#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void Trinity_LowerChart(void *context, struct SceneActor *p)
{
    u32 entry;
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        switch (p->kind) {
            case SCENE_CHARACTER_TRINITY:
                entry = 0x1a;
                break;
            case 4 ... 26:
            case 28 ... 29:
            default:
                entry = 0;
                break;
        }
        Actor_PlayAnimationEntry(p, entry, 3, 1, 4);
    }
    if (DisplayAnimation_TestFinished(&p->drawable.common))
        p->finished = 1;
}
