#include "npc/story_character/scene_character.h"
#include "scene/actor/scene_event_dispatch.h"
#include "engine/math/monster_particle_random.h"
#include "engine/input.h"

struct DirectionCommand {
    u8 header[8];
    struct ContactPosition target;
};
s32 Math_Atan2(s32, s32);
void Actor_UpdateWalkToPosition(void);

static inline s32 TargetAngle(struct ContactPosition *target, struct ContactPosition *position)
{
    return Math_Atan2(target->x - position->x, target->z - position->z);
}

void StoryCharacter_ProcessDirectionMessages(struct SceneActor *actor)
{
    u8 enter = 1;
    struct SceneEventReceiver *receiver = &actor->receiver.queue;
    s32 i = 0;
    if (i < receiver->count[gSceneEventDispatchState->phase])
        do {
            struct SceneEventDispatchState *event = gSceneEventDispatchState;
            struct SceneEventCommand *command = receiver->pending[event->phase][i];
            switch (command->kind) {
                case SCENE_CHARACTER_ITEM_SHOP_CLERK: {
                    struct DirectionCommand *message = (void *)command;
                    actor->target.x = message->target.x;
                    actor->target.y = message->target.y;
                    actor->target.z = message->target.z;
                    actor->targetAngle = TargetAngle(&actor->target, &actor->body.position);
                    actor->stage = 0;
                    actor->stageEntered = 0;
                    actor->state = 2;
                    actor->ticks = 0;
                    actor->commandEntered = enter;
                    break;
                }
                case 3:
                    actor->targetAngle = (*(u8 *)&command->value + 5) << 5;
                    actor->stage = 0;
                    actor->stageEntered = 0;
                    actor->state = 3;
                    actor->ticks = 0;
                    actor->commandEntered = 1;
                    break;
            }
            SceneMessages_SetPendingTrigger(receiver, command);
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
    if (gPadState[0].pressed & B_BUTTON) {
        s32 x = ((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 1023;
        s32 z = ((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 1023;
        struct ContactPosition *target = &actor->target;
        u32 height;
        x += 1024;
        height = 256;
        z += 1024;
        target->x = x;
        target->y = height;
        target->z = z;
        actor->targetAngle = TargetAngle(target, &actor->body.position);
        SceneCharacter_SetCommandState(actor, 2);
        SceneCharacter_StartMotion(actor, Actor_UpdateWalkToPosition, 3);
    }
}
