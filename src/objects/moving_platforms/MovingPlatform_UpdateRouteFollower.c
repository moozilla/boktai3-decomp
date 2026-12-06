#include "objects/moving_platforms/named_object.h"
#include "objects/moving_platforms/named_object_flags.h"

void MovingPlatform_UpdateRouteFollower(struct NamedObject *object)
{
    struct NamedObjectManager *manager;
    struct NamedObjectManager **managerSlot;
    struct SceneActorRouteCursor *route;

    if (object->stage) {
        struct NamedObjectManager *current = gNamedActorManager;

        if (NamedObjectFlags_Has(0x2000, &object->flags) || object->name == current->followName) {
            if (object->script) {
                struct NamedObjectArgs args;
                u32 values[3];

                if (object->kind == 2) {
                    if (NamedObjectFlags_Has(2, &object->flags))
                        values[0] = 2;
                    else
                        values[0] = 1;
                } else
                    values[0] = object->route.pointIndex;
                values[1] = object->body.position.x;
                values[2] = object->body.position.z;
                args.count = 3;
                args.values = values;
                Script_Call(object->script, &args);
            }
        }
        object->timer = 0;
        object->stage = 0;
    }
    managerSlot = &gNamedActorManager;
    if (!MovingPlatform_IsMovementBlockedByTether(object)) {
        route = &object->route;
        if (route->unknown3++ >= Route_GetCurrentPointNodeId(route)) {
            Route_AdvancePoint(route);
            if ((u8)SceneActorRoute_IsOutsidePointBounds(route, &object->body.position, 16, 16)) {
                object->state = 1;
                manager = *managerSlot;
                if (object->name == manager->followName && object->exitScript) {
                    struct NamedObjectArgs args;
                    u32 values[1];

                    values[0] = object->name;
                    args.count = 1;
                    args.values = values;
                    Script_Call(object->exitScript, &args);
                }
            } else
                object->state = 3;
        }
    }
}
