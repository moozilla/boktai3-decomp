#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_steering_actor.h"
#include "player/player.h"
/* SceneSteeringActor_CreateFixedTravelActor: Creates a travel actor at fixed coordinates aimed toward the primary player */
void SceneSteeringActor_CreateTravelActor(const struct ContactPosition *,
                                          const struct ContactPosition *, s32, s32, s32, s32, s32,
                                          s32, s32, s32, s32, s32, s32);
void SceneSteeringActor_CreateFixedTravelActor(void)
{
    struct ContactPosition origin;
    struct ContactPosition difference;
    s32 angle;
    origin.x = 0x980;
    origin.y = 0x2DC;
    origin.z = 0x880;
    Chase_Delta(&difference, &origin, (void *)&gPlayers[0]->body.position);
    angle = Math_Atan2(difference.x, difference.z);
    SceneSteeringActor_CreateTravelActor(&origin, (void *)&gPlayers[0]->body.position, 20, angle,
                                         60, 4, 12, 4, 24, 0, 0, 0, 0);
}
