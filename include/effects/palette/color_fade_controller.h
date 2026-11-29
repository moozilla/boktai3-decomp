#ifndef COLOR_FADE_CONTROLLER_H
#define COLOR_FADE_CONTROLLER_H
#include "engine/engine.h"

// One fade channel (guess: blend of a colour into the screen, 0x40 = no fade)
struct ColorFadeChannel {
    u32 mode;  // 0 idle, 1/3 fade in, 2/4 fade out, 5 hold
    u32 color; // 15-bit target colour
    u32 start;
    u32 level; // current blend, 0..0x40
    u32 target;
    u16 time;  // frame counter
    u16 shift; // duration is 1 << shift frames
};

// Channel selection, the first argument word of a fade command
#define COLOR_FADE_BG_CHANNEL  1
#define COLOR_FADE_OBJ_CHANNEL 2

// Queued command ids; these five set the channel mode (ColorFade_SetMode)
enum ColorFadeCommand {
    COLOR_FADE_CMD_IN = 1,
    COLOR_FADE_CMD_OUT,
    COLOR_FADE_CMD_FORCE_IN, // replaces a running fade
    COLOR_FADE_CMD_FORCE_OUT,
    COLOR_FADE_CMD_SNAP_OUT, // fade out finished in one frame
};

// First argument of ScreenTransition_SendCommand
enum ScreenTransitionKind {
    SCREEN_TRANSITION_IN,
    SCREEN_TRANSITION_OUT,
    SCREEN_TRANSITION_FORCE_IN,
    SCREEN_TRANSITION_FORCE_OUT,
    SCREEN_TRANSITION_SNAP_OUT,
};

struct ColorFadeController {
    struct Task task;
    struct ColorFadeChannel channels[2];
    u32 count; // queued commands
    u16 types[8];
    s32 args[8][8];
};

#endif
