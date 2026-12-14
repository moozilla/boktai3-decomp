#ifndef GUARD_INCLUDE_BOSSES_VANARGAND_SCREEN_PALETTE_TRANSITION_LAYOUT_H
#define GUARD_INCLUDE_BOSSES_VANARGAND_SCREEN_PALETTE_TRANSITION_LAYOUT_H

#include "global.h"

/* The fade of the BG layer behind Vanargand during the charge sequence
 * (Vanargand_InitBackgroundAttachment sets it up; ScreenPalette_UpdateState runs it). */
enum VanargandBackdropFadeStage {
    BACKDROP_FADE_OFF,   /* layer hidden */
    BACKDROP_FADE_START, /* Vanargand_StartBackdropFade: shown, the timer starts at 1 */
    BACKDROP_FADE_IN,    /* Vanargand_FadeInBackdrop: the timer approaches 96 */
    BACKDROP_FADE_SHOWN, /* the timer reached 96 */
    BACKDROP_FADE_OUT,   /* Vanargand_FadeOutBackdrop: the timer counts down, then off */
};

struct ScreenPaletteTransition {
    void *resource;    /* the layer's map (0xA96A) */
    u8 *palettes;      /* the boss's fadeA banks */
    void *coordinates; /* the world position the layer follows */
    u8 offset[8];
    u8 paletteSet; /* 0x14: 1 while the player's action mode is 0 or 2; picks banks 12-14, else 9-11 */
    u8 stage;      /* 0x15: enum VanargandBackdropFadeStage */
    u16 timer;     /* 0x16: fade progress, 0-96 */
};

typedef char ScreenPaletteTransitionSizeCheck[sizeof(struct ScreenPaletteTransition) == 0x18 ? 1 : -1];

#endif
