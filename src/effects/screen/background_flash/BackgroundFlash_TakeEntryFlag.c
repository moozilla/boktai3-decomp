#include "effects/screen/background_flash.h"
u32 BackgroundFlash_TakeEntryFlag(struct BackgroundFlashController *controller)
{
    if (controller->enter) {
        controller->enter = 0;
        return 1;
    }
    return 0;
}
