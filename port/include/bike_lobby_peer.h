#ifndef BOKTAI_BIKE_LOBBY_PEER_H
#define BOKTAI_BIKE_LOBBY_PEER_H

#include <stdint.h>

/* One child waiting in Bike Battle's entry lobby. LinkMenu_WaitForReadyPeers
 * sends 0x049c while waiting for the parent to start the race. */
static inline void bike_lobby_exchange(uint16_t parent, uint16_t words[4])
{
    words[0] = parent;
    words[1] = 0x049c;
    words[2] = 0xffff;
    words[3] = 0xffff;
}

#endif
