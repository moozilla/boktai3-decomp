#ifndef GUARD_INPUT_H
#define GUARD_INPUT_H

#include "global.h"
#include "gba/io_reg.h"

/* Input_UpdatePadStates publishes one sample per slot. A held direction
 * stays set for the whole press. The edge bits only last one sample. */
struct RuntimePadState {
    u16 held, pressed, released, reserved;
};
/* 0x03005260 */
extern struct RuntimePadState gPadState[2];

#endif
