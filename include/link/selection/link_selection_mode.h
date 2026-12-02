#ifndef GUARD_LINK_SELECTION_MODE_H
#define GUARD_LINK_SELECTION_MODE_H

#include "global.h"

/* A participant's selection word (struct AreaEffectLinkState selection[]) holds a mode in
 * bits 10-13 and a value in the low bits. Each test takes the mode mask from its caller,
 * which always passes LINK_SELECTION_MODE_MASK. */
#define LINK_SELECTION_MODE_MASK 0x3C00
/* Byte transfer: bits 8-9 hold the low bits of the byte's position. */
#define LINK_SELECTION_BYTE     0x0800
#define LINK_SELECTION_SEQUENCE 0x0300
#define LINK_SELECTION_READY    0x1000
#define LINK_SELECTION_START    0x1400
#define LINK_SELECTION_SELECTED 0x1800
#define LINK_SELECTION_CHOICE   0x2C00

#define LINK_SELECTION_WAIT_FOR_PEERS         0x0400

#define LINK_SELECTION_ACK_EMPTY_SLOTS        0x23

#define LINK_SELECTION_ACK_CONFIRMATION       2

static inline u8 LinkSelection_IsReady(u32 value, u32 mask)
{
    if ((value & mask) == LINK_SELECTION_READY)
        return 1;
    return 0;
}

static inline u8 LinkSelection_IsStart(u16 value, u16 mask)
{
    value &= mask;
    if (value == LINK_SELECTION_START)
        return 1;
    return 0;
}

static inline u8 LinkSelection_IsSelected(u32 value, u32 mask)
{
    if ((value & mask) == LINK_SELECTION_SELECTED)
        return 1;
    return 0;
}

static inline u8 LinkSelection_IsChoice(u32 value, u32 mask)
{
    if ((value & mask) == LINK_SELECTION_CHOICE)
        return 1;
    return 0;
}

#endif
