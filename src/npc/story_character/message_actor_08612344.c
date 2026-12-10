#include "npc/story_character/state_actor.h"

/* Scripted actor kind with state table gSceneCharacterCommandStates: states 0x0E-0x49 are
 * command states that step through a scene-message sequence. */

void SceneCharacter_UpdateIdleState(u32 a, void *);
void SceneCharacter_UpdateStandState(u32 a, void *);
void SceneCharacter_UpdateOneShotActionState(void *unused, void *);
void SceneCharacter_UpdateTurnState(void *unused, void *);
void SceneCharacter_UpdateAlternateOneShotActionState(void *unused, void *);
void SceneCharacter_UpdateStopState(void *unused, void *);
void SceneCharacter_UpdateProximityWaitState(void *, void *);
void SceneCharacter_UpdatePathWaitState(void *, void *);
void SceneCharacter_UpdatePathTurnState(void *, void *);
void SceneCharacter_UpdatePathActionState(void *, void *);
void SceneCharacter_UpdateTargetProximityState(void *, void *);
void SceneCharacter_UpdateTetherReactionState(u8 *a, void *);
void SceneCharacter_UpdatePhaseReactionState(u8 *a, void *);
void SceneCharacter_UpdatePhaseTransitionState(void *, void *);
void SceneCharacter_UpdatePhaseWindowWaitState(void *, void *);
void SceneCharacter_UpdatePathResumeState(void *, void *);
void SceneCharacter_WaitForState0EAndResume(void *ctx, struct StateActor *p);
void SceneCharacter_SetWalkTargetToCurrentPosition(void *ctx, struct StateActor *p);
void MessageActor_StartState0F(void *ctx, struct StateActor *p);
void SceneCharacter_SelectCommandState10(void *ctx, struct StateActor *p);
void SceneCharacter_SelectCommandState11(void *ctx, struct StateActor *p);
void SceneCharacter_SelectCommandState12(void *ctx, struct StateActor *p);
void SceneCharacter_SelectCommandState13(void *ctx, struct StateActor *p);
void SceneCharacter_StartTimedState14(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForTimedState15(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForTimedState16(void *ctx, struct StateActor *p);
void SceneCharacter_StartTimedState17(void *ctx, struct StateActor *p);
void SceneCharacter_StartTimedState18(void *ctx, struct StateActor *p);
void SceneCharacter_StartTimedState19(void *ctx, struct StateActor *p);
void SceneCharacter_StartTimedState1A(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState1B(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState1C(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState1D(void *ctx, struct StateActor *p);
void SceneCharacter_StartState1F(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState20(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState21(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState22AndResume(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState23(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState24AndResume(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState25(void *ctx, struct StateActor *p);
void SceneCharacter_WaitForState26(void *ctx, struct StateActor *p);
void MessageActor_OnState27ReturnToIdle(void *ctx, struct StateActor *p);
void MessageActor_OnState28AdvanceMessage(void *ctx, struct StateActor *p);
void MessageActor_OnState29WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState2AAdvanceAndWait(void *ctx, struct StateActor *p);
void MessageActor_OnState2BAdvanceMessage(void *ctx, struct StateActor *p);
void MessageActor_OnState2CReturnToIdle(void *ctx, struct StateActor *p);
void MessageActor_OnState2DWaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState2EWaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState2FWaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState30WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState31WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState32WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState33WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState34WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState35WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState36WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState37WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState38WaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_OnState39AdvanceMessage(void *ctx, struct StateActor *p);
void MessageActor_OnState3AWaitForCompletion(void *ctx, struct StateActor *p);
void MessageActor_WaitForState3B(void *ctx, struct StateActor *p);
void MessageActor_RepeatState3CInto3D(void *ctx, struct StateActor *p);
void MessageActor_RepeatState3CInto3E(void *ctx, struct StateActor *p);
void MessageActor_WaitForState3C(void *ctx, struct StateActor *p);
void MessageActor_WaitForState3D(void *ctx, struct StateActor *p);
void MessageActor_WaitForState3E(void *ctx, struct StateActor *p);
void MessageActor_WaitForState3F(void *ctx, struct StateActor *p);
void MessageActor_WaitForState40(void *ctx, struct StateActor *p);
void MessageActor_WaitForState41(void *ctx, struct StateActor *p);
void MessageActor_WaitForState42(void *ctx, struct StateActor *p);
void MessageActor_StartState43(void *ctx, struct StateActor *p);
void MessageActor_WaitForState44(void *ctx, struct StateActor *p);
void MessageActor_StartState45(void *ctx, struct StateActor *p);
void MessageActor_WaitForState46(void *ctx, struct StateActor *p);
void MessageActor_StartState47(void *ctx, struct StateActor *p);
void MessageActor_WaitForState48(void *ctx, struct StateActor *p);
void MessageActor_RestoreIdleAfterState49(void *ctx, struct StateActor *p);
void MessageActor_WaitForState4A(void *ctx, struct StateActor *p);
void MessageActor_StartState4B(void *ctx, struct StateActor *p);
void MessageActor_WaitForState4C(void *ctx, struct StateActor *p);
void MessageActor_WaitForState4D(void *ctx, struct StateActor *p);
void MessageActor_WaitForState4E(void *ctx, struct StateActor *p);
void MessageActor_StartState4F(void *ctx, struct StateActor *p);
void MessageActor_WaitForState50(void *ctx, struct StateActor *p);
void MessageActor_WaitForState51(void *ctx, struct StateActor *p);
void MessageActor_WaitForState52(void *ctx, struct StateActor *p);
void MessageActor_WaitForState53(void *ctx, struct StateActor *p);
void MessageActor_WaitForState54(void *ctx, struct StateActor *p);
void MessageActor_WaitForState55(void *ctx, struct StateActor *p);
void MessageActor_WaitForState56(void *ctx, struct StateActor *p);
void MessageActor_WaitForState57(void *ctx, struct StateActor *p);
void MessageActor_WaitForState58(void *ctx, struct StateActor *p);
void MessageActor_WaitForState59(void *ctx, struct StateActor *p);
void MessageActor_WaitForState5A(void *ctx, struct StateActor *p);
void MessageActor_WaitForState5B(void *ctx, struct StateActor *p);
void MessageActor_WaitForState5C(void *ctx, struct StateActor *p);
void MessageActor_WaitForState5D(void *ctx, struct StateActor *p);
void MessageActor_WaitForState5E(void *ctx, struct StateActor *p);
void MessageActor_StartState5F(void *ctx, struct StateActor *p);
void *gSceneCharacterCommandStates[] = {
    SceneCharacter_UpdateIdleState,
    SceneCharacter_UpdateStandState,
    SceneCharacter_UpdateOneShotActionState,
    SceneCharacter_UpdateTurnState,
    SceneCharacter_UpdateAlternateOneShotActionState,
    SceneCharacter_UpdateStopState,
    SceneCharacter_UpdateProximityWaitState,
    SceneCharacter_UpdatePathWaitState,
    SceneCharacter_UpdatePathTurnState,
    SceneCharacter_UpdatePathActionState,
    SceneCharacter_UpdateTargetProximityState,
    SceneCharacter_UpdateTetherReactionState,
    SceneCharacter_UpdatePhaseReactionState,
    SceneCharacter_UpdatePhaseTransitionState,
    SceneCharacter_UpdatePhaseWindowWaitState,
    SceneCharacter_UpdatePathResumeState,
    SceneCharacter_WaitForState0EAndResume,
    SceneCharacter_SetWalkTargetToCurrentPosition,
    MessageActor_StartState0F,
    SceneCharacter_SelectCommandState10,
    SceneCharacter_SelectCommandState11,
    SceneCharacter_SelectCommandState12,
    SceneCharacter_SelectCommandState13,
    SceneCharacter_StartTimedState14,
    SceneCharacter_WaitForTimedState15,
    SceneCharacter_WaitForTimedState16,
    SceneCharacter_StartTimedState17,
    SceneCharacter_StartTimedState18,
    SceneCharacter_StartTimedState19,
    SceneCharacter_StartTimedState1A,
    SceneCharacter_WaitForState1B,
    SceneCharacter_WaitForState1C,
    SceneCharacter_WaitForState1D,
    SceneCharacter_StartState1F,
    SceneCharacter_WaitForState20,
    SceneCharacter_WaitForState21,
    SceneCharacter_WaitForState22AndResume,
    SceneCharacter_WaitForState23,
    SceneCharacter_WaitForState24AndResume,
    SceneCharacter_WaitForState25,
    SceneCharacter_WaitForState26,
    MessageActor_OnState27ReturnToIdle,
    MessageActor_OnState28AdvanceMessage,
    MessageActor_OnState29WaitForCompletion,
    MessageActor_OnState2AAdvanceAndWait,
    MessageActor_OnState2BAdvanceMessage,
    MessageActor_OnState2CReturnToIdle,
    MessageActor_OnState2DWaitForCompletion,
    MessageActor_OnState2EWaitForCompletion,
    MessageActor_OnState2FWaitForCompletion,
    MessageActor_OnState30WaitForCompletion,
    MessageActor_OnState31WaitForCompletion,
    MessageActor_OnState32WaitForCompletion,
    MessageActor_OnState33WaitForCompletion,
    MessageActor_OnState34WaitForCompletion,
    MessageActor_OnState35WaitForCompletion,
    MessageActor_OnState36WaitForCompletion,
    MessageActor_OnState37WaitForCompletion,
    MessageActor_OnState38WaitForCompletion,
    MessageActor_OnState39AdvanceMessage,
    MessageActor_OnState3AWaitForCompletion,
    MessageActor_WaitForState3B,
    MessageActor_RepeatState3CInto3D,
    MessageActor_RepeatState3CInto3E,
    MessageActor_WaitForState3C,
    MessageActor_WaitForState3D,
    MessageActor_WaitForState3E,
    MessageActor_WaitForState3F,
    MessageActor_WaitForState40,
    MessageActor_WaitForState41,
    MessageActor_WaitForState42,
    MessageActor_StartState43,
    MessageActor_WaitForState44,
    MessageActor_StartState45,
    MessageActor_WaitForState46,
    MessageActor_StartState47,
    MessageActor_WaitForState48,
    MessageActor_RestoreIdleAfterState49,
    MessageActor_WaitForState4A,
    MessageActor_StartState4B,
    MessageActor_WaitForState4C,
    MessageActor_WaitForState4D,
    MessageActor_WaitForState4E,
    MessageActor_StartState4F,
    MessageActor_WaitForState50,
    MessageActor_WaitForState51,
    MessageActor_WaitForState52,
    MessageActor_WaitForState53,
    MessageActor_WaitForState54,
    MessageActor_WaitForState55,
    MessageActor_WaitForState56,
    MessageActor_WaitForState57,
    MessageActor_WaitForState58,
    MessageActor_WaitForState59,
    MessageActor_WaitForState5A,
    MessageActor_WaitForState5B,
    MessageActor_WaitForState5C,
    MessageActor_WaitForState5D,
    MessageActor_WaitForState5E,
    MessageActor_StartState5F,
};
void sub_08249240(void *, struct StateActor *, void *); /* _call_via_r2 */
void Actor_OnHiddenIdleUpdate(void);
void SceneMessages_RegisterReceiver(u8 *, u32, u32);
void SceneCharacter_DispatchCommandState(void *ctx, struct StateActor *p);
void SceneCharacter_UpdateCommands(void *ctx, struct StateActor *p);

static inline void StateActor_EnterCommandState(struct StateActor *actor, u8 state)
{
    actor->state = state;
    actor->timer = 0;
    actor->enterCommand = 1;
}

void SceneCharacter_WaitForState0EAndResume(void *ctx, struct StateActor *p)
{
    if (p->enterCommand) {
        p->enterCommand = 0;
        p->done = 0;
        p->nextState = 14;
    }
    if (p->done) {
        StateActor_EnterCommandState(p, 1);
        Trigger_ConsumePending(p->receiver, 1);
    }
    p->timer++;
}

/* Command 0x0E: make the current position the walk target. */
void SceneCharacter_SetWalkTargetToCurrentPosition(void *ctx, struct StateActor *p)
{
    if (p->enterCommand) {
        p->enterCommand = 0;
        p->done = 0;
        p->target = p->position;
        p->nextState = 0xe;
        Trigger_ConsumePending(p->receiver, 1);
    }
    p->timer += 1;
}

STATE_COMMAND_GO_TIMED(SceneCharacter_StartTimedState14, 0x14)
STATE_COMMAND_WAIT_TIMED(SceneCharacter_WaitForTimedState15, 0x15)
STATE_COMMAND_WAIT_TIMED(SceneCharacter_WaitForTimedState16, 0x16)
STATE_COMMAND_GO_TIMED(SceneCharacter_StartTimedState17, 0x17)
STATE_COMMAND_GO_TIMED(SceneCharacter_StartTimedState18, 0x18)
STATE_COMMAND_GO_TIMED(SceneCharacter_StartTimedState19, 0x19)
STATE_COMMAND_GO_TIMED(SceneCharacter_StartTimedState1A, 0x1a)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState1B, 0x1b)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState1C, 0x1c)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState1D, 0x1d)
STATE_COMMAND_GO(SceneCharacter_StartState1F, 0x1f)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState20, 0x20)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState21, 0x21)
STATE_COMMAND_RESTART(SceneCharacter_WaitForState22AndResume, 0x22)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState23, 0x23)
STATE_COMMAND_RESTART(SceneCharacter_WaitForState24AndResume, 0x24)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState25, 0x25)
STATE_COMMAND_WAIT(SceneCharacter_WaitForState26, 0x26)
STATE_COMMAND_RESTART(MessageActor_OnState27ReturnToIdle, 0x27)
STATE_COMMAND_GO(MessageActor_OnState28AdvanceMessage, 0x28)
STATE_COMMAND_WAIT(MessageActor_OnState29WaitForCompletion, 0x29)
void MessageActor_OnState2AAdvanceAndWait(void *ctx, struct StateActor *p)
{
    if (p->enterCommand) {
        p->enterCommand = 0;
        p->done = 0;
        p->nextState = 0x2a;
        Trigger_ConsumePending(p->receiver, 1);
    }
    if (p->done)
        Trigger_ConsumePending(p->receiver, 1);
}

STATE_COMMAND_GO(MessageActor_OnState2BAdvanceMessage, 0x2b)
STATE_COMMAND_RESTART(MessageActor_OnState2CReturnToIdle, 0x2c)
STATE_COMMAND_WAIT(MessageActor_OnState2DWaitForCompletion, 0x2d)
STATE_COMMAND_WAIT(MessageActor_OnState2EWaitForCompletion, 0x2e)
STATE_COMMAND_WAIT(MessageActor_OnState2FWaitForCompletion, 0x2f)
STATE_COMMAND_WAIT(MessageActor_OnState30WaitForCompletion, 0x30)
STATE_COMMAND_WAIT(MessageActor_OnState31WaitForCompletion, 0x31)
STATE_COMMAND_WAIT(MessageActor_OnState32WaitForCompletion, 0x32)
STATE_COMMAND_WAIT(MessageActor_OnState33WaitForCompletion, 0x33)
STATE_COMMAND_WAIT(MessageActor_OnState34WaitForCompletion, 0x34)
STATE_COMMAND_WAIT(MessageActor_OnState35WaitForCompletion, 0x35)
STATE_COMMAND_WAIT(MessageActor_OnState36WaitForCompletion, 0x36)
STATE_COMMAND_WAIT(MessageActor_OnState37WaitForCompletion, 0x37)
STATE_COMMAND_WAIT(MessageActor_OnState38WaitForCompletion, 0x38)
STATE_COMMAND_GO(MessageActor_OnState39AdvanceMessage, 0x39)
STATE_COMMAND_WAIT(MessageActor_OnState3AWaitForCompletion, 0x3a)
STATE_COMMAND_WAIT(MessageActor_WaitForState3B, 0x3b)
STATE_COMMAND_REPEAT(MessageActor_RepeatState3CInto3D, 0x3c, 0x3d)
STATE_COMMAND_REPEAT(MessageActor_RepeatState3CInto3E, 0x3c, 0x3e)
STATE_COMMAND_WAIT(MessageActor_WaitForState3C, 0x3c)
STATE_COMMAND_WAIT(MessageActor_WaitForState3D, 0x3d)
STATE_COMMAND_WAIT(MessageActor_WaitForState3E, 0x3e)
STATE_COMMAND_WAIT(MessageActor_WaitForState3F, 0x3f)
STATE_COMMAND_WAIT(MessageActor_WaitForState40, 0x40)
STATE_COMMAND_WAIT(MessageActor_WaitForState41, 0x41)
STATE_COMMAND_WAIT(MessageActor_WaitForState42, 0x42)
STATE_COMMAND_GO(MessageActor_StartState43, 0x43)
STATE_COMMAND_WAIT(MessageActor_WaitForState44, 0x44)
STATE_COMMAND_GO(MessageActor_StartState45, 0x45)
STATE_COMMAND_WAIT(MessageActor_WaitForState46, 0x46)
STATE_COMMAND_GO(MessageActor_StartState47, 0x47)
STATE_COMMAND_WAIT(MessageActor_WaitForState48, 0x48)
/* Last command: hand the actor back to its idle callback. */
void MessageActor_RestoreIdleAfterState49(void *ctx, struct StateActor *p)
{
    if (p->enterCommand) {
        p->enterCommand = 0;
        p->done = 0;
        p->nextState = 0x49;
    }
    if (p->done) {
        void (*next)(void);
        Trigger_ConsumePending(p->receiver, 1);
        StateActor_EnterCommandState(p, 0);
        next = Actor_OnHiddenIdleUpdate;
        p->prevState = 1;
        p->stateCallback.raw = next;
        p->stateFrame = 0;
        p->enter = 1;
        p->phase = 0;
    }
}
STATE_COMMAND_WAIT(MessageActor_WaitForState4A, 0x4a)
STATE_COMMAND_GO(MessageActor_StartState4B, 0x4b)
STATE_COMMAND_WAIT(MessageActor_WaitForState4C, 0x4c)
STATE_COMMAND_WAIT(MessageActor_WaitForState4D, 0x4d)
STATE_COMMAND_WAIT(MessageActor_WaitForState4E, 0x4e)
STATE_COMMAND_GO(MessageActor_StartState4F, 0x4f)
STATE_COMMAND_WAIT(MessageActor_WaitForState50, 0x50)
STATE_COMMAND_WAIT(MessageActor_WaitForState51, 0x51)
STATE_COMMAND_WAIT(MessageActor_WaitForState52, 0x52)
STATE_COMMAND_WAIT(MessageActor_WaitForState53, 0x53)
STATE_COMMAND_WAIT(MessageActor_WaitForState54, 0x54)
STATE_COMMAND_WAIT(MessageActor_WaitForState55, 0x55)
STATE_COMMAND_WAIT(MessageActor_WaitForState56, 0x56)
STATE_COMMAND_WAIT(MessageActor_WaitForState57, 0x57)
STATE_COMMAND_WAIT(MessageActor_WaitForState58, 0x58)
STATE_COMMAND_WAIT(MessageActor_WaitForState59, 0x59)
STATE_COMMAND_WAIT(MessageActor_WaitForState5A, 0x5a)
STATE_COMMAND_WAIT(MessageActor_WaitForState5B, 0x5b)
STATE_COMMAND_WAIT(MessageActor_WaitForState5C, 0x5c)
STATE_COMMAND_WAIT(MessageActor_WaitForState5D, 0x5d)
STATE_COMMAND_WAIT(MessageActor_WaitForState5E, 0x5e)
STATE_COMMAND_GO(MessageActor_StartState5F, 0x5f)
STATE_COMMAND_GO(MessageActor_StartState0F, 0x0f)
STATE_COMMAND_GO(SceneCharacter_SelectCommandState10, 0x10)
STATE_COMMAND_GO(SceneCharacter_SelectCommandState11, 0x11)
STATE_COMMAND_GO(SceneCharacter_SelectCommandState12, 0x12)
STATE_COMMAND_GO(SceneCharacter_SelectCommandState13, 0x13)
void SceneCharacter_DispatchCommandState(void *ctx, struct StateActor *p)
{
    sub_08249240(ctx, p, gSceneCharacterCommandStates[p->state]);
}

void SceneCharacter_UpdateCommands(void *ctx, struct StateActor *p)
{
    SceneCharacter_DispatchCommandState(ctx, p);
}

s32 SceneCharacter_OnCommandUpdate(void *ctx, struct StateActor *p)
{
    SceneCharacter_UpdateCommands(ctx, p);
    return 0;
}

void SceneCharacter_RegisterMessageReceiver(struct StateActor *p, u32 id)
{
    u32 buf[4];
    SceneMessages_RegisterReceiver(p->receiver, id, 5);
}
