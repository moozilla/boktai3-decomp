#include "global.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/scene_body_registry.h"
s32 Script_GetValue(void);
struct SceneActorBody *SceneBody_FindById(u16);
void Script_ReadReference(void *);
void Script_WriteReferenceValue(void *, u32, s32);
s32 SceneBody_ReadPositionFromScript(void)
{
    u32 context[2];
    s32 result;
    struct SceneActorBody *body = SceneBody_FindById((u16)Script_GetValue());
    if (body) {
        Script_ReadReference(context);
        Script_WriteReferenceValue(context, 0, body->position.x);
        Script_ReadReference(context);
        Script_WriteReferenceValue(context, 0, body->position.y);
        Script_ReadReference(context);
        Script_WriteReferenceValue(context, 0, body->position.z);
        result = 0;
    } else {
        Script_ReadReference(context);
        Script_WriteReferenceValue(context, 0, 0);
        Script_ReadReference(context);
        Script_WriteReferenceValue(context, 0, 0);
        Script_ReadReference(context);
        Script_WriteReferenceValue(context, 0, 0);
        result = -1;
    }
    return result;
}
