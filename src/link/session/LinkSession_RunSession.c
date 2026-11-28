#include "global.h"
#include "engine/engine.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "engine/runtime.h"
#include "scene/areas/area_effect_link.h"
#include "engine/engine_pause_flags.h"

s32 Serial_ReceivePacket(u16 *);
s32 SerialLink_QueueSendWord(u32);
void SerialLink_StartTransferIfIdle(void);
void LinkSession_BeginShutdown(struct AreaEffectLinkState *, void (*)(void));
void ScriptPanel_OpenTextWindow(void);
void System_ShutdownAndSoftReset(void);

static inline u8 LinkSession_FinishIfRequested(struct AreaEffectLinkState *p)
{
    gLinkSessionStep = 14;
    if (p->finished) {
        Task_Kill(p);
        if (p->unknown1C == 0) {
            gLinkSessionStep = 15;
            System_ShutdownAndSoftReset();
        } else {
            u32 cb = p->shutdownScript;
            if (cb) {
                gLinkSessionStep = 16;
                Script_Call(cb, 0);
            } else {
                gLinkSessionStep = 17;
                System_ShutdownAndSoftReset();
            }
        }
        return 1;
    }
    return 0;
}

u32 LinkSession_RunSession(struct AreaEffectLinkState *p)
{
    struct AreaEffectLinkState *q = p;
    gLinkSessionStep = 0;
    if (p->unknown1C > 4)
        gSceneDialogActive = 1;
    gLinkSessionStep = 1;
    if (p->unknown1C > 2) {
        u32 st;
        p->playerSlot = Serial_ReceivePacket(p->selection);
        gLinkSessionStep = 2;
        p->sendResult = SerialLink_QueueSendWord(p->requestedMode);
        gLinkSessionStep = 3;
        st = p->unknown1C;
        if (st > 4) {
            if (gLinkSession && gLinkSession->localPlayer == 0 && st != 0x19 && st != 0x1b)
                SerialLink_StartTransferIfIdle();
        } else if (p->exchangeBusy == 0 && st != 0x19 && st != 0x1b)
            SerialLink_StartTransferIfIdle();
        gLinkSessionStep = 4;
    }
    gLinkSessionStep = 5;
    {
        u32 st = q->unknown1C;
        if (st > 4 && st != 0x19 && st != 0x1b && st != 0x1c) {
            gLinkSessionStep = 6;
            if (q->playerSlot == -3) {
                if (st != 0xb)
                    Engine_SetPauseFlags(1);
                gLinkSessionStep = 8;
                if (q->lostFrames <= 0xfe) {
                    q->lostFrames++;
                    if (st > 4 && q->lostFrames > 0xe && gSceneTransitionActive == 0)
                        LinkSession_BeginShutdown(q, ScriptPanel_OpenTextWindow);
                }
                gLinkSessionStep = 9;
                return 0;
            }
            Engine_ClearPauseFlags(1);
            q->lostFrames = 0;
            gLinkSessionStep = 10;
        }
    }
    gLinkSessionStep = 12;
    Callback_InvokeActor(p, q->stateCallback);
    q->menuElapsed++;
    if (!LinkSession_FinishIfRequested(p))
        gLinkSessionStep = 18;
    return 0;
}
