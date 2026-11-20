// Compile for ARM to read the game's 32-bit object layout on a 64-bit host.
#include "game_state.h"
#include "ghoul.h"
#include "player.h"
#include "projectile_config.h"
#include "scene_actor_registry.h"

#define FIELD(name, type, field) const unsigned name = __builtin_offsetof(struct type, field)
#define SIZE(name, type) const unsigned name = sizeof(struct type)

FIELD(Game_scene, GameState, unk5A4);
FIELD(Game_solar, GameState, unk876);
FIELD(Game_flags, GameState, flags868);
FIELD(Player_position, Player, position);
FIELD(Player_facing, Player, facing);
FIELD(Node_next, SceneActorRegistryNode, next);
FIELD(Node_actor, SceneActorRegistryNode, actor);
FIELD(Actor_id, RoomActor, body.id);
FIELD(Actor_position, RoomActor, body.position);
FIELD(Actor_motion, RoomActor, body.motion);
FIELD(Actor_heading, RoomActor, body.direction);
FIELD(Actor_health, RoomActor, health);
FIELD(Actor_category, RoomActor, category);
FIELD(Actor_destroy, RoomActor, destroy);
FIELD(Actor_state, RoomActor, state2A8);
FIELD(Actor_phase, RoomActor, phase2A9);
FIELD(Actor_behavior, RoomActor, behavior2AA);
FIELD(Actor_frame, RoomActor, frameCounter);
FIELD(Actor_flags, RoomActor, behaviorFlags);
FIELD(Actor_hit_lock, RoomActor, hitLockTimer);
FIELD(Actor_reaction, RoomActor, reactionFlags);
FIELD(Actor_previous_position, RoomActor, previousPosition);
FIELD(Ghoul_disc_cooldown, Ghoul, discCooldown);
FIELD(Ghoul_throw_count, Ghoul, throwCount);
FIELD(Projectile_heading, Task4E01Params, direction);
FIELD(Projectile_speed, Task4E01Params, speed);
FIELD(Projectile_lifetime, Task4E01Params, lifetime);
FIELD(Projectile_damage, Task4E01Params, damage);
FIELD(Manager_mask, TimedEffectManager, activeMask);
FIELD(Manager_entries, TimedEffectManager, entries);
FIELD(Entry_params, Task4E01Projectile, params);
FIELD(Entry_position, Task4E01Projectile, sprite.position);
SIZE(Entry_size, Task4E01Projectile);
SIZE(Projectile_size, Task4E01Params);
