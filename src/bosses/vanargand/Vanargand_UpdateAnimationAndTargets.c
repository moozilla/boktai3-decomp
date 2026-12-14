#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "scene/actor/scene_actor_components.h"
#include "player/player.h"

void VanargandPair_DispatchTransitionCommands(void *);
void Vanargand_UpdatePartAnimation(void *, void *);
void Obj_StepPosition(void *);
void SceneActors_UpdateAnimation(void *, void *, void *);
void PositionedEffect_UpdateOscillatingCoordinates(void *, u32);
void ScreenPalette_ProjectPositionAt88(void *);
void PositionedEffect_InterpolateArcNodes(void *);
void PositionedEffect_UpdateVectors(void *);
void SceneActors_UpdateTargetMetrics(void *);
s32 Math_Atan2(s32, s32);
static inline u32 TestGlobal(u32 mask, u32 *flags)
{
    return *flags & mask;
}
/* Once a frame, before the state machines: run the pair's scene commands, step the parts,
 * the body and its head animation, move the backdrop and the sprite arc, then measure the
 * distance and bearing to each target. proximityTimer counts the frames the player has stayed
 * within 512 units (and is not in tether mode 24). */
void Vanargand_UpdateAnimationAndTargets(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    struct SceneActorBody *body = &p->body;
    s32 i;
    VanargandPair_DispatchTransitionCommands(p);
    Vanargand_UpdatePartAnimation(p, &p->part);
    Obj_StepPosition(body);
    if (!VanargandPairAttack_TestFlags(p, VANARGAND_FLAG_ANIMATION_PAUSED))
        SceneActors_UpdateAnimation(p, &p->animation, p->animationResource);
    p->spritePosition.x = body->position.x;
    p->spritePosition.y = body->position.y;
    p->spritePosition.z = body->position.z;
    if (!VanargandPairAttack_TestFlags(p, VANARGAND_FLAG_BOB_STOPPED) && !TestGlobal(4, gPlayerSlotStatus))
        PositionedEffect_UpdateOscillatingCoordinates(p, p->frameCounter);
    ScreenPalette_ProjectPositionAt88(&p->backdrop);
    PositionedEffect_InterpolateArcNodes(&p->arc);
    PositionedEffect_UpdateVectors(&p->animation);
    SceneActors_UpdateTargetMetrics(self);
    for (i = 0; i < p->targetCount; i++) {
        struct SceneActorBody *base = &self->body;
        if (self->playerPositions[i]) {
            s32 x = self->playerPositions[i]->x - base->position.x;
            s32 z = self->playerPositions[i]->z - base->position.z;
            self->targetBearings[i] = Math_Atan2(x, z);
            self->targetDistances[i] = x * x + z * z;
        }
    }
    if ((u32)p->targetDistances[0] <= 0x3FFFF) {
        if (p->players[0]->tetherMode != 24)
            p->proximityTimer++;
    } else {
        p->proximityTimer = 0;
    }
}
