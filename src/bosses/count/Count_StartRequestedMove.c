#include "global.h"
#include "npc/story_character/state_actor.h"

void CountMove_FacePlayer(struct StateActor *);
void CountMove_FacePlayer8(struct StateActor *);
void CountMove_RiseOrLand(struct StateActor *, int);
void CountMove_Glide(struct StateActor *, int);
void CountMove_Lunge(struct StateActor *, int);
void CountMove_Dash(struct StateActor *, int);
void CountMove_RecoilSlide(struct StateActor *, int);
void CountMove_ChargeSlide(struct StateActor *, int);
void CountMove_Grab(struct StateActor *, int);
void CountMove_SwingLight(struct StateActor *);
void CountMove_SwingHeavy(struct StateActor *);
void CountMove_BatShot(struct StateActor *, int);
void CountMove_ImpactHazard(struct StateActor *, s32);
void CountMove_Vanish(struct StateActor *, int);
void CountMove_Hidden(struct StateActor *);
void CountMove_Reappear(struct StateActor *);
void CountMove_FlashWindup(struct StateActor *, int);
void CountMove_FlashPulse(struct StateActor *, int);
void CountMove_FlashAlternating(struct StateActor *, int);
void CountMove_RouteShot(struct StateActor *, int);
void CountMove_TravelShot(struct StateActor *, int);
void CountMove_HitShrink(struct StateActor *);
void CountMove_HitKnockback(struct StateActor *, int);
void CountMove_HitSway(void *, int);
void CountMove_Defeat(void *);
void CountMove_Absent(struct StateActor *);
void CountMove_Turn(struct StateActor *);
void CountMove_Turn8(struct StateActor *);
void CountMove_ShakeContract(struct StateActor *, int);
void CountMove_ShakeExpand(struct StateActor *, int);
void CountMove_HazardAttack(struct StateActor *, int);
void CountMove_RestPose(struct StateActor *);
void CountMove_ReleasePose(struct StateActor *);
void CountMove_SpecialPose(struct StateActor *);
void CountMove_Anchored(struct StateActor *);
void CountMove_Unmirrored(struct StateActor *);
void CountMove_Blink(struct StateActor *, int);
void CountMove_FlashAlternating2(struct StateActor *, int);
void CountMove_SwarmAttack(struct StateActor *, int);
static void (*sSceneActorEnterActionHandlers[])() = {
    NULL,
    CountMove_FacePlayer,
    CountMove_FacePlayer8,
    CountMove_RiseOrLand,
    CountMove_Glide,
    CountMove_Lunge,
    CountMove_Dash,
    CountMove_RecoilSlide,
    CountMove_ChargeSlide,
    CountMove_Grab,
    CountMove_SwingLight,
    CountMove_SwingHeavy,
    CountMove_BatShot,
    CountMove_ImpactHazard,
    CountMove_Vanish,
    CountMove_Hidden,
    CountMove_Reappear,
    CountMove_FlashWindup,
    CountMove_FlashPulse,
    CountMove_FlashAlternating,
    CountMove_RouteShot,
    CountMove_TravelShot,
    CountMove_HitShrink,
    CountMove_HitKnockback,
    CountMove_HitSway,
    CountMove_Defeat,
    CountMove_Absent,
    CountMove_Turn,
    CountMove_Turn8,
    CountMove_ShakeContract,
    CountMove_ShakeExpand,
    CountMove_HazardAttack,
    CountMove_RestPose,
    CountMove_ReleasePose,
    CountMove_SpecialPose,
    CountMove_Anchored,
    CountMove_Unmirrored,
    CountMove_Blink,
    CountMove_FlashAlternating2,
    CountMove_SwarmAttack,
};

u32 Count_StartRequestedMove(struct StateActor *p)
{
    if ((u8)(p->actionAnimation - 1) > 39)
        return 0;
    SceneActorState_EnterAction(p, sSceneActorEnterActionHandlers[p->actionAnimation],
                                p->actionAnimation);
    return 1;
}
