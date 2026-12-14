#include "scene/actor/actor_attachment.h"

void ActorAttachment_GetAction3Offset(s32 kind, s32 *x, s32 *y, s32 unused)
{
    switch (kind) {
        case 0:
            *x = -4;
            *y = -15;
            break;
        case 1:
            *x = -16;
            *y = -8;
            break;
        case 2:
            *x = -4;
            *y = -4;
            break;
        case 3:
            *x = -4;
            *y = -4;
            break;
    }
}
