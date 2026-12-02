#ifndef GUARD_GBA_CART_GPIO_H
#define GUARD_GBA_CART_GPIO_H

#include "global.h"

/* Game Pak GPIO read-enable register. */
#define REG_CART_GPIO_READ_ENABLE (*(vu16 *)0x080000C8)

#endif
