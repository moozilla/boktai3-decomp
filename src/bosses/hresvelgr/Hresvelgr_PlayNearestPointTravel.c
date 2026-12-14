#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_GetTravelTarget(struct HresvelgrTravelActor *, struct ContactPosition *);
s32 Hresvelgr_SetTargetPosition(struct HresvelgrTravelActor *, struct ContactPosition *);
void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);
void Sound_PlaySong(u32);
int Hresvelgr_UpdateTravel(struct HresvelgrTravelActor *);
#ifdef UBFIX
int Path_SnapToNearestPoint(struct ContactPosition *, struct ContactPosition *, int, int);
#else
int Path_SnapToNearestPoint(struct ContactPosition *, struct ContactPosition *, int);
#endif
void Hresvelgr_PlayNearestPointTravel(struct HresvelgrTravelActor *body)
{
    struct HresvelgrTravelActor *actor = body;
    struct ContactPosition target, nearest;
    Hresvelgr_SetFlags(body, 0x200040);
    if (body->base.actionChanged) {
        body->base.actionChanged = 0;
        Hresvelgr_GetTravelTarget(body, &target);
#ifdef UBFIX
        // r3 is left over from Hresvelgr_GetTravelTarget; Path_SnapToNearestPoint never reads it
        if (Path_SnapToNearestPoint(&nearest, &target, 0, 0) < 0) {
#else
        if (Path_SnapToNearestPoint(&nearest, &target, 0) < 0) {
#endif
            body->base.actionFinished = 1;
            return;
        }
        Hresvelgr_SetTargetPosition(body, &nearest);
        Hresvelgr_SetAnimation(body, &body->animation, &body->animationData, 0, 1, 0);
    }
    if (!(u8)Callback_InvokeActor(body, body->base.actionTryUpdate)) {
        if (body->base.animationFinished)
            Sound_PlaySong(0x3d9);
        if (Hresvelgr_UpdateTravel(actor) || body->base.callbackFrame > 128) {
            body->base.actionFinished = 1;
        }
    }
}
