#ifndef GUARD_LINK_SESSION_STATE_H
#define GUARD_LINK_SESSION_STATE_H
#include "global.h"
#include "link/session/link_player_configuration.h"
/* Observed link-session cache, identity of byte values remains provisional. */
/* Resource selector 0811C67C reads two 0x40-byte views starting at 0x120.
 * These overlap the session data and later exchange fields. */
struct AreaEffectLinkResourceSlot {
    u8 unknown0[0x22];
    u16 element;
    u8 unknown24[0x1C];
};
/* View of the data block at AreaEffectLinkState::sessionData that reaches past it. */
struct LinkSessionData {
    u8 unknown0[0x84];
    s8 playerKinds[5];
};
/* One exchanged record. The session data starts with ours, then one per participant. */
enum { LINK_EXCHANGE_SUN_PHASE_OFFSET = 0x3D };

struct LinkExchangeRecord {
    u8 name[0x20];
    u16 time;
    u16 party;
    s32 bestScores[5];
    u8 unknown38[5];
    u8 sunPhase; /* 0x3D */
    u16 crc;
};

enum { LINK_CONFIRMATION_TIMEOUT_FRAMES = 180 };

struct AreaEffectLinkState {
    u8 unknown0[0x10]; /* RuntimeTask header */
    u16 taskId;
    u8 unknown12[2];
    u8 taskPriority; /* 0x14 */
    u8 unknown15;
    u8 taskPersistent; /* 0x16 */
    u8 unknown17;
    s16 localPlayer;
    u16 participantCount; /* 0x1A */
    u8 unknown1C;
    u8 cableRole;    /* 0x1D: 0 for the parent, 1 for a child */
    u8 finished;      /* 0x1E: the session task is killed after this frame */
    u8 lostFrames;    /* 0x1F: consecutive frames without a packet */
    u8 shutdownState; /* 0x20: state when shutdown began */
    u8 readyPhase; /* 0x21 */
    u8 stateEntered; /* 0x22 */
    u8 menuEvent;  /* 0x23; session menu callbacks */
    s8 menuChoice; /* 0x24 */
    u8 unknown25[2];
    u8 acknowledgeFrames; /* 0x27: delays the acknowledgement word */
    u8 startQueued; /* 0x28: confidence=low */
    u8 acknowledgeActive; /* 0x29: confidence=low */
    u8 confirmReady;      /* 0x2A: confidence=low */
    u8 unknown2B;
    u8 menuInputLocked; /* 0x2C: link panel disables exit input when set */
    u8 startCountdown;  /* 0x2D: confidence=low */
    u16 stateTimer;     /* 0x2E: confidence=low */
    u32 menuElapsed;    /* 0x30 */
    u16 menuSelection;  /* 0x34 */
    u8 unknown36[8];
    u16 requestedMode; /* 0x3E */
    u16 *selection;    /* 0x40; packed mode in bits 10-13 */
    s32 sendResult; /* 0x44 */
    s32 playerSlot;   /* 0x48: negative while there is no packet for us */
    u8 selectionPage; /* 0x4C */
    u8 previousSelectionPage;
    u8 sendBit;     /* 0x4E */
    u8 receiveBit;  /* 0x4F */
    u8 receiveBits; /* 0x50 */
    u8 disconnectWindowOpened; /* 0x51 */
    u8 unknown52; /* 0x52: set when the timed message starts */
    u8 unavailable;      /* 0x53 */
    u8 selectionBits[8]; /* 0x54: two pages of four participants */
    u8 playerValues[4];
    u16 playerValueSum; /* +0x60: sum of selection bytes multiplied by four, 081381CC. */
    u16 value;
    u8 peerStates[4];     /* 0x64: confidence=low */
    u16 receivedWords[4]; /* 0x68 */
    u8 readyFrames[2]; /* 0x70: confidence=low */
    u8 unknown72[2];
    u8 missedFrames[2]; /* 0x74: confidence=low */
    u8 unknown76[2];
    u8 disconnectHudRefreshed; /* 0x78 */
    u8 unknown79;
    u16 sendByteIndex; /* 0x7A: next byte to send in a sequence */
    u16 receivedByteCounts[4]; /* +0x7C: per-participant assembly cursors, 08138300. */
    s16 actorValues[4];        /* 0x84: drawn on the link lobby panel; confidence=low */
    s16 menuResults[2]; /* 0x8C: selected local result in 081100A0 */
    u8 unknown90[4];
    u32 energyConsumed; /* 0x94: ability energy spent this session; confidence=low */
    u8 unknown98[0x18];
    void (*stateCallback)(void); /* 0xB0 */
    void (*menuCallback)(void); /* 0xB4 */
    s32 menuTextWindow;         /* 0xB8 */
    u32 unknownBC;
    u32 unknownC0;
    u32 acknowledgeScript; /* 0xC4 */
    u32 readyScript; /* 0xC8 */
    u32 shutdownScript; /* 0xCC */
    u32 confirmScript; /* 0xD0 */
    u32 unknownD4;
    const u8 *disconnectMessageScript; /* 0xD8 */
    u8 unknownDC[4];
    u8 sessionData[0x84]; /* 0xE0 */
    s8 playerKinds[5];    /* 0x164 */
    u8 unknown169[3];
    u16 counters[4];          /* 0x16C */
    u16 alternateCounters[1]; /* 0x174; indexed extent unknown */
    u8 unknown176[0x1A0 - 0x176];
    u8 outgoingPayload[0x20]; /* 0x1A0 */
    union {
        struct {
            u32 outgoingChecksum;     /* 0x1C0 */
            u8 incomingPayload[0x48]; /* 0x1C4; observed stride 0x24 */
            u8 exchangeValue[2];      /* 0x20C: [0] is the chosen selection */
            u16 exchangeText;         /* 0x20E */
            u8 outgoingChoices[4];    /* 0x210 */
            u8 incomingChoices[4];    /* 0x214 */
            u8 unknown218[0x234 - 0x218];
            u16 unknown234[2];
            u16 unknown238[2];
            u32 emptySelectionScript; /* 0x23C */
            u32 selectionScript;      /* 0x240 */
            u32 menuEventScript;      /* 0x244 */
            u8 unknown248[4];
            u32 recordTicks[2];            /* 0x24C: each player's time, in frames; confidence=low */
            const u8 *choiceMessageScript; /* 0x254 */
            u8 *choiceStringRef; /* 0x258: first string in the choice list */
            const u8 *menuMessageScript; /* 0x25C */
            u32 unknown260[0x20]; /* [0] and [1] are cleared when the timed message starts */
            u32 positionScript; /* 0x2E0 */
        } menu;
        struct LinkPlayerConfiguration players[4];
    } configuration;
};
/* 0x020004B4 */
extern struct AreaEffectLinkState *gLinkSession;

static inline s32 LinkSession_GetLocalPlayer(void)
{
    if (!gLinkSession)
        return -1;
    return gLinkSession->localPlayer;
}

#endif
