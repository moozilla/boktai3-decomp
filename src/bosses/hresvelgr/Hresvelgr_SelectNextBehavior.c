#include "global.h"
#include "bosses/hresvelgr/offset_actor_layout.h"
u32 gHresvelgrHealthyBehaviors[6] = {0, 2, 7, 3, 1, 2};
static u32 sHresvelgrWoundedBehaviors[8] = {0, 8, 7, 9, 0, 1, 4, 1};
static u32 sHresvelgrHealthyContactBehaviors[4] = {1, 7, 6, 8};
static u32 sHresvelgrWoundedContactBehaviors[8] = {0xB, 1, 7, 0xA, 0, 5, 1, 6};
// confidence=low: advances behavior tables on completed actions, with health and contact transitions.
void Hresvelgr_SelectNextBehavior(struct OffsetActor *p)
{
    struct OffsetActor *q = p;
    u32 next;
    if (!p->ready)
        return;
    if (!p->index)
        p->response = 0;
    switch (p->phase) {
        case 0: {
            u32 next;
            if (p->index <= 4)
                next = p->index + 1;
            else
                next = 0;
            q->index = next;
            if (q->contact) {
                q->phase = 2;
                q->index = 0;
                p->behavior = sHresvelgrHealthyContactBehaviors[0];
                p->behaviorTick = 0;
                p->pending = 1;
            } else if (p->health < (p->maxHealth >> 1)) {
                q->phase = 1;
                q->index = 0;
                p->behavior = sHresvelgrWoundedBehaviors[0];
                p->behaviorTick = 0;
                p->pending = 1;
            } else {
                p->behavior = gHresvelgrHealthyBehaviors[q->index];
                p->behaviorTick = 0;
                p->pending = 1;
            }
            break;
        }
        case 1:
            if (p->contact) {
                p->phase = 3;
                p->index = 0;
                p->behavior = sHresvelgrWoundedContactBehaviors[0];
                p->behaviorTick = 0;
                p->pending = 1;
            } else {
                if (p->index <= 6)
                    next = p->index + 1;
                else
                    next = 0;
                q->index = next;
                p->behavior = sHresvelgrWoundedBehaviors[q->index];
                p->behaviorTick = 0;
                p->pending = 1;
            }
            break;
        case 2:
            if (p->index + 1 > 3U) {
                p->phase = 0;
                p->index = 0;
                p->behavior = gHresvelgrHealthyBehaviors[0];
                p->behaviorTick = 0;
                p->pending = 1;
            } else {
                p->index++;
                p->behavior = sHresvelgrHealthyContactBehaviors[p->index];
                p->behaviorTick = 0;
                p->pending = 1;
            }
            break;
        case 3:
            if (p->index + 1 > 7U) {
                p->phase = 1;
                p->index = 0;
                p->behavior = sHresvelgrWoundedBehaviors[0];
                p->behaviorTick = 0;
                p->pending = 1;
            } else {
                p->index++;
                p->behavior = sHresvelgrWoundedContactBehaviors[p->index];
                p->behaviorTick = 0;
                p->pending = 1;
            }
            break;
    }
}
