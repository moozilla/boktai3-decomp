#include "monsters/sword/phase_object.h"
u8 Callback_InvokeActor(void *, void *);
void Sound_PlaySong(u32);
void Sword_UpdateEntryScatter(struct PhaseObject *);

/* The far-approach twin of Sword_BeginNearApproach. */
void Sword_QueueScatterAfterActions(struct PhaseObject *p)
{
    if (p->phaseUpdate && Callback_InvokeActor(p, p->phaseUpdate))
        p->actionCompletions++;
    if (p->actionCompletions > 1) {
        p->actionCompletions = 0;
        p->scatterTransition = Sword_UpdateEntryScatter;
        Sound_PlaySong(0x16B);
    }
}
