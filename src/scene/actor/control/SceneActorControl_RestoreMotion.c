#include "global.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "player/cutscene/player_cue_sequence.h"
#include "scene/motion/scene_actor_terrain.h"
#include "monsters/bat.h"
void SceneActorAnimation_SelectDirectionalEntry(struct RoomActor *, s32);

void SceneActorControl_RestoreMotion(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    struct SceneActorControlMotionDrawable *drawable = actor->base.drawable;
    s32 height;
    bat->unknown3DB = 0;
    bat->curveProgress = 0;
    bat->bobPhase = 0;
    bat->swayStep = 1;
    bat->sway = 0;
    bat->elapsed = 0;
    bat->startTick = 0;
    bat->flags = 0;
    actor->base.body.position = bat->initialPosition;
    actor->base.terrainCell = SceneActorTerrain_GetCellIndex(&bat->initialPosition);
    height = SceneActorTerrain_GetHeight(actor->base.terrainCell, &bat->initialPosition);
    actor->base.groundHeight = height;
    actor->base.heightOffset = actor->base.body.position.y - height;
    actor->base.body.position.y = actor->base.groundHeight;
    if (actor->base.drawableKind == 0)
        ((struct SceneActorRegistrySequenceDrawable *)actor->base.drawable)->position =
            actor->base.body.position;
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->position =
            actor->base.body.position;
    ZeroFill8(&bat->curveStart);
    ZeroFill8(&bat->curveEnd);
    ZeroFill8(&bat->clearedPosition);
    SceneActorAnimation_SelectDirectionalEntry((struct RoomActor *)actor, 0);
    PlayerCue_StepSequenceEnded(drawable, &drawable->sequence);
}
