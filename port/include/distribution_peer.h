#ifndef BOKTAI_DISTRIBUTION_PEER_H
#define BOKTAI_DISTRIBUTION_PEER_H

#include <stdint.h>

enum { DISTRIBUTION_TRANSFER_PERIOD = 280896 };

/* A modeled Data Distribution parent. Match the search configuration until
 * the guest advertises READY with no reward, then supply Astro in slot zero.
 * The guest's actual transmit register occupies slot one. */
static inline void distribution_exchange(uint16_t child, uint16_t words[4])
{
    words[0] = child == 0x2fc0 ? 0x2fc3 : 0x1bf6;
    words[1] = child;
    words[2] = 0xffff;
    words[3] = 0xffff;
}

#endif
