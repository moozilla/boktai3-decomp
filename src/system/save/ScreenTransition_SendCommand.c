#include "global.h"
#include "effects/palette/color_fade_controller.h"
void ColorFade_QueueCommand(s32, s32, s32 *);
/* Queues a fade of both channels; an unknown kind fades in. */
void ScreenTransition_SendCommand(u32 kind, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f)
{
    s32 args[8];
    s32 command;
    switch (kind) {
        case SCREEN_TRANSITION_OUT:
            command = COLOR_FADE_CMD_OUT;
            break;
        case SCREEN_TRANSITION_FORCE_IN:
            command = COLOR_FADE_CMD_FORCE_IN;
            break;
        case SCREEN_TRANSITION_FORCE_OUT:
            command = COLOR_FADE_CMD_FORCE_OUT;
            break;
        case SCREEN_TRANSITION_SNAP_OUT:
            command = COLOR_FADE_CMD_SNAP_OUT;
            break;
        case SCREEN_TRANSITION_IN:
        default:
            command = COLOR_FADE_CMD_IN;
            break;
    }
    args[0] = COLOR_FADE_BG_CHANNEL | COLOR_FADE_OBJ_CHANNEL;
    args[1] = a;
    args[2] = b;
    args[3] = c;
    args[4] = d;
    args[5] = e;
    args[6] = f;
    ColorFade_QueueCommand(command, 7, args);
}
