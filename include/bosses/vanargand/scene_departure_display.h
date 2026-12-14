#ifndef GUARD_SCENE_DEPARTURE_DISPLAY_H
#define GUARD_SCENE_DEPARTURE_DISPLAY_H

#include "player/cutscene/player_cue_sequence.h"
#include "link/wireless/scene_pool.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/packed_contact_vector.h"
#include "scene/actor/scene_event_dispatch.h"
#include "ui/hud/damage_number_display.h"
#include "bosses/state_actor_action_entry.h"
#include "engine/task.h"
#include "scene/actor/scene_actor_components.h"

/* Screen offsets of the head's foreground sprite from the actor's screen position. */
#define DEPARTURE_FOREGROUND_X 42
#define DEPARTURE_FOREGROUND_Y 74

struct DepartureDrawable {
    struct ContactSwarmSprite sprite;
    struct DisplaySequenceState sequence;
    u32 sequenceId;
    s32 ended;
    u32 mode;
};

/* The Vanargand head: a task (VanargandHead_Create: Task_Create(8, 0x630)) that is also scene
 * actor slot 7 (VanargandHead_InitFromScript), laid out like the body (struct
 * VanargandPairAttack) up to 0x174. */
struct DepartureActor {
    struct Task task;
    u8 unused18[0x48 - 0x18]; /* no reader known; on the body nothing writes these bytes */
    struct SceneActorBody body; /* 0x48: SceneActors_Initialize -> SceneBody_Init. */
    s32 stateTimer;
    s16 health;
    u8 unknown96[6];
    u32 actorFlags;
    u8 unknownA0[2], phase, unknownA3;
    s32 phaseTimer;
    u8 unknownA8[4], state, substate, statePhase, finished, stateEntered, entered;
    u8 unknownB2, motionMode, unknownB4[8];
    u32 motionRequest, effectRequest, stateCounter;
    u8 unknownC8[0x1C];
    u32 ticks;
    u8 unknownE8[0x18];
    void (*callback)(void *);
    s32 (*response)(void);
    u8 unknown108[0xC], messageType, unknown115[3];
    struct SceneEventReceiver messages;
    u8 unknown140[0x3C];
    u32 primaryFlags;
    u8 unknown180[0xA], contactActive, unknown18B[0x23];
    u16 contactTimer;
    u8 unknown1B0[0xC];
    u32 secondaryFlags;
    u8 unknown1C0[0x3C];
    struct DamageNumberSource damageSource;
    u8 unknown204[0x3C];
    u16 damageTimer;
    u8 unknown242[0xE];
    u8 targetEntry[0x10];
    struct PackedContactVector initialPosition;
    struct ScenePoolVec32 position;
    struct SceneVec screen;
    s32 velocity, acceleration, jitter, unknown28C, displacement, targetX, displacementTimer;
    u8 unknown29C[4];
    s32 screenLimit;
    u8 unknown2A4[8];
    s32 fixedZ;
    u8 unknown2B0[4];
    s32 speed, volleyCount, volleyInterval;
    struct DepartureDrawable foreground, accent;
    struct ContactSwarmGraphics foregroundGraphics, accentGraphics;
    u32 effectResource, effectGraphics;
    void *sequenceResource;
    u32 unknown394;
    s32 motionState;
    u32 endingPhase;
    s32 playerIndex;
    u32 backgroundResource; /* the tile layer loaded by VanargandHead_InitBackgroundAndMotion */
    u16 flashPalette[16], foregroundPalette[16], accentPalette[16];
    u16 fadeFrom[4][16], fadeTo[4][16], savedPalettes[4][16];
    s32 setting;
    u32 unknown58C, hit;
    u8 unknown594[4];
    s32 volleysFired;
    s32 emitted, dispersalTimer;
    u8 unknown5A4, effectEnabled;
    s16 effectStyle;
    s32 fadeFrame, fadeShift;
    s32 endingDelay, previousMotion;
    u8 unknown5B8[4];
    u32 endingFinished;
    s16 pendingDamage, slowdownTimer;
    s16 parameterA, parameterB, unknown5C8, parameterC, parameterD, unknown5CE;
    u16 invincibilityTimer, targetMode;
    u8 unknown5D4[2];
    s16 startScreenX;
    s16 burstX, burstY, burstTimer;
    u16 endingTimer;
    s16 shakeStrength, phaseTimer2;
    s16 alternateLayer;
    s16 shakeX, shakeZ, blinkFrame, blinkActive;
    s16 cameraActive;
    u16 healthSeventh, healthTenth;
    u32 foregroundFrom, foregroundTo, foregroundBank, accentFrom, accentTo, accentBank;
    union {
        struct {
            u16 *from[4], *to[4];
        } banks;
        u16 *rows[8];
    } paletteLinks;
    void *effectPool;
};

void ActorDisplay_UpdateScreenAnchor(struct DepartureActor *);
void ActorDisplay_UpdateForegroundSprite(struct DepartureActor *);
void ActorDisplay_UpdateAccentSprite(struct DepartureActor *);
void ActorDisplay_RefreshScreenLayer(struct DepartureActor *);
void VanargandHead_EmitPeriodicParticles(void *, s32);

static inline void DepartureActor_StartPhase(struct DepartureActor *actor, u32 state, u32 substate,
                                             u32 phase)
{
    actor->state = state;
    actor->substate = substate;
    actor->statePhase = phase;
    actor->stateCounter = 0;
    actor->stateEntered = 1;
}

static inline void DepartureActor_EnterDisplay(struct DepartureActor *input)
{
    if (input->entered) {
        struct DepartureDrawable *foreground, *accent;
        struct DisplaySequenceState *state;
        input->entered = 0;
        foreground = &input->foreground;
        accent = &input->accent;
        input->displacementTimer = 0;
        input->displacement = 0;
        foreground->sequenceId = 0;
        state = &input->foreground.sequence;
        Anim_SetSequence(state, input->sequenceResource, 0, 0, 0);
        PlayerCue_StepSequenceEnded(&foreground->sprite, state);
        accent->sequenceId = 4;
        state = &accent->sequence;
        Anim_SetSequence(state, input->sequenceResource, 4, 0, 0);
        PlayerCue_StepSequenceEnded(&accent->sprite, &accent->sequence);
    }
}

/* Install a head behavior: restart its frame count, mark the change for its first frame and
 * restart the reaction substate (SceneActorState_EnterAction without a state id). */
static inline void VanargandHead_TransitionTo(struct StateActor *actor, void *callback)
{
    actor->actionCallback = callback;
    actor->callbackFrame = 0;
    actor->actionChanged = 1;
    SceneActorState_EnterReactionPhase(actor, 0);
}

#endif
