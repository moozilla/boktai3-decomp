#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_UpdateBitten(void *, s32);
void Vanargand_UpdateKnockback(void *, s32);
void Vanargand_UpdateHitLeap(void *, s32);
void DamageNumberDisplay_ShowWithDefaultScale(void *, s32, s32, void *, s32);
static inline void SetState(struct VanargandPairAttack *p, void (*callback)(void *, s32), s32 id)
{
    p->base.actionState = id;
    p->base.actionCallback = callback;
    p->base.callbackFrame = 0;
    p->base.actionChanged = 1;
    p->base.reactionPhase = 0;
    p->base.reactionTimer = 0;
}
/* The body's target-registry callback (base.damageCallback), called by SceneActors_ApplyDamage
 * when the player's Dark Fang acts on the body (Player_UpdateGrabMotion, PlayerGrab_Hit):
 * kind 0 a bite that left the body alive (health already reduced), 1 a bite that killed it,
 * 2 the release. */
s32 Vanargand_OnDamage(struct VanargandPairAttack *p, s32 kind, s32 damage)
{
    switch (kind) {
        case 0:
            if (damage > 0)
                DamageNumberDisplay_ShowWithDefaultScale(&p->damageSource, damage, 0,
                                                         &p->head.animation.position, 1);
            Vanargand_StartAction(p, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_BITTEN);
            SetState(p, Vanargand_UpdateBitten, 24);
            break;
        case 2:
            Vanargand_StartAction(p, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_KNOCKBACK);
            SetState(p, Vanargand_UpdateKnockback, 25);
            break;
        case 1:
            p->base.health = 0;
            Vanargand_StartAction(p, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_DEFEAT);
            SetState(p, Vanargand_UpdateHitLeap, 20);
            break;
    }
    return 1;
}
