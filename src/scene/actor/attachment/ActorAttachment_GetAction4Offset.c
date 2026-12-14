#include "scene/actor/actor_attachment.h"

void ActorAttachment_GetAction4Offset(s32 kind, s32 *x, s32 *y, s32 direction)
{
    switch (kind) {
        case 0:
            if (direction == 0) {
                *x = -12;
                *y = 0;
            } else {
                *x = 0;
                *y = 0;
            }
            break;
        case 1:
            if (direction <= 3) {
                if (direction >= 0) {
                    *x = -16;
                    *y = -8;
                }
            }
            break;
        case 2:
            if (direction == 0 || direction == 3)
                *x = 0;
            else
                *x = -8;
            *y = -4;
            break;
        case 3:
            if (direction == 0 || direction == 3)
                *x = 0;
            else
                *x = -8;
            *y = -4;
            break;
    }
}
