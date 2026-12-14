#include "scene/collision/contact_position.h"
#include "global.h"
#include "scene/collision/scene_stimulus.h"
// Writes a stimulus (position and id and range and flags and tag) into the first free of 8 slots unless the point is suppressed; core of the SceneStimul
u8 SceneStimulus_IsSuppressedAt(struct ContactPosition *);
/* Posts a stimulus at (x, z) into the first free slot (id < 0), unless the
   point lies in a suppression box (SceneStimulus_IsSuppressedAt). Flag 4 marks it fresh. */
void SceneStimulus_Post(u16 x, u16 z, u16 id, u16 range, u8 flags, u16 tag)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    struct ContactPosition position;
    struct SceneStimulus *slot;
    s32 i;
    if (state != NULL) {
        position.x = x;
        position.y = 0;
        position.z = z;
        if (!SceneStimulus_IsSuppressedAt(&position)) {
            for (i = 0; i < 8; i++) {
                slot = &state->stimuli[i];
                if ((s16)slot->id < 0) {
                    slot->x = x;
                    slot->y = 0;
                    slot->z = z;
                    slot->tag = tag;
                    slot->id = id;
                    slot->range = range;
                    slot->flags = flags | 4;
                    break;
                }
            }
        }
    }
}
