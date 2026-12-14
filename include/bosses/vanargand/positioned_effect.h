#ifndef GUARD_POSITIONED_EFFECT_H
#define GUARD_POSITIONED_EFFECT_H
#include "engine/engine.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "effects/projectiles/contact_swarm_sprite.h"
struct PositionedPackedVector {
    u32 x : 16, y : 16, z : 16;
};
struct PositionedParticleOffset {
    u32 x : 16, y : 16, z : 16, pad : 16;
};
void PositionedEffect_OnAttackContact(void);
void PositionedEffect_ReceiveContact(struct ContactCollider *, struct ContactCollider *,
                                     struct VanargandPairAttack *);
void PositionedEffect_InitContactCollider(struct VanargandPairAttack *);
void PositionedEffect_InitAttackCollider(struct VanargandPairAttack *);
void PositionedEffect_InitRadialAttackColliders(struct VanargandPairAttack *);
void PositionedEffect_EmitParticles(struct VanargandPairAttack *);
void Vanargand_RunUnusedHook(void);
void Debug_TestIsometricProjection(void);
void ScreenPalette_ProjectPosition(u32, struct ContactPosition *, s32, s32);
void ScreenPalette_ProjectPositionAt88(struct VanargandBackdrop *);
void PositionedEffect_UpdateVectors(struct VanargandHeadSprite *);
void PositionedEffect_InterpolateArcNodes(struct PositionedArc *);
void PositionedEffect_SetHalfScaleCoordinates(struct VanargandBackdrop *,
                                              struct ContactPosition *);
void PositionedEffect_UpdateOscillatingCoordinates(struct VanargandPairAttack *, s32);
#endif
