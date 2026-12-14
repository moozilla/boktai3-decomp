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
void SceneCharacter_CommandMoveToPosition(void *ctx, struct StateActor *p);
void SceneCharacter_SetWalkTargetToCurrentPosition(void *ctx, struct StateActor *p);
void SceneCharacter_CommandIdleTalkable(void *ctx, struct StateActor *p);
void SceneCharacter_CommandFaceSceneTarget(void *ctx, struct StateActor *p);
void SceneCharacter_CommandContinuousBlink(void *ctx, struct StateActor *p);
void SceneCharacter_CommandSlowingBlink(void *ctx, struct StateActor *p);
void SceneCharacter_CommandAcceleratingBlink(void *ctx, struct StateActor *p);
void Carmilla_CommandStartGesture(void *ctx, struct StateActor *p);
void Carmilla_CommandGestureOnce(void *ctx, struct StateActor *p);
void Carmilla_CommandGestureSequence(void *ctx, struct StateActor *p);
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
void Trinity_CommandTurnToLook(void *ctx, struct StateActor *p);
void Trinity_CommandHoldLook(void *ctx, struct StateActor *p);
void Trinity_CommandTalkGesture(void *ctx, struct StateActor *p);
void Trinity_CommandDrawWhip(void *ctx, struct StateActor *p);
void Trinity_CommandRunToTarget(void *ctx, struct StateActor *p);
void Trinity_CommandCrackWhip(void *ctx, struct StateActor *p);
void Trinity_CommandFallOnBackside(void *ctx, struct StateActor *p);
void Trinity_CommandKnockedDown(void *ctx, struct StateActor *p);
void Trinity_CommandRecoverFromFall(void *ctx, struct StateActor *p);
void Trinity_CommandFallAndLand(void *ctx, struct StateActor *p);
void Trinity_CommandFallAndComeTo(void *ctx, struct StateActor *p);
void Trinity_CommandFallFromSky(void *ctx, struct StateActor *p);
void Trinity_CommandLandFromFall(void *ctx, struct StateActor *p);
void Trinity_CommandComeTo(void *ctx, struct StateActor *p);
void Trinity_CommandStandUp(void *ctx, struct StateActor *p);
void Trinity_CommandCrouchBriefly(void *ctx, struct StateActor *p);
void Trinity_CommandCrouch(void *ctx, struct StateActor *p);
void Trinity_CommandWave(void *ctx, struct StateActor *p);
void Trinity_CommandHoldChart(void *ctx, struct StateActor *p);
void Trinity_CommandRaiseChart(void *ctx, struct StateActor *p);
void Trinity_CommandShowChart(void *ctx, struct StateActor *p);
void Trinity_CommandLowerChart(void *ctx, struct StateActor *p);
void Trinity_CommandRaiseSunOrb(void *ctx, struct StateActor *p);
void Trinity_CommandDriftUp(void *ctx, struct StateActor *p);
void Trinity_CommandAscendInLight(void *ctx, struct StateActor *p);
void Trinity_CommandLieFallen(void *ctx, struct StateActor *p);
void TrinityBound_CommandStartStruggle(void *ctx, struct StateActor *p);
void TrinityBound_CommandStruggleOnce(void *ctx, struct StateActor *p);
void TrinityBound_CommandRunSequence(void *ctx, struct StateActor *p);
void TrinityBound_CommandDropToGround(void *ctx, struct StateActor *p);
void PhantomSabata_CommandHoverBob(void *ctx, struct StateActor *p);
void PhantomSabata_CommandLandOnTerrain(void *ctx, struct StateActor *p);
void PhantomSabata_CommandSwingScarf(void *ctx, struct StateActor *p);
void PhantomSabata_CommandDisperse(void *ctx, struct StateActor *p);
void PhantomSabata_CommandFacingGesture(void *ctx, struct StateActor *p);
void PhantomSabata_CommandHoldFrontPose(void *ctx, struct StateActor *p);
void PhantomSabata_CommandPulsePalette(void *ctx, struct StateActor *p);
void PhantomSabata_CommandPulsePaletteAlternate(void *ctx, struct StateActor *p);
void PhantomSabata_CommandMoveToTarget(void *ctx, struct StateActor *p);
void PhantomSabata_CommandDissolveIntoOrb(void *ctx, struct StateActor *p);
void PhantomSabata_CommandStandFront(void *ctx, struct StateActor *p);
void PhantomSabata_CommandTurnAside(void *ctx, struct StateActor *p);
void PhantomSabata_CommandSwingScarfDelayed(void *ctx, struct StateActor *p);
void PhantomSabata_CommandSpin(void *ctx, struct StateActor *p);
void MessageActor_WaitForState5D(void *ctx, struct StateActor *p);
void MessageActor_WaitForState5E(void *ctx, struct StateActor *p);
void SceneCharacter_CommandStartWalkAnimation(void *ctx, struct StateActor *p);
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
    SceneCharacter_CommandMoveToPosition,
    SceneCharacter_SetWalkTargetToCurrentPosition,
    SceneCharacter_CommandIdleTalkable,
    SceneCharacter_CommandFaceSceneTarget,
    SceneCharacter_CommandContinuousBlink,
    SceneCharacter_CommandSlowingBlink,
    SceneCharacter_CommandAcceleratingBlink,
    Carmilla_CommandStartGesture,
    Carmilla_CommandGestureOnce,
    Carmilla_CommandGestureSequence,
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
    Trinity_CommandTurnToLook,
    Trinity_CommandHoldLook,
    Trinity_CommandTalkGesture,
    Trinity_CommandDrawWhip,
    Trinity_CommandRunToTarget,
    Trinity_CommandCrackWhip,
    Trinity_CommandFallOnBackside,
    Trinity_CommandKnockedDown,
    Trinity_CommandRecoverFromFall,
    Trinity_CommandFallAndLand,
    Trinity_CommandFallAndComeTo,
    Trinity_CommandFallFromSky,
    Trinity_CommandLandFromFall,
    Trinity_CommandComeTo,
    Trinity_CommandStandUp,
    Trinity_CommandCrouchBriefly,
    Trinity_CommandCrouch,
    Trinity_CommandWave,
    Trinity_CommandHoldChart,
    Trinity_CommandRaiseChart,
    Trinity_CommandShowChart,
    Trinity_CommandLowerChart,
    Trinity_CommandRaiseSunOrb,
    Trinity_CommandDriftUp,
    Trinity_CommandAscendInLight,
    Trinity_CommandLieFallen,
    TrinityBound_CommandStartStruggle,
    TrinityBound_CommandStruggleOnce,
    TrinityBound_CommandRunSequence,
    TrinityBound_CommandDropToGround,
    PhantomSabata_CommandHoverBob,
    PhantomSabata_CommandLandOnTerrain,
    PhantomSabata_CommandSwingScarf,
    PhantomSabata_CommandDisperse,
    PhantomSabata_CommandFacingGesture,
    PhantomSabata_CommandHoldFrontPose,
    PhantomSabata_CommandPulsePalette,
    PhantomSabata_CommandPulsePaletteAlternate,
    PhantomSabata_CommandMoveToTarget,
    PhantomSabata_CommandDissolveIntoOrb,
    PhantomSabata_CommandStandFront,
    PhantomSabata_CommandTurnAside,
    PhantomSabata_CommandSwingScarfDelayed,
    PhantomSabata_CommandSpin,
    MessageActor_WaitForState5D,
    MessageActor_WaitForState5E,
    SceneCharacter_CommandStartWalkAnimation,
};
void sub_08249240(void *, struct StateActor *, void *); /* _call_via_r2 */
void Actor_OnHiddenIdleUpdate(void);
void SceneMessages_RegisterReceiver(u8 *, u32, u32);
void SceneCharacter_DispatchCommandState(void *ctx, struct StateActor *p);
void SceneCharacter_UpdateCommands(void *ctx, struct StateActor *p);

void SceneCharacter_CommandMoveToPosition(void *ctx, struct StateActor *p)
{
    if (p->enterCommand) {
        p->enterCommand = 0;
        p->done = 0;
        p->nextState = 14;
    }
    if (p->done) {
        SceneActorState_EnterCommand(p, 1);
        Trigger_ConsumePending(p->receiver, 1);
    }
    p->timer += 1;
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

STATE_COMMAND_GO_TIMED(Carmilla_CommandStartGesture, 0x14)
STATE_COMMAND_WAIT_TIMED(Carmilla_CommandGestureOnce, 0x15)
STATE_COMMAND_WAIT_TIMED(Carmilla_CommandGestureSequence, 0x16)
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
STATE_COMMAND_WAIT(Trinity_CommandTurnToLook, 0x33)
STATE_COMMAND_WAIT(Trinity_CommandHoldLook, 0x34)
STATE_COMMAND_WAIT(Trinity_CommandTalkGesture, 0x35)
STATE_COMMAND_WAIT(Trinity_CommandDrawWhip, 0x36)
STATE_COMMAND_WAIT(Trinity_CommandRunToTarget, 0x37)
STATE_COMMAND_WAIT(Trinity_CommandCrackWhip, 0x38)
STATE_COMMAND_GO(Trinity_CommandFallOnBackside, 0x39)
STATE_COMMAND_WAIT(Trinity_CommandKnockedDown, 0x3a)
STATE_COMMAND_WAIT(Trinity_CommandRecoverFromFall, 0x3b)
STATE_COMMAND_REPEAT(Trinity_CommandFallAndLand, 0x3c, 0x3d)
STATE_COMMAND_REPEAT(Trinity_CommandFallAndComeTo, 0x3c, 0x3e)
STATE_COMMAND_WAIT(Trinity_CommandFallFromSky, 0x3c)
STATE_COMMAND_WAIT(Trinity_CommandLandFromFall, 0x3d)
STATE_COMMAND_WAIT(Trinity_CommandComeTo, 0x3e)
STATE_COMMAND_WAIT(Trinity_CommandStandUp, 0x3f)
STATE_COMMAND_WAIT(Trinity_CommandCrouchBriefly, 0x40)
STATE_COMMAND_WAIT(Trinity_CommandCrouch, 0x41)
STATE_COMMAND_WAIT(Trinity_CommandWave, 0x42)
STATE_COMMAND_GO(Trinity_CommandHoldChart, 0x43)
STATE_COMMAND_WAIT(Trinity_CommandRaiseChart, 0x44)
STATE_COMMAND_GO(Trinity_CommandShowChart, 0x45)
STATE_COMMAND_WAIT(Trinity_CommandLowerChart, 0x46)
STATE_COMMAND_GO(Trinity_CommandRaiseSunOrb, 0x47)
STATE_COMMAND_WAIT(Trinity_CommandDriftUp, 0x48)
/* Last command: hand the actor back to its idle callback. */
void Trinity_CommandAscendInLight(void *ctx, struct StateActor *p)
{
    if (p->enterCommand) {
        p->enterCommand = 0;
        p->done = 0;
        p->nextState = 0x49;
    }
    if (p->done) {
        void (*next)(void);
        Trigger_ConsumePending(p->receiver, 1);
        SceneActorState_EnterCommand(p, 0);
        next = Actor_OnHiddenIdleUpdate;
        p->prevState = 1;
        p->stateCallback.raw = next;
        p->stateFrame = 0;
        p->enter = 1;
        p->phase = 0;
    }
}
STATE_COMMAND_WAIT(Trinity_CommandLieFallen, 0x4a)
STATE_COMMAND_GO(TrinityBound_CommandStartStruggle, 0x4b)
STATE_COMMAND_WAIT(TrinityBound_CommandStruggleOnce, 0x4c)
STATE_COMMAND_WAIT(TrinityBound_CommandRunSequence, 0x4d)
STATE_COMMAND_WAIT(TrinityBound_CommandDropToGround, 0x4e)
STATE_COMMAND_GO(PhantomSabata_CommandHoverBob, 0x4f)
STATE_COMMAND_WAIT(PhantomSabata_CommandLandOnTerrain, 0x50)
STATE_COMMAND_WAIT(PhantomSabata_CommandSwingScarf, 0x51)
STATE_COMMAND_WAIT(PhantomSabata_CommandDisperse, 0x52)
STATE_COMMAND_WAIT(PhantomSabata_CommandFacingGesture, 0x53)
STATE_COMMAND_WAIT(PhantomSabata_CommandHoldFrontPose, 0x54)
STATE_COMMAND_WAIT(PhantomSabata_CommandPulsePalette, 0x55)
STATE_COMMAND_WAIT(PhantomSabata_CommandPulsePaletteAlternate, 0x56)
STATE_COMMAND_WAIT(PhantomSabata_CommandMoveToTarget, 0x57)
STATE_COMMAND_WAIT(PhantomSabata_CommandDissolveIntoOrb, 0x58)
STATE_COMMAND_WAIT(PhantomSabata_CommandStandFront, 0x59)
STATE_COMMAND_WAIT(PhantomSabata_CommandTurnAside, 0x5a)
STATE_COMMAND_WAIT(PhantomSabata_CommandSwingScarfDelayed, 0x5b)
STATE_COMMAND_WAIT(PhantomSabata_CommandSpin, 0x5c)
STATE_COMMAND_WAIT(MessageActor_WaitForState5D, 0x5d)
STATE_COMMAND_WAIT(MessageActor_WaitForState5E, 0x5e)
STATE_COMMAND_GO(SceneCharacter_CommandStartWalkAnimation, 0x5f)
STATE_COMMAND_GO(SceneCharacter_CommandIdleTalkable, 0x0f)
STATE_COMMAND_GO(SceneCharacter_CommandFaceSceneTarget, 0x10)
STATE_COMMAND_GO(SceneCharacter_CommandContinuousBlink, 0x11)
STATE_COMMAND_GO(SceneCharacter_CommandSlowingBlink, 0x12)
STATE_COMMAND_GO(SceneCharacter_CommandAcceleratingBlink, 0x13)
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
