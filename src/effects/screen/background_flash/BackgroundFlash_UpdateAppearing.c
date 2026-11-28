#include "effects/screen/background_flash.h"
u32 BackgroundFlash_TakeEntryFlag(struct BackgroundFlashController *);
void BackgroundFlash_SetState(struct BackgroundFlashController *, u32);
void BackgroundFlash_UpdateAppearing(struct BackgroundFlashController *controller)
{
    u32 visible;
    u32 flags;
    u32 frame;
    if (BackgroundFlash_TakeEntryFlag(controller)) {
        BackgroundFlash_ShowLayer();
        controller->page = 0;
    }
    visible = 0x200;
    flags = gDispCntShadow | 0x200;
    gDispCntShadow = flags;
    frame = controller->stateFrame;
    if (frame <= 14) {
        if ((frame & 3) <= 2) {
            flags &= ~visible;
            gDispCntShadow = flags;
        }
    } else if (frame <= 29) {
        if ((frame & 3) <= 1) {
            flags &= ~visible;
            gDispCntShadow = flags;
        }
    } else if (!(frame & 3)) {
        flags &= ~visible;
        gDispCntShadow = flags;
    }
    if (frame > 44) {
        BackgroundFlash_SetState(controller, 2);
    }
}
