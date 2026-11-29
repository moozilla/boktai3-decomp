#include "global.h"
#include "monsters/statue.h"

s32 Anim_RestartSequence(void *, void *, u32, u32, u32);
s32 sub_08203CA0(struct Statue *);

s32 sub_08203D18(struct Statue *statue)
{
    if (statue->recoveryTimer > 0) {
        statue->recoveryTimer--;
    } else {
        Anim_RestartSequence(&statue->sequence, statue->resource, 0, statue->facing, 0);
        statue->update = sub_08203CA0;
    }
    return 0;
}
