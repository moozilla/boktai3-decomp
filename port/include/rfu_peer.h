#ifndef BOKTAI_RFU_PEER_H
#define BOKTAI_RFU_PEER_H

#include <stdint.h>

enum RfuPeerKind {
    RFU_PEER_NONE,
    RFU_PEER_ADAPTER,
    RFU_PEER_CROSSOVER,
    RFU_PEER_CROSSOVER_WIN,
    RFU_PEER_CROSSOVER_TIMEOUT,
    RFU_PEER_CROSSOVER_FOUR_TIMEOUTS,
    RFU_PEER_CROSSOVER_FRUIT,
    RFU_PEER_CROSSOVER_SIGNAL_LOSS,
    RFU_PEER_CROSSOVER_RECOVERY,
    RFU_PEER_CROSSOVER_REQUEST_ERROR,
    RFU_PEER_CROSSOVER_WRONG_SERIAL,
    RFU_PEER_CROSSOVER_OVERSIZE_STATUS
};

static inline int rfu_peer_has_child(enum RfuPeerKind kind)
{
    return kind == RFU_PEER_CROSSOVER || kind == RFU_PEER_CROSSOVER_WIN ||
           kind == RFU_PEER_CROSSOVER_TIMEOUT || kind == RFU_PEER_CROSSOVER_FOUR_TIMEOUTS ||
           kind == RFU_PEER_CROSSOVER_FRUIT || kind == RFU_PEER_CROSSOVER_SIGNAL_LOSS ||
           kind == RFU_PEER_CROSSOVER_RECOVERY || kind == RFU_PEER_CROSSOVER_REQUEST_ERROR ||
           kind == RFU_PEER_CROSSOVER_WRONG_SERIAL || kind == RFU_PEER_CROSSOVER_OVERSIZE_STATUS;
}

enum { RFU_PEER_RECOVERY_ZERO_REPORTS = 32 };

enum RfuNiReplyStep {
    RFU_NI_REPLY_IDLE,
    RFU_NI_REPLY_CONTROL,
    RFU_NI_REPLY_DATA_FIRST,
    RFU_NI_REPLY_DATA_LAST,
    RFU_NI_REPLY_END,
    RFU_NI_REPLY_NULL
};

/* Application packet types from Boktai's WirelessGameNiPacket. */
enum RfuCrossoverPacket {
    RFU_CROSSOVER_STATUS, RFU_CROSSOVER_HANDSHAKE, RFU_CROSSOVER_SELECTION,
    RFU_CROSSOVER_READY, RFU_CROSSOVER_RESULT, RFU_CROSSOVER_OUTCOME
};

enum RfuCrossoverPhase {
    RFU_CROSSOVER_WAIT_HANDSHAKE, RFU_CROSSOVER_WAIT_SELECTION, RFU_CROSSOVER_WAIT_READY,
    RFU_CROSSOVER_PLAYING, RFU_CROSSOVER_WAIT_OUTCOME, RFU_CROSSOVER_FINISHED
};

struct RfuPeer {
    uint32_t response[4];
    uint32_t parent_frame;
    uint32_t parent_application_word;
    uint32_t application_payload;
    uint8_t request_words, request_index;
    uint8_t response_words, response_index;
    uint8_t command, notification, identity_step;
    uint8_t application_step, application_sequence, application_type;
    uint8_t application_phase, round, status_replies;
    uint8_t decline_reply, child_disconnected;
    uint8_t zero_strength_replies, request_error_sent;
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

static inline uint8_t rfu_peer_request_length(enum RfuPeerKind kind, uint8_t command)
{
    switch (command) {
    case 0x16: return 6; /* game identity */
    case 0x17: return 1; /* system configuration */
    case 0x24: case 0x25: /* transmit data, optionally change clock owner */
        return rfu_peer_has_child(kind) ? 0xfe : 0xff; /* variable length */
    case 0x26: case 0x27: /* receive data, change clock owner */
        return rfu_peer_has_child(kind) ? 0 : 0xff;
    case 0x30: /* disconnect the selected child slots */
        return rfu_peer_has_child(kind) ? 1 : 0xff;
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

/* Child slot zero carries a two-byte SDK subframe header followed by up to
 * eight payload bytes for the identity transfer. The adapter counts the
 * unpadded bytes in the first reply word, then pads to whole SIO words. */
static inline void rfu_peer_reply_subframe(struct RfuPeer *peer, uint16_t header,
                                           const uint8_t *body, unsigned size)
{
    unsigned i;
    peer->response[0] = (2u + size) << 8;
    peer->response[1] = header | size;
    peer->response[2] = peer->response[3] = 0;
    for (i = 0; i < size; ++i) {
        unsigned offset = 2 + i;
        peer->response[1 + offset / 4] |= (uint32_t)body[i] << (8 * (offset % 4));
    }
    peer->response_words = 1 + (size + 5) / 4;
}

static inline void rfu_peer_reply_application(struct RfuPeer *peer, enum RfuPeerKind kind)
{
    /* The SDK transports the 12-byte application packet and the 4-byte
     * lobby cancellation as ordinary NI data (control data type 0). */
    uint32_t payload = peer->application_payload;
    const uint8_t application[13] = {
        peer->application_sequence, peer->application_type, 0, 0,
        (uint8_t)payload, (uint8_t)(payload >> 8), (uint8_t)(payload >> 16), (uint8_t)(payload >> 24)
    };
    static const uint8_t decline[4] = {1};
    const uint8_t *packet = peer->decline_reply ? decline : application;
    /* The oversize profile appends a byte to the first status reply. */
    int oversize = kind == RFU_PEER_CROSSOVER_OVERSIZE_STATUS &&
                   peer->application_type == RFU_CROSSOVER_STATUS && peer->status_replies == 1;
    unsigned size = peer->decline_reply ? sizeof(decline) : 12 + oversize;
    unsigned first = peer->decline_reply ? sizeof(decline) : 8;
    const uint8_t control[7] = {0, first, 0, size, 0, 0, 0};

    switch (peer->application_step) {
    case RFU_NI_REPLY_CONTROL:
        rfu_peer_reply_subframe(peer, 1u << 10 | 1u << 7, control, sizeof(control));
        break;
    case RFU_NI_REPLY_DATA_FIRST:
        rfu_peer_reply_subframe(peer, 2u << 10 | 1u << 7, packet, first);
        if (first == size) {
            peer->application_step = RFU_NI_REPLY_END;
            return;
        }
        break;
    case RFU_NI_REPLY_DATA_LAST:
        rfu_peer_reply_subframe(peer, 2u << 10 | 1u << 7 | 1u << 5, packet + first, size - first);
        break;
    case RFU_NI_REPLY_END:
        rfu_peer_reply_subframe(peer, 3u << 10, 0, 0);
        break;
    case RFU_NI_REPLY_NULL:
        rfu_peer_reply_subframe(peer, 0, 0, 0);
        peer->application_step = RFU_NI_REPLY_IDLE;
        return;
    default:
        return;
    }
    ++peer->application_step;
}

static inline void rfu_peer_reply_child_data(struct RfuPeer *peer, enum RfuPeerKind kind)
{
    /* These are fixture values. Boktai accepts 0x002B and decodes the two
     * strings and little-endian session ID from the 26-byte SDK record. */
    const uint8_t identity[26] = {
        kind == RFU_PEER_CROSSOVER_WRONG_SERIAL ? 0x2a : 0x2b,
        0, 'R', 'F', 'U', ' ', 'M', 'O', 'D', 'E', 'L', 0, 0, 0x34, 0x12,
        'M', 'O', 'D', 'E', 'L', 0, 0, 0, 0, 0, 0
    };
    static const uint8_t control[7] = {1, 8, 0, sizeof(identity), 0, 0, 0};
    unsigned step = peer->identity_step;
    uint32_t parent = peer->parent_frame;
    peer->parent_frame = 0;
    if (step < 7) {
        ++peer->identity_step;
        if (step == 0)
            rfu_peer_reply_subframe(peer, 1u << 10 | 1u << 7, control, sizeof(control));
        else if (step <= 4)
            rfu_peer_reply_subframe(peer, 2u << 10 | 1u << 7 | (step - 1) << 5,
                                    identity + (step - 1) * 8, step == 4 ? 2 : 8);
        else
            rfu_peer_reply_subframe(peer, step == 5 ? 3u << 10 : 0, 0, 0);
    } else {
        /* Acknowledge the parent's NI control, data and end for slot zero.
         * Translate the three-byte parent header into the child format.
         * The parent's own ACK and null frames do not need a reply. */
        unsigned state = (parent >> 14) & 15;
        if ((parent & 0x42000u) == 0x40000u && state >= 1 && state <= 3) {
            unsigned phase = (parent >> 9) & 3;
            unsigned sequence = (parent >> 11) & 3;
            rfu_peer_reply_subframe(peer, state << 10 | 1u << 9 | sequence << 7 | phase << 5, 0, 0);
        } else
            rfu_peer_reply_application(peer, kind);
    }
}

/* The timeout scenarios supply health reports until Boktai's round
 * timer causes a new handshake. In a decisive round, the child adds
 * one item to the first two reports and sends the result on the third.
 * The fruit scenario sends types 1 through 3 once and waits until
 * the twelfth status request so Boktai can apply all three effects.
 * The signal-loss scenario supplies health alone during play.
 * Result kind 1 identifies the defeated opponent and kind 2 the sender. */
static inline void rfu_peer_queue_application_reply(struct RfuPeer *peer, enum RfuPeerKind kind,
                                                     uint8_t type, uint32_t parent_payload)
{
    int timeout_rounds = kind == RFU_PEER_CROSSOVER_FOUR_TIMEOUTS ? 4 :
                         kind == RFU_PEER_CROSSOVER_TIMEOUT ? 1 : 0;
    int timeout_round = peer->round && peer->round <= timeout_rounds;
    unsigned result_report = kind == RFU_PEER_CROSSOVER_FRUIT ? 12 : 3;
    uint32_t payload = 0;
    switch (type) {
    case RFU_CROSSOVER_HANDSHAKE:
        if (peer->application_phase != RFU_CROSSOVER_WAIT_HANDSHAKE &&
            !(timeout_round && peer->application_phase == RFU_CROSSOVER_PLAYING &&
              peer->status_replies != 0))
            return;
        ++peer->round;
        peer->status_replies = 0;
        peer->application_phase = RFU_CROSSOVER_WAIT_SELECTION;
        break;
    case RFU_CROSSOVER_SELECTION:
        if (peer->application_phase != RFU_CROSSOVER_WAIT_SELECTION)
            return;
        peer->application_phase = RFU_CROSSOVER_WAIT_READY;
        payload = 1;
        break;
    case RFU_CROSSOVER_READY:
        if (peer->application_phase != RFU_CROSSOVER_WAIT_READY)
            return;
        peer->application_phase = RFU_CROSSOVER_PLAYING;
        break;
    case RFU_CROSSOVER_STATUS:
        if (peer->application_phase != RFU_CROSSOVER_PLAYING)
            return;
        ++peer->status_replies;
        if (timeout_round || kind == RFU_PEER_CROSSOVER_SIGNAL_LOSS) {
            payload = 81u << 8 | 94;
        } else if (peer->status_replies == result_report) {
            unsigned result = kind == RFU_PEER_CROSSOVER ? 1 : 2;
            type = RFU_CROSSOVER_RESULT;
            payload = result << 16 | (result_report - 1) * 60;
            peer->application_phase = RFU_CROSSOVER_WAIT_OUTCOME;
        } else if (kind == RFU_PEER_CROSSOVER_FRUIT) {
            payload = 81u << 8 | 94;
            if (peer->status_replies == 1)
                payload |= 0x1110u << 16; /* a count nibble for each fruit type */
        } else if (kind == RFU_PEER_CROSSOVER_RECOVERY) {
            /* Change the second health report so receipt after recovery is observable. */
            payload = peer->status_replies == 1 ? 81u << 8 | 94 : 78u << 8 | 90;
        } else
            payload = 1u << 16 | 81u << 8 | 94;
        break;
    case RFU_CROSSOVER_RESULT: {
        unsigned parent_result = (parent_payload >> 16) & 3;
        if (peer->application_phase != RFU_CROSSOVER_PLAYING ||
            (parent_result != 1 && parent_result != 2))
            return;
        /* The model has neither defeat to report. Use the round-ending time
         * Boktai sent so both sides describe the same stopping point. */
        payload = parent_payload & 0xffff;
        peer->application_phase = RFU_CROSSOVER_WAIT_OUTCOME;
        break;
    }
    case RFU_CROSSOVER_OUTCOME: {
        uint8_t outcome = parent_payload;
        if (peer->application_phase != RFU_CROSSOVER_WAIT_OUTCOME)
            return;
        /* Outcome 0 wins, 1 loses and 2 ties, from the sender's side. */
        payload = outcome < 2 ? 1 - outcome : outcome;
        peer->application_phase = RFU_CROSSOVER_FINISHED;
        break;
    }
    default:
        return;
    }
    ++peer->application_sequence;
    peer->application_type = type;
    peer->application_payload = payload;
    peer->application_step = RFU_NI_REPLY_CONTROL;
}

static inline uint32_t rfu_peer_exchange(struct RfuPeer *peer, enum RfuPeerKind kind, uint32_t sent)
{
    const uint32_t ready = 0x80000000u;
    uint16_t identity;

    /* DATA_READY_AND_CHANGE is initiated by the adapter after the GBA
     * gives up the clock. The next word clocks the GBA's STWI ACK. */
    if (peer->notification == 1 && sent == ready) {
        peer->notification = 2;
        return 0x99660028;
    }
    if (peer->notification == 2 && sent == 0x996600a8) {
        peer->notification = 0;
        return ready;
    }
    if (peer->request_words) {
        if (peer->command == 0x24 || peer->command == 0x25) {
            if (peer->request_index == 1) {
                peer->parent_frame = sent;
                /* The first payload byte in the slot-zero roster sets
                 * the pending flag. The child answers with four bytes. */
                if ((sent & 0x7e07fu) == (1u << 18 | 2u << 14 | 64) &&
                    (sent >> 24) == 1 && !peer->decline_reply) {
                    peer->decline_reply = 1;
                    peer->application_step = RFU_NI_REPLY_CONTROL;
                }
            } else if (peer->application_step == RFU_NI_REPLY_IDLE &&
                     !peer->decline_reply &&
                     (peer->parent_frame & 0x7e07fu) == (1u << 18 | 2u << 14 | 12)) {
                /* The NI header takes three bytes. The next word holds
                 * type, two reserved bytes, and the low byte of payload[0]. */
                if (peer->request_index == 2)
                    peer->parent_application_word = sent;
                else if (peer->request_index == 3) {
                    uint8_t type = peer->parent_application_word;
                    if (kind == RFU_PEER_CROSSOVER_REQUEST_ERROR && !peer->request_error_sent &&
                        peer->application_phase == RFU_CROSSOVER_PLAYING && type == RFU_CROSSOVER_STATUS) {
                        peer->request_error_sent = 1;
                        peer->command = 0xee; /* reject the transfer before delivering it */
                    } else {
                        rfu_peer_queue_application_reply(peer, kind, type,
                                                         (sent << 8) | (peer->parent_application_word >> 24));
                    }
                }
            }
        }
        if (peer->command == 0x30 && (sent != 1 || peer->child_disconnected))
            peer->command = 0xee;
        ++peer->request_index;
        --peer->request_words;
        return ready;
    }
    if (peer->response_index < peer->response_words)
        return peer->response[peer->response_index++];
    if ((sent >> 16) == 0x9966) {
        uint8_t expected;
        peer->command = sent;
        peer->request_words = sent >> 8;
        peer->request_index = 0;
        expected = rfu_peer_request_length(kind, peer->command);
        if (expected == 0xff || (expected == 0xfe ?
            (peer->request_words == 0 || peer->request_words > 29) : expected != peer->request_words))
            peer->command = 0xee;
        else if (peer->command == 0x24 || peer->command == 0x25)
            peer->parent_frame = 0;
        return ready;
    }
    if (sent == ready && peer->command) {
        uint8_t command = peer->command;
        peer->command = 0;
        peer->response_index = peer->response_words = 0;
        switch (command) {
        case 0x11: { /* signal strength of slot zero */
            int lost_signal = kind == RFU_PEER_CROSSOVER_SIGNAL_LOSS && peer->status_replies;
            if (kind == RFU_PEER_CROSSOVER_RECOVERY && peer->status_replies &&
                peer->zero_strength_replies < RFU_PEER_RECOVERY_ZERO_REPORTS) {
                ++peer->zero_strength_replies;
                lost_signal = 1;
            }
            peer->response[peer->response_words++] =
                rfu_peer_has_child(kind) && !peer->child_disconnected && !lost_signal ? 0xff : 0;
            break;
        }
        case 0x13:
            peer->response[peer->response_words++] = 0x1234;
            break;
        case 0x1a: case 0x1b: /* a single child record with ID 0x2b01 in slot zero */
            if (rfu_peer_has_child(kind) && !peer->child_disconnected)
                peer->response[peer->response_words++] = 0x2b01;
            break;
        case 0x25: case 0x27:
            peer->notification = 1;
            break;
        case 0x26:
            if (!peer->child_disconnected)
                rfu_peer_reply_child_data(peer, kind);
            break;
        case 0x30:
            peer->child_disconnected = 1;
            peer->application_step = RFU_NI_REPLY_IDLE;
            break;
        case 0xee:
            peer->response[peer->response_words++] = 1;
            break;
        }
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
