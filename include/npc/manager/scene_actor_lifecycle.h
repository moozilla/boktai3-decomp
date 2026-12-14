#ifndef GUARD_SCENE_ACTOR_LIFECYCLE_H
#define GUARD_SCENE_ACTOR_LIFECYCLE_H

#include "engine/engine.h"
#include "player/player.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/scene_body_api.h"
#include "engine/video/display_animation_api.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/actor/scene_event_types.h"

struct SceneActorResourceEntry {
    u16 type;
    u8 variant, sound;
    union {
        void *data;
        s8 footstepFrames[4];
    } payload;
};
struct SceneActorAnimationEntry {
    u8 kind;
    s8 stride;
    u16 animation;
};
/* The display wrapper overlays a sprite resource or a keyframe resource header. */
struct SceneActorSequenceResource {
    u8 unknown0[6];
    u16 paletteIndex;
    u8 unknown8[4];
    const void *paletteData;
    u8 unknown10[0xC];
};
struct SceneActorSequenceDisplay {
    u32 kind, index;
    u8 variant, flags, finished, unknownB;
    struct SceneActorSequenceResource resource;
    struct DisplaySequenceSprite sprite;
    struct DisplaySequenceState sequence;
    void *sequenceResource;
    u8 unknown68[0xC];
    const void *keyframeTileSource;
    u8 unknown78[0x14];
    struct DisplayPosition *position;
    u32 *displayFlags;
};
struct SceneActorKeyframeDisplay {
    u32 kind, index;
    u8 variant, flags, finished, unknownB;
    u32 resourceHeader[8];
    struct DisplayKeyframeState keyframes;
    u8 unknown68[0xC];
    const void *keyframeTileSource;
    u8 unknown78[0x14];
    struct DisplayPosition *position;
    u32 *displayFlags;
};
union SceneActorDisplay {
    struct DisplayAnimation common;
    struct SceneActorSequenceDisplay sequence;
    struct SceneActorKeyframeDisplay keyframe;
};
/* Both shadow kinds reserve this block; the callbacks choose its interpretation. */
struct SceneActorShadow {
    u8 state[0x6C];
};
struct SceneActorPositionLink {
    u16 id, unknown2;
    struct ContactPosition *position;
};
struct SceneActorParameters {
    u32 values[4];
};
/* The navigation functions (Terrain_ApplyBlocked, ProximityVolume_TranslateBounds) take this as
 * a whole; it has the 0x24-byte layout of struct NavMeshRoute (include/scene/terrain/nav_mesh.h),
 * whose names for the two points (destination, waypoint) are as provisional as these. */
struct SceneActorNavigationProbe {
    u8 unknown0[0xC];
    struct ContactPosition current;
    u8 unknown14[8];
    struct ContactPosition target;
};

/* Phantom Sabata's particle pool, palette fade and float (kind SCENE_CHARACTER_PHANTOM_SABATA);
 * Carmilla (SCENE_CHARACTER_CARMILLA) uses the fade members. Only code that has checked one of
 * those two kinds reads it (SceneCharacter_PlaceFromScript, _UpdateDisplay, _OnDestroy). */
struct SceneCharacterEffects {
    u32 particleHandle;
    u16 orbId;
    s16 tag; /* 1: hovering (Phantom Sabata: placement -i 6/7, command 103); see SceneCharacter_SetBodyHeight */
    struct ContactPosition orbOrigin;
    s16 fadeMode, fadeCounter;
    u32 bankB, bankA; /* palette banks the fade blends between */
};

/* Trinity's drop-in and sun-orb work (kind SCENE_CHARACTER_TRINITY). */
struct SceneCharacterTrinityWork {
    u16 unknown0;
    s16 dropHeight; /* height above the floor while she drops in: 300 at the start, 8 less a frame */
    u32 orb;        /* the sun orb she raises (Trinity_RaiseSunOrb) */
};

/* Kuro's jump, arc and attachment work (src/npc/kuro). */
struct KuroMoveWork {
    u16 animationGroup; /* 0 or 1, from Kuro's two creators: offsets its animation entries */
    u16 unknown2, phase, entered;
    u32 ticks;
    s16 velocity;
    u16 duration;
    u16 startX, startY, startZ;
    u16 attachmentEnabled; /* cutscene commands 37-41 (Kuro_DispatchCutsceneCommands) set 0 or 1 */
    void *attachment;
    s32 paletteBlendFrames;
};

/* 0x20 bytes each family uses its own way: the scene characters' Phantom Sabata and Carmilla
 * (`effects`), Trinity and bound Trinity (`trinity`), and Kuro (`kuro`). Every reader first
 * checks the kind or runs only in that family's motion table, so the views never meet on one
 * object. */
union SceneActorWork {
    struct SceneCharacterEffects effects;
    struct SceneCharacterTrinityWork trinity;
    struct KuroMoveWork kuro;
    u8 bytes[0x20];
};
union SceneActorInteraction {
    s8 cues[4];
    struct {
        u8 firstDirection, secondDirection, turnRate, turnState;
    } turning;
};
enum {
    SCENE_ACTOR_PACKETS_PER_BUFFER = 8,
    SCENE_ACTOR_PACKET_ARGUMENTS = 8
};

struct SceneActorPacket {
    u16 id;
    u8 kind, trigger;
    u16 reserved;
    u8 command, count;
    u16 args[SCENE_ACTOR_PACKET_ARGUMENTS];
    u8 unknown18[0x28];
};
enum SceneActorShadowConfig {
    SCENE_ACTOR_SHADOW_MAX_HEIGHT = 2000,
    SCENE_ACTOR_SHADOW_MIN_HEIGHT = 400,
    SCENE_ACTOR_SHADOW_HEIGHT_SHIFT = 2,
    SCENE_ACTOR_SHADOW_NEAR_SHIFT = 4,
    SCENE_ACTOR_SHADOW_CALLER_CONTROLLED = 1,
    SCENE_ACTOR_SHADOW_GRAPHICS = 0x1C1B
};

/* One scene actor: the object Actor_Allocate hands out from the manager's pool (0x384 bytes).
 * The manager (src/npc/manager) runs the shared parts; the scene characters
 * (src/npc/story_character), Otenko and Kuro add their own command and motion tables.
 *
 * Two state machines run side by side. `state` indexes the command table: a command waits for a
 * cutscene message, asks for a motion by writing `requestedMotion`, and waits for `finished`.
 * The owner's state-change callback (`query`) then starts that motion: `motion` takes the
 * number, `motionCallback` its handler, and `animationEntered` tells the handler to start. */
struct SceneActor {
    u8 active, kind, stage, stageEntered;
    u8 state;           /* command state */
    u8 requestedMotion; /* motion the current command asks for; 0 = none */
    u8 motion;          /* motion now playing */
    u8 finished;        /* the motion has finished; the command may continue */
    u8 commandEntered, animationEntered, flashing, enabled;
    u8 unknownC[2];
    u16 flags;
    u32 stateFrame; /* frames since the motion started */
    u32 ticks;      /* frames since the command started */
    u8 animationPhase, facing4, facing8;
    u8 targetAngle; /* heading the actor turns or walks toward */
    u16 defaultPaletteBank, paletteBank;
    union SceneActorWork work;
    u32 script;
    struct SceneActorParameters parameters;
    struct ContactPosition target;
    struct SceneActorBody body;
    struct SceneActorPositionLink positionLink;
    u8 unknownAC[0x28];
    union SceneActorDisplay drawable;
    struct SceneMessageReceiver receiver;
    struct SceneActorRouteCursor route;
    struct SceneActorNavigationProbe probe;
    u16 workPalette[16]; /* palette Phantom Sabata blends in place (SceneCharacter_PlaceFromScript) */
    u8 modeA, modeB;
    u16 modeValue;
    u8 routeProgress, hasDestination, motionRegistered;
    s8 routeId;
    s16 radiusA, radiusB;
    int radiusA32, radiusB32, radiusASquared, radiusBSquared;
    int speed, speedSquared; /* distance per walking step (script -M, cutscene walk and run) */
    u16 routeMode, pointWait, routePoint;
    u8 soundEnabled, routeStepFinished, shadowKind, savedAngle;
    u8 registered, controlled;
    int targetInterruptRange, targetProximityRange;
    u8 probeReady, savedAnimationAngle, nodeFacing, savedState;
    int interactionRange;
    u8 unknown22C[4];
    u8 hasParameters, paramA, paramB, paramC, paramD, unknown235;
    u16 cooldown;
    union SceneActorInteraction interaction;
    struct ContactPosition destination;
    struct SceneActorShadow shadow;
    u8 unknown2B0[8];
    const struct SceneActorAnimationEntry *animationEntries;
    const struct SceneActorResourceEntry *resourceEntry;
    void *attachment;
    u32 effectKind;
    s16 timer, duration;
    void (*motionCallback)(void *, struct SceneActor *, u32 frame);
    void (*callbacks[4])(void *, struct SceneActor *);
    void (*destroy)(void *, struct SceneActor *);
    int (*query)(struct SceneActor *); /* scene characters: start the requested motion */
    struct SceneActor *next, *previous;
    u8 unknown2F0[0x94];
};

typedef char SceneActorSizeCheck[sizeof(struct SceneActor) == 0x384 ? 1 : -1];

/* Per-frame actor flags: callbacks[2] clears them (StoryCharacter_OnUpdateState and the
 * scene character's update) and the motion sets the ones it wants every frame. */
enum SceneActorFlag {
    SCENE_ACTOR_FLAG_HIDDEN = 0x100,       /* the drawable and shadow are hidden this frame (blinks) */
    SCENE_ACTOR_FLAG_NO_SHADOW = 0x200,
    SCENE_ACTOR_FLAG_FREE_HEIGHT = 0x400,  /* Actor_UpdateMovementAnimationAndEffects keeps y off the terrain */
    SCENE_ACTOR_FLAG_TALKABLE = 0x800,     /* the nearest talkable actor with a script shows a cue; A runs it */
    SCENE_ACTOR_FLAG_SOLID = 0x1000,       /* Actor_EmitTowardNearbyActors pushes bodies out to 100 units */
    SCENE_ACTOR_FLAG_NO_TALK_CUE = 0x2000  /* talkable, but no cue over the head */
};

static inline void SceneActor_SetFlags(struct SceneActor *actor, u32 mask)
{
    actor->flags |= mask;
}

static inline u32 SceneActor_TestFlags(struct SceneActor *actor, u32 mask)
{
    return actor->flags & mask;
}
struct SceneActorManager {
    struct Task task;
    u32 ticks;
    struct SceneActor *head;
    u8 minuteChanged, previousMinute, hour, minute, weather;
    u8 unknown25[3];
    u32 buffer, count[2];
    struct SceneActorPacket packets[2][SCENE_ACTOR_PACKETS_PER_BUFFER];
    struct ContactPosition *target;
    struct Player *player;
};

void *Actor_FindResourceData(int, int);
const struct SceneActorResourceEntry *Actor_FindResourceEntry(int, int);
int Actor_InitResources(void *, struct SceneActor *, int, int);
void Actor_LinkToManager(struct SceneActorManager *, struct SceneActor *);
void Actor_UnlinkFromManager(struct SceneActorManager *, struct SceneActor *);
struct SceneActor *Actor_FindById(struct SceneActorManager *, int);
struct SceneActor *Actor_Allocate(int, int);
int Actor_InitMotion(struct SceneActor *, int, const struct ContactPosition *, int);
int Actor_InitDrawable(struct SceneActor *, int, int, int, int);
int Actor_InitShadow(struct SceneActor *, int, int, int, int);
u32 Actor_DestroyShadow(struct SceneActor *);
u32 Actor_DisableShadow(struct SceneActor *);
u32 Actor_EnableShadow(struct SceneActor *);
int Actor_RegisterMotion(struct SceneActor *);
int Actor_UnregisterMotion(struct SceneActor *);
u32 Actor_SetPaletteBank(struct SceneActor *, u32);
u32 Actor_SetDefaultPaletteBank(struct SceneActor *, int);
s32 Actor_ResetPaletteBank(struct SceneActor *);
int Actor_Destroy(struct SceneActor *);
int Actor_RunCallbacks(void *, struct SceneActor *);

int SceneBody_SetPositionLink(void *, void *);
void SceneBody_SetKeyframeDisplay(void *, void *);
void SceneBody_Unregister(void *);
int DisplayAnimation_SetPriority(void *, int);
void Shadow_Initialize(void *, int, int, int);
void Shadow_Destroy(void *);
void ScaledShadow_Initialize(void *, int, int, int, int, int, int, int, int, int, int);
void ScaledShadow_SetGraphic(void *, int, int);
void ScaledShadow_Enable(void *);
void ScaledShadow_Disable(void *);
void ScaledShadow_Destroy(void *);
int TerrainOverlay_QueueAddActor(void *);
void TerrainOverlay_QueueRemoveActor(void *);

#endif
