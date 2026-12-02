#ifndef GUARD_MONSTERS_POPBUD_POPBUD_PLAYBACK_H
#define GUARD_MONSTERS_POPBUD_POPBUD_PLAYBACK_H
#include "engine/video/display_animation.h"
#include "scene/collision/contact_collider.h"
#include "player/cutscene/player_cue_sequence.h"
#include "engine/task.h"
#include "scene/collision/contact_swarm.h"
struct PinkSpineState {
    struct Task task;
    u32 age;
    struct ContactPosition initialPosition;
    struct ContactSwarmSprite sprite;
    struct ContactSwarmGraphics graphics;
    struct ContactCollider collider;
    u8 body[0x48];
    void *update;
    struct DisplaySequenceState sequence;
    s32 nearRadiusSquared;
    s32 farRadiusSquared;
    s16 projectilePower;
    s16 projectileKnockback;
    s16 projectileImmunity;
    s16 attackEntryDelay;
    s16 flashTimer;
    s16 projectileSpeed;
    s16 pendingDamage;
    s16 f132;
    s16 defeated;
    s16 health;
    s16 f138;
    s16 initiallyDefeated;
    s16 f13C;
    s16 f13E;
    void *f140;
    u32 f144;
    u32 hitContactFlags;
    u32 f14C;
    u32 f150;
    u32 f154;
    u32 f158;
    void *animationResource;
};
typedef char PinkSpineStateSizeCheck[sizeof(struct PinkSpineState) == 0x160 ? 1 : -1];

u32 ProjectileEmitter_EmitAttackFrame(struct PinkSpineState *p);
void Combat_SpawnDirectionalProjectile(struct PinkSpineState *emitter, u8 direction);

static inline void Popbud_ProjectileOrigin(struct ContactPosition *position,
                                              const struct PinkSpineState *owner)
{
    *position = owner->sprite.position;
    position->y += 0x80;
}

static inline u32 Popbud_StepAnimation(struct PinkSpineState *owner)
{
    return PlayerCue_StepSequenceEnded(&owner->sprite, &owner->sequence);
}

#endif
