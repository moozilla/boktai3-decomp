#include "objects/warp_circle/warp_circle.h"
void Sound_PlaySong(u32);
void WarpCircle_ExtendForScript(struct WarpCircle *p)
{
    if (p->height <= 6) {
        p->height++;
        WarpCircle_UpdateSegments(p);
    } else if (++p->frame > 0x1f) {
        Sound_PlaySong(0x15f);
        WarpCircle_SetUpdate(p, WarpCircle_WaitForScriptParticles);
    }
}
