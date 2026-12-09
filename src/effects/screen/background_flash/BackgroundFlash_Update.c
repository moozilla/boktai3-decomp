#include "effects/screen/background_flash.h"
void BackgroundFlash_UpdateScrolling(struct BackgroundFlashController *);
extern void (*const gBackgroundFlashStateHandlers[])(struct BackgroundFlashController *);
s32 BackgroundFlash_Update(struct BackgroundFlashController *controller)
{
    Callback_InvokeActor(controller, (void *)gBackgroundFlashStateHandlers[controller->state]);
    if (controller->state)
        BackgroundFlash_UpdateScrolling(controller);
    ++controller->stateFrame;
    ++controller->frame;
    return 0;
}
