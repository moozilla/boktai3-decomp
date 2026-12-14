#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
u32 gHresvelgrHealthyBehaviors[6] = {
    HRESVELGR_BEHAVIOR_HOVER_UNTIL_FACING, HRESVELGR_BEHAVIOR_TRAVEL_VOLLEY,
    HRESVELGR_BEHAVIOR_TETHER_SEQUENCE,    HRESVELGR_BEHAVIOR_TRAVEL_BURST_SEQUENCE,
    HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,  HRESVELGR_BEHAVIOR_TRAVEL_VOLLEY,
};
static u32 sHresvelgrWoundedBehaviors[8] = {
    HRESVELGR_BEHAVIOR_HOVER_UNTIL_FACING, HRESVELGR_BEHAVIOR_REPEATED_CHARGE,
    HRESVELGR_BEHAVIOR_TETHER_SEQUENCE,    HRESVELGR_BEHAVIOR_OPENING_ATTACK_CYCLE,
    HRESVELGR_BEHAVIOR_HOVER_UNTIL_FACING, HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,
    HRESVELGR_BEHAVIOR_TERRAIN_MANEUVER,   HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,
};
static u32 sHresvelgrHealthyAfterFlinchBehaviors[4] = {
    HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,
    HRESVELGR_BEHAVIOR_TETHER_SEQUENCE,
    HRESVELGR_BEHAVIOR_ASCENT_BARRAGE,
    HRESVELGR_BEHAVIOR_REPEATED_CHARGE,
};
static u32 sHresvelgrWoundedAfterFlinchBehaviors[8] = {
    HRESVELGR_BEHAVIOR_HAZARD_VISIT,       HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,
    HRESVELGR_BEHAVIOR_TETHER_SEQUENCE,    HRESVELGR_BEHAVIOR_ATTACK_CYCLE,
    HRESVELGR_BEHAVIOR_HOVER_UNTIL_FACING, HRESVELGR_BEHAVIOR_REPEATED_TRAVEL_VOLLEY,
    HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,  HRESVELGR_BEHAVIOR_ASCENT_BARRAGE,
};
/* When a behavior finishes, start the next one from the current table. Below half health the
 * wounded table takes over; a behavior that ends while recoveryFrames still counts (60 frames
 * after a flinch) switches to that table's post-flinch list for one pass. */
void Hresvelgr_SelectNextBehavior(struct HresvelgrTravelActor *p)
{
    struct HresvelgrTravelActor *q = p;
    u32 next;
    if (!p->behaviorFinished)
        return;
    if (!p->behaviorIndex)
        p->flinchDamage = 0;
    switch (p->behaviorTable) {
        case HRESVELGR_TABLE_HEALTHY: {
            u32 next;
            if (p->behaviorIndex <= 4)
                next = p->behaviorIndex + 1;
            else
                next = 0;
            q->behaviorIndex = next;
            if (q->recoveryFrames) {
                q->behaviorTable = HRESVELGR_TABLE_HEALTHY_AFTER_FLINCH;
                q->behaviorIndex = 0;
                p->base.actionPhase = sHresvelgrHealthyAfterFlinchBehaviors[0];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            } else if (p->base.health < (p->base.maxHealth >> 1)) {
                q->behaviorTable = HRESVELGR_TABLE_WOUNDED;
                q->behaviorIndex = 0;
                p->base.actionPhase = sHresvelgrWoundedBehaviors[0];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            } else {
                p->base.actionPhase = gHresvelgrHealthyBehaviors[q->behaviorIndex];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            }
            break;
        }
        case HRESVELGR_TABLE_WOUNDED:
            if (p->recoveryFrames) {
                p->behaviorTable = HRESVELGR_TABLE_WOUNDED_AFTER_FLINCH;
                p->behaviorIndex = 0;
                p->base.actionPhase = sHresvelgrWoundedAfterFlinchBehaviors[0];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            } else {
                if (p->behaviorIndex <= 6)
                    next = p->behaviorIndex + 1;
                else
                    next = 0;
                q->behaviorIndex = next;
                p->base.actionPhase = sHresvelgrWoundedBehaviors[q->behaviorIndex];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            }
            break;
        case HRESVELGR_TABLE_HEALTHY_AFTER_FLINCH:
            if (p->behaviorIndex + 1 > 3U) {
                p->behaviorTable = HRESVELGR_TABLE_HEALTHY;
                p->behaviorIndex = 0;
                p->base.actionPhase = gHresvelgrHealthyBehaviors[0];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            } else {
                p->behaviorIndex++;
                p->base.actionPhase = sHresvelgrHealthyAfterFlinchBehaviors[p->behaviorIndex];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            }
            break;
        case HRESVELGR_TABLE_WOUNDED_AFTER_FLINCH:
            if (p->behaviorIndex + 1 > 7U) {
                p->behaviorTable = HRESVELGR_TABLE_WOUNDED;
                p->behaviorIndex = 0;
                p->base.actionPhase = sHresvelgrWoundedBehaviors[0];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            } else {
                p->behaviorIndex++;
                p->base.actionPhase = sHresvelgrWoundedAfterFlinchBehaviors[p->behaviorIndex];
                p->base.actionTimer = 0;
                p->base.actionEnter = 1;
            }
            break;
    }
}
