#ifndef GUARD_ACTOR_MARKER_H
#define GUARD_ACTOR_MARKER_H
#include "monsters/armor/scene_combat_actor.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/collision/contact_position.h"
struct ActorMarkerEffectPosition {
    u32 x : 16, y : 16, z : 16, pad : 16;
};

extern const u16 gActorMarkerRingEffectOffsets[][4];

extern struct ContactPosition gActorMarkerRingSparkSpread;

extern const u16 gActorMarkerIndexedEffectOffsets[][10][4];

extern struct ContactPosition gActorMarkerIndexedSparkSpread;

struct ActorMarkerFragmentOffset {
    s16 x, y, z, pad;
};

extern const struct ActorMarkerFragmentOffset gActorMarkerFragmentOffsets[18];
s32 Mod(s32, s32);
s32 Math_Atan2(s32, s32);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void ActorMarker_InitFacingSprite(struct SceneCombatActor *);
void ActorMarker_InitBouncingParticles(struct SceneCombatActor *);
void Sound_PlaySongChecked(u32);
#endif
