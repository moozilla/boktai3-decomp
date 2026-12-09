#include "effects/screen/background_flash.h"
void BackgroundFlash_UpdateScrolling(struct BackgroundFlashController *);
void BackgroundFlash_UpdateInactive(struct BackgroundFlashController *);
void BackgroundFlash_UpdateAppearing(struct BackgroundFlashController *);
void BackgroundFlash_UpdateFlickering(struct BackgroundFlashController *);
void BackgroundFlash_UpdateAlternating(struct BackgroundFlashController *);
void BackgroundFlash_UpdateDisappearing(struct BackgroundFlashController *);
static void (*sBackgroundFlashStateHandlers[])(struct BackgroundFlashController *) = {
    BackgroundFlash_UpdateInactive,     BackgroundFlash_UpdateAppearing,
    BackgroundFlash_UpdateFlickering,   BackgroundFlash_UpdateAlternating,
    BackgroundFlash_UpdateDisappearing,
};
s32 BackgroundFlash_Update(struct BackgroundFlashController *controller)
{
    Callback_InvokeActor(controller, (void *)sBackgroundFlashStateHandlers[controller->state]);
    if (controller->state)
        BackgroundFlash_UpdateScrolling(controller);
    ++controller->stateFrame;
    ++controller->frame;
    return 0;
}
