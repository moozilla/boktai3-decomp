#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "bosses/ratatosk/ratatosk_facing.h"

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Sound_PlaySongChecked(u32);
void Ratatosk_BeginDirectionalReaction(struct Ratatosk *p, s32 frame)
{
    struct Ratatosk *p2 = p;
    if (p->base.actionChanged) {
        int angle;
        p->base.actionChanged = 0;
        if (p->base.locked)
            angle = p->base.savedFacing;
        else
            angle = p->targetAngle + 0x80;
        RATATOSK_SET_FACING(p, angle);
        SceneActors_StartDirectionalAnimation(p, &p2->animation, &p2->animationResource, 0x1d, 0, 1,
                                              4);
        Sound_PlaySongChecked(0x55f);
    }
    p2->frameDamage = 0;
    p2->motionFlag = 0;
    Ratatosk_SetFlags(p, 12);
    p->base.actionFlags |= 64;
}
