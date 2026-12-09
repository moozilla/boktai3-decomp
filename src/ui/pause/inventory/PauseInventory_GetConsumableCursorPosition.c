#include "global.h"
#include "scene/collision/contact_position.h"
static inline void SetPosition(struct ContactPosition *position, s32 x, s32 y, s32 z)
{
    position->x = x;
    position->y = y;
    position->z = z;
    position->pad = 0;
}
void PauseInventory_GetConsumableCursorPosition(struct ContactPosition *out, u8 *in)
{
    u32 type = in[3];
    if (type <= 15) {
        s32 x = in[1], y = in[2];
        SetPosition(out, x * 24 + 112, y * 24 + 32, 0);
    } else {
        if (type == 39) {
            SetPosition(out, 216, 80, 0);
        } else if (type == 38) {
            SetPosition(out, 216, 56, 0);
        } else if (type == 36 || type == 40) {
            SetPosition(out, 216, 104, 0);
        } else if (type == 32) {
            SetPosition(out, 216, 32, 0);
        } else {
            out->x = 144;
            out->y = 32;
        }
    }
}
