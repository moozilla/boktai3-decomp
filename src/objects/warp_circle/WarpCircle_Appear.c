#include "objects/warp_circle/warp_circle.h"
void AnimData_SelectPaletteBank(void *, u32);
void WarpCircle_Appear(struct WarpCircle *actor)
{
    u32 frame;

    u32 scale;

    frame = ++actor->frame;
    if (frame <= 63) {
        actor->sprite.flags = (actor->sprite.flags & ~1) | 2;
        actor->shadow.flags |= 2;
        AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase + 2);
        scale = actor->frame;
        actor->sprite.scaleX = scale;
        actor->sprite.scaleY = scale;
        actor->sprite.rotation = actor->frame << 2;
        actor->shadow.scaleX = actor->sprite.scaleX;
        actor->shadow.scaleY = actor->sprite.scaleX;
        actor->shadow.rotation = actor->sprite.rotation;
        actor->sprite.position.y = actor->world.y + 22;
    } else if (frame == 64) {
        actor->sprite.flags &= ~2;
        actor->shadow.flags &= ~2;
        actor->sprite.scaleX = frame;
        actor->sprite.scaleY = frame;
        actor->shadow.scaleX = frame;
        actor->shadow.scaleY = frame;
    } else if (frame > 79) {
        actor->sprite.position.y--;
        if (actor->sprite.position.y > actor->world.y)
            AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase + 1);
        else {
            AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase);
            actor->sprite.flags |= 1;
            WarpCircle_SetUpdate(actor, WarpCircle_TickIdle);
        }
    }
}
