#include "objects/scene_object_slot.h"
void Camera_RequestShake(int);
void SlidingDoors_UpdateRaised(struct SceneObjSlot *s)
{
    if (s->timer) {
        Camera_RequestShake(s->timer);
        s->timer--;
    } else if (s->raisedScript) {
        Script_Call(s->raisedScript, 0);
        s->raisedScript = 0;
    }
    s->sprite.priority = 2;
}
