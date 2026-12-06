#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "objects/moving_platforms/named_object_flags.h"

void MovingPlatform_UpdateContactTrigger(struct NamedObject *object)
{
    struct NamedObjectManager *manager;
    struct NamedObjectArgs args;
    u32 values[3];
    struct NamedObject *found;

    if (object->stage) {
        struct NamedObjectManager *current = gNamedActorManager;

        if (NamedObjectFlags_Has(0x2000, &object->flags) || object->name == current->followName) {
            if (object->script) {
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
        object->stage = 0;
        object->timer = 1;
    }
    if (!MovingPlatform_IsMovementBlockedByTether(object)) {
        if (object->field_E0 & 1) {
            if (object->timer >= object->limit &&
                MovingPlatform_IsPlayerWithinContactBounds(object)) {
                object->state = 2;
                if (NamedObjectFlags_Has(2, &object->flags))
                    MovingPlatform_DisableFlags(2, object);
                else
                    MovingPlatform_EnableFlags(2, object);
                object->timer = 0;
                object->stage = 1;
                manager = gNamedActorManager;
                if (object->name == manager->followName && object->exitScript) {
                    struct NamedObjectArgs exitArgs;
                    u32 exitValues[1];

                    exitValues[0] = object->name;
                    exitArgs.count = 1;
                    exitArgs.values = exitValues;
                    Script_Call(object->exitScript, &exitArgs);
                }
                return;
            }
            if (object->timer > object->limit - 10)
                MovingPlatform_EnableFlags(0x20, object);
        }
        found = MovingPlatform_FindNearPosition((struct ContactPosition *)&gPlayers[0]->position);
        if (found) {
            if (found->name == object->name) {
                if (!NamedObjectFlags_Has(0x1000, &object->flags) && object->timer == 0) {
                    object->verticalImpulse = -32;
                    Sound_PlaySong(0x222);
                }
                if (object->timer <= 31999)
                    object->timer++;
            }
        } else {
            object->timer = 0;
            object->verticalImpulse = 0;
        }
    }
}
