#include "global.h"
#include "scene/terrain/terrain_sampling.h"
#include "engine/math/math_shift.h"
#include "npc/manager/scene_actor_lifecycle.h"

extern s16 gSineTable[];

// confidence=low: state actor rising to terrain height plus 0x80, with a sine bob on entry.
void PhantomSabata_LandOnTerrain(void *context, struct SceneActor *actor, s32 tick)
{
    struct SceneCharacterEffects *effects = &actor->work.effects;
    struct ContactPosition *pos = &actor->body.position;
    s32 height = Terrain_SampleHeight(pos);
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        pos->y = height + 0x80 +
                 Math_ShiftTowardZero(gSineTable[(actor->stateFrame << 2) & 0xFF] << 4, 12);
        actor->drawable.sequence.position->world.y =
            height + 0x80 +
            Math_ShiftTowardZero(gSineTable[(actor->stateFrame << 2) & 0xFF] << 4, 12);
        actor->animationPhase = 0;
        effects->tag = 0;
    }
    switch (actor->animationPhase) {
        case 0:
            SceneActor_SetFlags(actor, SCENE_ACTOR_FLAG_FREE_HEIGHT);
            if (pos->y >= height) {
                pos->y--;
            } else {
                pos->y = height;
                actor->animationPhase++;
                actor->stateFrame = 0;
            }
            break;
        case 1:
            if (tick > 0x7f)
                actor->animationPhase = 2;
            break;
        case 2:
            actor->finished = 1;
            break;
    }
}
