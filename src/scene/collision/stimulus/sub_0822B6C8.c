#include "scene/collision/contact_position.h"
#include "global.h"
#include "scene/collision/scene_stimulus.h"
u8 SceneStimulus_IsSuppressedAt(struct ContactPosition *);
/* Posts a stimulus at (x, z) into the first free slot (id < 0), unless the
   point lies in a suppression box (SceneStimulus_IsSuppressedAt). Flag 4 marks it fresh. */
void sub_0822B6C8(u16 x, u16 z, u16 id, u16 range, u8 flags, u16 tag)
{
    struct SceneStimulusState *ctx = gSceneStimulusState;
    struct ContactPosition pos;
    struct SceneStimulus *s;
    s32 i;
    if (ctx != NULL) {
        pos.x = x;
        pos.y = 0;
        pos.z = z;
        if (!SceneStimulus_IsSuppressedAt(&pos)) {
            for (i = 0; i < 8; i++) {
                s = &ctx->stimuli[i];
                if ((s16)s->id < 0) {
                    s->x = x;
                    s->y = 0;
                    s->z = z;
                    s->tag = tag;
                    s->id = id;
                    s->range = range;
                    s->flags = flags | 4;
                    break;
                }
            }
        }
    }
}
