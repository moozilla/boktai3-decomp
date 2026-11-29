#include "objects/warp_circle/warp_circle.h"
void AnimData_SelectPaletteBank(void *, u32);
void Task_Kill(struct WarpCircle *);
void WarpCircle_Disappear(struct WarpCircle *actor)
{
    if (actor->lift > 2) {
        actor->lift -= 2;
        actor->sprite.flags &= ~1;
        actor->sprite.position.y = actor->world.y + actor->lift;
    } else
        actor->sprite.flags |= 1;
    if (actor->animationPhase)
        actor->animationPhase--;
    if (actor->animationPhase > 7)
        AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase + 2);
    else if (actor->animationPhase)
        AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase + 1);
    else
        AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase);
    actor->frame++;
    if (actor->frame <= 63) {
        actor->sprite.flags |= 2;
        actor->shadow.flags |= 2;
        actor->sprite.scaleY = actor->sprite.scaleX = 64 - actor->frame;
        actor->sprite.rotation = actor->frame << 2;
        actor->shadow.scaleX = actor->sprite.scaleX;
        actor->shadow.scaleY = actor->sprite.scaleX;
        actor->shadow.rotation = actor->sprite.rotation;
    } else {
        actor->sprite.flags |= 1;
        actor->shadow.flags |= 1;
        Task_Kill(actor);
    }
}
