#ifndef GUARD_PLAYER_SLOTS_H
#define GUARD_PLAYER_SLOTS_H

#include "global.h"

/* The link player publishes its kind in the corresponding status word.
 * A number of scene objects read these bits without dereferencing the actor. */
struct Player;

/* 0x02000560 */
extern u32 gPlayerSlotStatus[4];
/* 0x02000580 */
extern struct Player *gPlayers[4];

#endif
