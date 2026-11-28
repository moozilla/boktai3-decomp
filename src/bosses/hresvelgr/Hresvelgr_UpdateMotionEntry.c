#include "scene/motion/scene_steering_actor.h"
#include "player/cutscene/player_cue_sequence.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

void HresvelgrMotion_UpdatePosition(struct MotionEntry *);
void Hresvelgr_ReleaseEffect(struct MotionEntry *);

void Hresvelgr_UpdateMotionEntry(struct MotionEntry *entry)
{
    HresvelgrMotion_UpdatePosition(entry);
    if (entry->type != 3)
        PlayerCue_StepSequence((struct ContactSwarmSprite *)entry,
                               (struct DisplaySequenceState *)&entry->animation);
    if (--entry->lifetime == 0)
        Hresvelgr_ReleaseEffect(entry);
}
