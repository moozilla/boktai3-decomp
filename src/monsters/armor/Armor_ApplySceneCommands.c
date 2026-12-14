#include "monsters/armor/armor_ai.h"
#include "scene/actor/scene_event_dispatch.h"
// confidence=low: applies queued scene commands to the armor actor (behavior, attachments, flags).

void ActorController_SetBehavior(void *, s32);
u32 Trigger_ConsumePending(void *, u32);
void *ActorAttachment_CreateSpriteSlot(u32, void *, void *, s32, s32, u32, void *, void *);
void *ActorAttachment_CreateValueSpriteSlot(u32, void *, void *, s32, s32, u32, s16 *, s32, u32,
                                            void *, void *);
void *ActorAttachment_ReleaseResource(void *, u32, void *);

typedef struct {
    u16 flags;
} ArmorFlags;

static inline void SETF_(u16 *fp)
{
    ((ArmorFlags *)fp)->flags |= 0x400;
}
#define SETF(p) SETF_((u16 *)((p) + 0xB32))

void Armor_ApplySceneCommands(u8 *arg)
{
    struct SceneEventReceiver *q = (void *)(arg + 0xADC);
    s32 i;
    i = 0;
    if (i >= q->count[gSceneEventDispatchState->phase])
        return;
    do {
        struct SceneEventDispatchState *scene = gSceneEventDispatchState;
        struct SceneEventCommand *command = q->pending[scene->phase][i];
        s16 *m = (void *)command;
        SceneMessages_SetPendingTrigger(q, command);
        switch (command->kind) {
            case ARMOR_KIND_IRON:
                ActorController_SetBehavior(arg, ARMOR_BEHAVIOR_SCRIPTED_TURN);
                {
                    u32 v = (((u8)m[4] + 5) & 7) << 5;
                    *(arg + 0xB3A) = v & 0xc0;
                }
                break;
            case ARMOR_KIND_EARTH:
                ActorController_SetBehavior(arg, ARMOR_BEHAVIOR_IDLE);
                {
                    u32 v = (((u8)m[4] + 5) & 7) << 5;
                    *(arg + 0xB39) = v & 0xc0;
                }
                Trigger_ConsumePending((arg + 0xADC), 1);
                break;
            case ARMOR_KIND_DUAL_REVERSED:
                ActorController_SetBehavior(arg, ARMOR_BEHAVIOR_INTRO);
                Trigger_ConsumePending((arg + 0xADC), 1);
                break;
            case ARMOR_KIND_EARTH_PLUS: {
                s32 a = m[4];
                s32 b = m[5];
                s32 c = m[6];
                switch (a) {
                    case 4: {
                        s16 *v = (s16 *)(arg + 0xB46);
                        u32 z = 0;
                        *v = b;
                        *(void **)(arg + 0xB48) = ActorAttachment_CreateValueSpriteSlot(
                            0, arg + 0x48, *(void **)(arg + 0xB18), 0x2c0, 0x2c0, z, v, c, z,
                            (void *)z, arg + 0x3c);
                        break;
                    }
                    case 8:
                        if (*(u32 *)(arg + 0xB48) != 0) {
                            ActorAttachment_ReleaseResource(*(void **)(arg + 0xB48), 1,
                                                            *(void **)(arg + 0xB18));
                            ActorAttachment_ReleaseResource(*(void **)(arg + 0xB48), 0,
                                                            *(void **)(arg + 0xB18));
                            *(u32 *)(arg + 0xB48) = 0;
                        }
                        break;
                    case 1:
                        *(void **)(arg + 0xB48) = ActorAttachment_CreateSpriteSlot(
                            3, arg + 0x48, *(void **)(arg + 0xB18), 0x2c0, 0x2c0, 0, 0, arg + 0x3c);
                        break;
                    case 2:
                        *(void **)(arg + 0xB48) = ActorAttachment_CreateSpriteSlot(
                            0, arg + 0x48, *(void **)(arg + 0xB18), 0x2c0, 0x2c0, 0, 0, arg + 0x3c);
                        break;
                    case 0:
                        *(void **)(arg + 0xB48) = ActorAttachment_CreateSpriteSlot(
                            1, arg + 0x48, *(void **)(arg + 0xB18), 0x2c0, 0x2c0, 0, 0, arg + 0x3c);
                        break;
                    case 3:
                    case 5:
                    case 6:
                    case 7:
                        break;
                }
                Trigger_ConsumePending((arg + 0xADC), 1);
                break;
            }
            case ARMOR_KIND_DUAL:
                if (m[4] != 0)
                    SETF(arg);
                else
                    *(u16 *)(arg + 0xB32) &= 0xFBFF;
                Trigger_ConsumePending((arg + 0xADC), 1);
                break;
            case ARMOR_KIND_DUAL_PLUS:
                ActorController_SetBehavior(arg, ARMOR_BEHAVIOR_SCRIPTED_VISIBILITY);
                if (m[4] != 0) {
                    {
                        u32 *w = (u32 *)(arg + 0xB4);
                        w[2] &= ~1;
                    }
                    SETF(arg);
                    *(arg + 0xB3D) = 1;
                } else {
                    {
                        u32 *w = (u32 *)(arg + 0xB4);
                        w[2] &= ~1;
                    }
                    SETF(arg);
                }
                {
                    u16 v = m[5];
                    *(arg + 0xB3E) = v;
                }
                break;
            case ARMOR_KIND_DUAL_PLUS_REVERSED: {
                u16 v = m[4];
                *(u16 *)(arg + 0x48) = v;
            }
                {
                    u16 v = m[5];
                    *(u16 *)(arg + 0x4a) = v;
                }
                {
                    u16 v = m[6];
                    *(u16 *)(arg + 0x4c) = v;
                }
                break;
        }
    } while (++i < q->count[gSceneEventDispatchState->phase]);
}
