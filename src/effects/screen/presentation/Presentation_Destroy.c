#include "global.h"
#include "engine/video/render.h"
#include "effects/screen/presentation_sequence.h"
// Provisional name: Presentation_Destroy
void Anim_Remove(void *);
// Release all five presentation layers and restore display-control bits.
s32 Presentation_Destroy(u8 *p)
{
    u8 *layer;
    s32 i;
    {
        s32 value = gDispCntShadow;
        s32 mask = -3;
        mask &= value;
        {
            mask &= ~3;
            gDispCntShadow = mask;
        }
    }
    for (i = 0; i < 5; i++)
        Anim_Remove(&((struct PresentationSequence *)p)->layers[i]);
    return 0;
}
