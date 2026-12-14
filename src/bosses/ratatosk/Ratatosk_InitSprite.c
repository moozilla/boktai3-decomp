#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void *ScriptProc_Start(u16, u16);
s32 ResourceHeader_Relocate(void *, void *);
s32 AnimSprite_InitLinked(void *, void *, int, int, int, int, int, void *);

/* Load sprite resource FB81 into animationResource and start the body sprite on it with sprite
 * flag 1 set. Returns AnimSprite_InitLinked's result (Ratatosk_InitializeFromScript ignores
 * it). */
u32 Ratatosk_InitSprite(struct Ratatosk *p)
{
    void *source = ScriptProc_Start(0xCB05, 0xFB81);
    void *resource = &p->animationResource;
    s32 result;
    ResourceHeader_Relocate(resource, source);
    result = AnimSprite_InitLinked(&p->animation, resource, 0, 0, 2, 0, 0, 0);
    p->animation.flags |= 1;
    return result;
}
