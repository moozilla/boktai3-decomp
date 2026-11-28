#ifndef SCENE_OBJECT_CONTROLLER_H
#define SCENE_OBJECT_CONTROLLER_H

#include "scene/scene_animation.h"
#include "objects/scene_object_slot.h"
#include "engine/message_queue.h"

struct SceneObjPool {
    struct Task task;
    u16 messageId, count;
    u8 primaryCount, secondaryCount;
    u16 primary[4], secondary[4];
    u16 selection;
    s32 capacity;
    s32 separatePalettes;
    struct QueueMessage *messages;
    struct SceneAnimation animationData[7][5];
    struct SceneAnimation *paletteAnimationData[7];
    struct SceneObjSlot *slots;
    u8 pad430[4];
};

typedef char SceneObjPoolSizeCheck[sizeof(struct SceneObjPool) == 0x434 ? 1 : -1];

void SlidingDoors_AnimateActive(struct SceneObjSlot *);
void SlidingDoors_AnimateInactive(struct SceneObjSlot *);
void SlidingDoors_UpdateActiveIdle(struct SceneObjSlot *);
void SlidingDoors_UpdateInactiveIdle(struct SceneObjSlot *);

static inline void SceneObjSlot_ResetPose(struct SceneObjSlot *slot, u8 pose)
{
    slot->pose = pose;
    slot->poseFrame = 0;
}

static inline void SceneObjSlot_EnterIdle(struct SceneObjSlot *slot,
                                          enum SceneObjActivationState state)
{
    slot->variant = state;
    slot->callback =
        state == SCENE_OBJ_ACTIVE ? SlidingDoors_UpdateActiveIdle : SlidingDoors_UpdateInactiveIdle;
}

/* Active animations start at the first pose and inactive animations start at the last. */
static inline void SceneObjSlot_ApplyActivation(struct SceneObjSlot *slot,
                                                enum SceneObjActivationState state)
{
    if (state == SCENE_OBJ_ACTIVE || state == SCENE_OBJ_INACTIVE) {
        SceneObjSlot_EnterIdle(slot, state);
    } else {
        slot->variant = state;
        slot->callback = state == SCENE_OBJ_ACTIVATING ? SlidingDoors_AnimateActive
                                                       : SlidingDoors_AnimateInactive;
    }
    SceneObjSlot_ResetPose(
        slot, (state == SCENE_OBJ_INACTIVE || state == SCENE_OBJ_DEACTIVATING) ? 2 : 0);
}
void SlidingDoors_UpdatePoseA(struct SceneObjSlot *);
void SlidingDoors_UpdatePoseB(struct SceneObjSlot *);
void SlidingDoors_UpdatePoseC(struct SceneObjSlot *);
void SlidingDoors_Lock(struct SceneObjPool *, u16);
void SlidingDoors_Unlock(struct SceneObjPool *, u16);
int SlidingDoors_HasPrimaryId(struct SceneObjPool *, u16);
int SlidingDoors_HasSecondaryId(struct SceneObjPool *, u16);
void SlidingDoors_AddPrimaryId(struct SceneObjPool *, struct SceneObjSlot *);
int SlidingDoors_CheckActorCompatibility(struct SceneObjPool *, struct SceneObjSlot *);

#endif
