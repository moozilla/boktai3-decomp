#include "global.h"
#include "link/wireless/scene_pool.h"
void Player_GetWorldPosition(int, struct ScenePoolVec32 *);
int ScenePool_IsNearPrimaryPlayer(struct ScenePoolActor *actor)
{
    struct ScenePoolVec32 position;
    int distance;
    Player_GetWorldPosition(0, &position);
    distance = (position.x - actor->position.x) >> 12;
    if (distance < 0)
        distance = -distance;
    if (distance <= 100) {
        distance = (position.z - actor->position.z) >> 12;
        if (distance < 0)
            distance = -distance;
        if (distance <= 30)
            return 1;
    }
    return 0;
}
