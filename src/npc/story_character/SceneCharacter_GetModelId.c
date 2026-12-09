#include "global.h"

extern const s32 gSceneCharacterModelIds[];
void memcpy(void *, const void *, u32);

s32 SceneCharacter_GetModelId(u32 n)
{
    s32 t[40];
    s32 r;
    memcpy(t, gSceneCharacterModelIds, 0xa0);
    if (n <= 0x27)
        r = t[n];
    else
        r = -1;
    return r;
}
