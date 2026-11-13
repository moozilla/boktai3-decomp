#ifndef GUARD_PLAYER_BURST_H
#define GUARD_PLAYER_BURST_H
#include "player_orbit_effect.h"
#include "contact_swarm.h"
#include "monster_particle_random.h"

struct ActorDebris {
    struct Task task;
    struct ContactSwarmGraphics graphics;
    struct ContactSwarmSprite sprite;
    u32 flags;
    s32 compactFrame;
    u32 frame;
    const u8 *heading;
    const u8 *flip;
    struct PlayerOrbitDrawable *animation;
};
typedef char ActorDebrisSizeCheck[sizeof(struct ActorDebris) == 0x78 ? 1 : -1];
struct RandomCursorBits { u32 index : 10; };

void PlayerBurst_UpdateShutdown(struct PlayerOrbitEffect *);
s32 PlayerBurst_Update(struct PlayerOrbitEffect *);
s32 PlayerBurst_Destroy(struct PlayerOrbitEffect *);
void PlayerTransition_LoadAnimation(struct PlayerOrbitEffect *);
void PlayerTransition_InitCollider(struct PlayerOrbitEffect *);
void PlayerBurst_InitializeParticles(struct PlayerOrbitEffect *);
s32 PlayerStatEffect_Initialize(struct PlayerOrbitEffect *, struct Player *);
void PlayerOrbitEffect_UpdateParticles(struct PlayerOrbitEffect *);
void PlayerOrbitEffect_UpdateIntro(struct PlayerOrbitEffect *);
s32 FrameDisplay_GetCompactFrameIndex(struct ActorDebris *);
void FrameDisplay_UpdateSprite(struct ActorDebris *);
s32 ActorDebris_Update(struct ActorDebris *);
s32 ActorDebris_Destroy(struct ActorDebris *);
s32 ActorDebris_Init(struct ActorDebris *, struct PlayerOrbitDrawable *, const u8 *, const u8 *);
void Widget_InitLinked(void *, void *, s32, s32, s32, s32, s32, void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void ParticleSprite_Initialize(void *, void *, s32);
void Effect_SetOrigin(void *, s32, s32);
void Effect_SetPalette(void *, s32);
void Sprite_ApplyAnimation(void *, void *);
s32 Div(s32, s32);
#endif
