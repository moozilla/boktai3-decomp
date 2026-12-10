#include "global.h"
#include "link/session/link_session_state.h"

u8 LinkSession_ConsumeStateEntry(struct AreaEffectLinkState *);
void LinkSession_SetState(struct AreaEffectLinkState *, u32, void *);
void SerialLink_InitMultiplayer(void);
s32 Serial_DetectRoleAndEnableInterrupt(void);
void Serial_StopCommunication(void);
void ScriptPanel_WaitForSelectionData(void);
s32 ScriptPanel_PollSelection(struct AreaEffectLinkState *p);

static inline void ScriptPanel_Retry(struct AreaEffectLinkState *p)
{
    p->stateTimer++;
    if (p->stateTimer > 29) {
        u8 *base, *peerState;
        u32 zero;
        LinkSession_SetState(p, 2, ScriptPanel_PollSelection);
        Serial_StopCommunication();
        base = p->peerStates;
        zero = 0;
        peerState = &p->peerStates[1];
        do {
            *peerState-- = zero;
        } while ((s32)peerState >= (s32)base);
    }
}

// confidence=low: starts multiplayer serial, then waits for a role and retries on timeout.
s32 ScriptPanel_PollSelection(struct AreaEffectLinkState *p)
{
    struct AreaEffectLinkState *q = p;
    s32 i;
    s32 role;

    if (LinkSession_ConsumeStateEntry(p)) {
        SerialLink_InitMultiplayer();
        i = 0;
        do {
            p->peerStates[i] = 0;
            p->receivedWords[i] |= 0xFFFF;
        } while (++i <= 1);
        p->requestedMode = 0;
        p->stateTimer = 0;
        return 0;
    }
    if (p->menuElapsed > 19) {
        role = Serial_DetectRoleAndEnableInterrupt();
        if (role >= 0) {
            p->cableRole = role;
            LinkSession_SetState(p, 3, ScriptPanel_WaitForSelectionData);
        } else {
            ScriptPanel_Retry(q);
        }
    }
    return 0;
}
