#include "ui/widgets/scene_input_grid.h"
s32 SceneInput_TickPairTransition(struct SceneInputPair *pair)
{
    pair->frame++;
    if (pair->frame >= pair->duration) {
        pair->widgets[0].flags |= 1;
        pair->widgets[1].flags |= 1;
        return 1;
    } else {
        s32 remaining = pair->duration - pair->frame;
        s32 divisor = remaining + 1;
        s32 i;
        for (i = 0; i < 2; i++) {
            struct AnimSprite *widget = &pair->widgets[i];
            if (!(widget->flags & 1)) {
                widget->position.x =
                    Div(widget->position.x * remaining + pair->targets[i].x, divisor);
                widget->position.y =
                    Div(widget->position.y * remaining + pair->targets[i].y, divisor);
            }
        }
        return 0;
    }
}
