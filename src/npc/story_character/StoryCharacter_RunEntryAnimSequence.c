#include "npc/manager/scene_actor_lifecycle.h"
#include "npc/story_character/entry_animation.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void StoryCharacter_RunEntryAnimSequence(u32 a, struct SceneActor *actor, s32 a2)
{
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        StoryCharacter_PlayEntryOnce(actor, 0, (struct StoryCharacterPlaybackFlags){0, 4});
        actor->animationPhase = 0;
        actor->stateFrame = 0;
    }
    switch (actor->animationPhase) {
        case 0: {
            u32 entry;
            if (actor->stateFrame <= 10)
                break;
            switch (actor->variant) {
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
            StoryCharacter_PlayEntryOnce(actor, entry, (struct StoryCharacterPlaybackFlags){0, 4});
            actor->animationPhase++;
            break;
        }
        case 1:
            if (DisplayAnimation_TestFinished(&actor->drawable.common)) {
                StoryCharacter_PlayEntryOnce(actor, 0, (struct StoryCharacterPlaybackFlags){0, 4});
                actor->animationPhase++;
                actor->stateFrame = 0;
            }
            break;
        case 2:
            if (a2 > 10) {
                actor->finished = 1;
            }
            break;
    }
}
