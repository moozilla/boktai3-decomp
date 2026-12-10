#ifndef BOKTAI_BIKE_PEER_H
#define BOKTAI_BIKE_PEER_H

#include <stdint.h>

enum BikePeerKind {
    BIKE_PEER_NONE,
    BIKE_PEER_LOBBY,
    BIKE_PEER_RACE,
};

struct BikeRacePeer {
    unsigned input_transfers;
    uint8_t started;
};

/* Both models announce a waiting child. The race model echoes setup, record
 * and completion words, giving the child matching equipment and selections.
 * Input words contain active-low keys. The child starts A after 105 valid
 * input transfers and additionally holds R for transfers 340 through 379.
 * The two bikes and their results are simulated by the game. */
static inline void bike_peer_exchange(enum BikePeerKind kind, struct BikeRacePeer *race,
                                      uint16_t parent, uint16_t words[4])
{
    words[0] = parent;
    words[1] = 0x049c;
    words[2] = 0xffff;
    words[3] = 0xffff;
    if (kind != BIKE_PEER_RACE)
        return;
    if (parent == 0x049c || parent == 0x0400) {
        race->input_transfers = 0;
        race->started = 0;
    }
    if (parent == 0x1400)
        race->started = 1;
    if (!race->started)
        return;

    words[1] = parent;
    if ((parent & 0xfc00) == 0x0c00) {
        unsigned transfer = ++race->input_transfers;
        /* Copy the solar-intensity bit. Slot zero marks the six-bit boundary. */
        uint16_t child = 0x0ff3 | (parent & 4);
        if (transfer > 105)
            child &= ~1u;
        if (transfer >= 340 && transfer < 380)
            child &= ~0x100u;
        words[1] = child;
    }
}

#endif
