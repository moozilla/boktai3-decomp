#include "scene/actor/scene_actor_registry.h"
s32 MessageQueue_GetMessagesById(u32, struct SceneActorRegistryMessage **);
void SceneActorRegistry_SendBroadcast(u8, void *);
void SceneActorRegistry_SendToCategory(u8, void *);
void SceneActorRegistry_SendToActorId(u8, void *, u16);
void SceneActorRegistry_DispatchMessages(struct SceneActorRegistryManager *p)
{
    s32 n = MessageQueue_GetMessagesById(p->resourceId, &p->messages);
    if (n > 0) {
        struct SceneActorRegistryMessage *q = p->messages;
        n--;
        do {
            struct SceneActorDelivery *delivery = (struct SceneActorDelivery *)q->data;
            switch (delivery->target) {
                case 1:
                    SceneActorRegistry_SendBroadcast(delivery->category, delivery->payload.data);
                    break;
                case 2:
                    SceneActorRegistry_SendToCategory(delivery->category, delivery->payload.data);
                    break;
                case 3:
                    SceneActorRegistry_SendToActorId(delivery->category,
                                                     delivery->payload.actor.data,
                                                     delivery->payload.actor.id);
                    break;
            }
            q++;
        } while (n-- > 0);
    }
}
