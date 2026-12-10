#ifndef BOKTAI_RFU_PEER_H
#define BOKTAI_RFU_PEER_H

#include <stdint.h>

/* Adapter-only RFU model. The GBA is the clock master. An empty discovery
 * response deliberately has no wireless peers or connected slots. */
struct RfuPeer {
    uint32_t response_word;
    uint8_t request_words;
    uint8_t response_words;
    uint8_t command;
};

static inline void rfu_peer_reset(struct RfuPeer *peer)
{
    *peer = (struct RfuPeer){0};
}

/* SI is the adapter's reply to the GBA's SO handshake line. The reply
 * is inverted while the GBA owns the serial clock. */
static inline uint16_t rfu_peer_control(uint16_t value)
{
    return ((value & 1) != ((value >> 3) & 1)) ? value | 4 : value & ~4u;
}

static inline uint8_t rfu_peer_request_length(uint8_t command)
{
    switch (command) {
    case 0x16: return 6; /* game identity */
    case 0x17: return 1; /* system configuration */
    case 0x10: /* reset */
    case 0x11: /* link status */
    case 0x13: /* system status */
    case 0x19: case 0x1a: case 0x1b: /* start, poll, and end child search */
    case 0x1c: case 0x1d: case 0x1e: /* start, poll, and end parent search */
    case 0x3d: /* stop */
        return 0;
    default:
        return 0xff;
    }
}

static inline uint32_t rfu_peer_exchange(struct RfuPeer *peer, uint32_t sent)
{
    const uint32_t ready = 0x80000000u;
    uint16_t identity;

    if (peer->request_words) {
        --peer->request_words;
        return ready;
    }
    if (peer->response_words) {
        --peer->response_words;
        return peer->response_word;
    }
    if ((sent >> 16) == 0x9966) {
        uint8_t expected;
        peer->command = sent;
        peer->request_words = sent >> 8;
        expected = rfu_peer_request_length(peer->command);
        if (expected == 0xff || expected != peer->request_words)
            peer->command = 0xee;
        return ready;
    }
    if (sent == ready && peer->command) {
        uint8_t command = peer->command;
        peer->command = 0;
        peer->response_words = command == 0x11 || command == 0x13 || command == 0xee;
        peer->response_word = command == 0x13 ? 0x00001234u : command == 0xee ? 1 : 0;
        return 0x99660080u | command | (uint32_t)peer->response_words << 8;
    }

    /* The two halfwords exchange the ID and the complemented previous ID.
     * A later ID check may start with the previous transaction still in SIO. */
    identity = sent;
    if (identity == 0x494e || identity == 0x544e || identity == 0x4e45 ||
        identity == 0x4f44 || identity == 0x8001)
        return (sent >> 16) | (sent << 16);
    return 0x494e0000u;
}

#endif
