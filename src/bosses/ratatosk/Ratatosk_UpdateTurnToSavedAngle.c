#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "bosses/ratatosk/ratatosk_facing.h"
// Plays the directional animation and turns the body 8 units per frame toward savedAngle; finishes within 7
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
static inline void SetFacing(struct Ratatosk *p, int angle)
{
    RATATOSK_SET_FACING(p, angle);
}

void Ratatosk_UpdateTurnToSavedAngle(struct Ratatosk *p)
{
    struct Ratatosk *p2 = p;
    struct SceneActorBody *body = &p->body;
    if (p->actionChanged) {
        p->actionChanged = 0;
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 0, 1, 1, 4);
    } else {
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 0, 1, 1, 1);
    }
    Ratatosk_SetFlags(p2, 0xc);
    if ((u8)Callback_InvokeActor(p2, p2->actionReset) == 0) {
        int difference = (s8)(body->direction - p2->savedAngle);
        int distance = difference;
        if (distance < 0)
            distance = -distance;
        if (distance <= 7) {
            SetFacing(p2, p2->savedAngle);
            p2->actionFinished = 1;
        } else {
            int angle;
            if (difference < 0)
                angle = body->direction + 8;
            else
                angle = body->direction - 8;
            SetFacing(p2, angle);
        }
        p->scaleX = 0;
        p->scaleZ = 0;
        p->scaleMode = 0;
    }
}
