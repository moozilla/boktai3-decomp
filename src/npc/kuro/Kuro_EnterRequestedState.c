#include "global.h"
#include "npc/story_character/state_actor.h"
extern void (*const gKuroStateEntries[])(void);
void *ActorAttachment_UpdateFromDescriptor(void *, void *, int, int, void *, int, int, int);
s32 Kuro_EnterRequestedState(struct StateActor *p)
{
    struct StateActorTag *tag = &p->tag;
    s32 result;
    if (p->nextState >= 1 && p->nextState <= 24) {
        void (*callback)(void) = gKuroStateEntries[p->nextState];
        p->prevState = p->nextState;
        p->stateCallback.raw = callback;
        p->stateFrame = 0;
        p->enter = 1;
        p->phase = 0;
        tag->attachment = ActorAttachment_UpdateFromDescriptor(tag->attachment, p->motion, 2, 0x7F,
                                                               0, 0, 0x80, 0);
        tag->field4 = 0;
        tag->field6 = 1;
        tag->state.word = 0;
        result = 1;
    } else
        result = 0;
    return result;
}
