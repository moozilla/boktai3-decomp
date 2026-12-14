#include "bosses/hresvelgr/hresvelgr_travel.h"

void DamageNumberDisplay_Show(void *, int, int, void *, void *, int);
void Hresvelgr_MoveCollisionReaction(void *);
void Hresvelgr_UpdateFlaggedMotionBurst(void *);
void Hresvelgr_PlayDefeatSequence(void *);

int Hresvelgr_BeginDamageReaction(struct HresvelgrTravelActor *p, int kind, int damage)
{
    struct ContactPosition size;
    switch (kind) {
        case 0:
            if (damage > 0) {
                size.x = 32;
                size.y = 0;
                size.z = 32;
                DamageNumberDisplay_Show(&p->bodyColliders[0], damage, 0, &p->base.body.position,
                                         &size, 1);
            }
            p->savedPhase = p->base.actionPhase;
            Hresvelgr_StartAction(p, 1, 0, 3);
            Hresvelgr_StartReaction(p, Hresvelgr_MoveCollisionReaction, 0x24);
            break;
        case 2:
            Hresvelgr_StartAction(p, 1, 0, 4);
            Hresvelgr_StartReaction(p, Hresvelgr_UpdateFlaggedMotionBurst, 0x25);
            break;
        case 1:
            Hresvelgr_StartAction(p, 1, 0, 5);
            Hresvelgr_StartReaction(p, Hresvelgr_PlayDefeatSequence, 0x26);
            break;
    }
    return 1;
}
