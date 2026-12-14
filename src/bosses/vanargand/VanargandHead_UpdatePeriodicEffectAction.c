#include "scene/collision/contact_swarm.h"
// confidence=low: approaches screen X and periodically emits offset effects.
#include "engine/math/scene_vec.h"
#include "engine/ram.h"
#include "bosses/vanargand/scene_departure_display.h"
// confidence=low: action role inferred from movement and effect calls.
extern u16 gEffectRandomSamples[];
s32 SceneMover_ApproachScreenX(struct DepartureActor *, s32);
s32 SceneMover_StepPastScreenX(struct DepartureActor *, s32, s32);
s32 Player_GetHorizontalVelocity(void *);
void Player_GetWorldPosition(s32, struct ContactPosition *);
void Anim_RestartSequence(struct DisplaySequenceState *, const void *, u16, s32, s32);
static inline u32 RandomValue(void)
{
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    return gEffectRandomSamples[gEffectRandomTableIndex];
}
static inline void Update(struct DepartureActor *p, s32 time)
{
    ActorDisplay_UpdateScreenAnchor(p);
    ActorDisplay_UpdateForegroundSprite(p);
    ActorDisplay_UpdateAccentSprite(p);
    VanargandHead_EmitPeriodicParticles(p, time);
}

void ActorEffect_SpawnOffsetEffect(struct DepartureActor *);
// confidence=low: sequence-one action periodically spawns offset effects.
void VanargandHead_UpdatePeriodicEffectAction(struct DepartureActor *input, s32 time)
{
    struct DepartureActor *actor = input;
    input->jitter = RandomValue() & 1;
    if (input->base.actionChanged) {
        struct DepartureDrawable *foreground;
        input->base.actionChanged = 0;
        foreground = &input->foreground;
        actor->displacementTimer = 0;
        actor->displacement = 0;
        foreground->sequenceId = 1;
        Anim_SetSequence(&foreground->sequence, actor->sequenceResource, 1, 0, 0);
        PlayerCue_StepSequenceEnded(&foreground->sprite, &foreground->sequence);
        actor->volleysFired = 0;
        actor->motionState = 0;
        actor->volleyCount = 4;
        actor->volleyInterval = 120;
    }
    SceneMover_ApproachScreenX(input, 40);
    switch (actor->motionState) {
        case 0:
            if (time > 30) {
                actor->foreground.sequenceId = 1;
                Anim_SetSequence(&actor->foreground.sequence, actor->sequenceResource, 1, 0, 0);
                actor->motionState = 1;
                if (actor->speed <= 0x3fff) {
                    actor->volleyCount += 2;
                    actor->volleyInterval = Div(actor->volleyInterval, 2);
                }
            }
            actor->displacement = RandomValue() & 7;
            Update(input, time);
            if (actor->foreground.ended)
                actor->foreground.mode = 1;
            break;
        case 1:
            if (Mod(time, actor->volleyInterval) <= 59 && time > 90)
                actor->displacement = 0;
            else if (time < actor->volleyInterval * actor->volleyCount + 30)
                actor->displacement = RandomValue() & 7;
            else
                actor->displacement = 0;
            Update(input, time);
            if (Mod(time, actor->volleyInterval) == 0 &&
                time <= actor->volleyInterval * actor->volleyCount + 30) {
                ActorEffect_SpawnOffsetEffect(input);
                actor->volleysFired++;
            }
            if (time >= actor->volleyInterval * actor->volleyCount + 90) {
                actor->foreground.mode = 0;
                actor->foreground.sequenceId = 1;
                actor->foreground.sequence.flags |= 4;
                Anim_RestartSequence(&actor->foreground.sequence, actor->sequenceResource,
                                     actor->foreground.sequenceId, 0, 0);
                actor->motionState = 2;
                actor->displacement = 0;
            }
            break;
        case 2:
            actor->foreground.sequence.flags |= 4;
            Update(input, time);
            if (actor->foreground.ended) {
                actor->foreground.sequence.flags &= ~4;
                input->base.actionFinished = 1;
            }
            break;
    }
}
