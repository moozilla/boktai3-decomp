#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void Ratatosk_CommandStand(void *);
void Ratatosk_CommandIdle(void *);
void Ratatosk_CommandIdleEightWay(void *);
void Ratatosk_CommandStretch(void *);
void Ratatosk_CommandDash(struct Ratatosk *p);
void Ratatosk_CommandKnockback(void *);
void Ratatosk_CommandDefeat(void *);
void Ratatosk_CommandPose(void *);
void Ratatosk_CommandLash(void *);
void Ratatosk_CommandRaiseRing(void *);
void Ratatosk_CommandTwirlThenIdle(void *);
void Ratatosk_CommandGesture(void *);
void Ratatosk_CommandPoseVariant(void *);
void Ratatosk_CommandVanishThenStand(void *);
void Ratatosk_CommandAppearThenIdle(void *);
void Ratatosk_CommandTwirl(void *);
void Ratatosk_CommandFadeShakeThenIdle(void *);
void Ratatosk_CommandShakeThenStand(void *);
void Ratatosk_CommandChakramPose(void *);
void Ratatosk_CommandHurtPose(void *);
void Ratatosk_CommandChakramPoseShort(void *);
void Ratatosk_CommandWhipSpin(void *);
void Ratatosk_CommandTurn(void *);
static void *sRatatoskScriptedStateHandlers[] = {
    Ratatosk_CommandStand,
    Ratatosk_CommandIdle,
    Ratatosk_CommandIdleEightWay,
    Ratatosk_CommandStretch,
    Ratatosk_CommandDash,
    Ratatosk_CommandKnockback,
    Ratatosk_CommandDefeat,
    Ratatosk_CommandPose,
    Ratatosk_CommandLash,
    Ratatosk_CommandRaiseRing,
    Ratatosk_CommandTwirlThenIdle,
    Ratatosk_CommandGesture,
    Ratatosk_CommandPoseVariant,
    Ratatosk_CommandVanishThenStand,
    Ratatosk_CommandAppearThenIdle,
    Ratatosk_CommandTwirl,
    Ratatosk_CommandFadeShakeThenIdle,
    Ratatosk_CommandShakeThenStand,
    Ratatosk_CommandChakramPose,
    Ratatosk_CommandHurtPose,
    Ratatosk_CommandChakramPoseShort,
    Ratatosk_CommandWhipSpin,
    Ratatosk_CommandTurn,
};
void Ratatosk_UpdateScriptedState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, sRatatoskScriptedStateHandlers[p->base.actionPhase]);
}
