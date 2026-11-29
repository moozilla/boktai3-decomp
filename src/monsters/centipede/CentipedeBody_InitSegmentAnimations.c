#include "global.h"
#include "monsters/centipede/centipede_body.h"
/* CentipedeBody_InitSegmentAnimations: Loads animation data and scripts for each tentacle segment */

s32 Div(s32, s32);
s32 AnimData_Load(void *, s32);
void Sprite_Init(void *, void *, s32);
void *ScriptProc_Start(u16, u16);
u32 Anim_SetSequence(void *, void *, u32, u32, u32);

void CentipedeBody_InitSegmentAnimations(struct ChaseActor *actor, s32 animId, u32 scriptKey,
                                         u32 direction)
{
    struct TentacleBody *body = actor->base.context;
    u32 row, frame;
    s32 first, i, phase;

    body->segmentCount = 4;
    body->spreadStage = body->segmentCount;
    body->pendingImpulse = 0x7fffffff;
    body->healthPerSegment = Div((s16)actor->base.health, body->segmentCount + 1);
    first = 0;
    phase = 0;
    for (i = 0; i < body->segmentCount; i++) {
        struct TentacleAnimationSegment *segment = &body->segments[i];
        AnimData_Load(segment->unknown24 + 8, animId);
        Sprite_Init(segment, segment->unknown24 + 8, 0);
        segment->animation.direction = direction;
        segment->animation.script = ScriptProc_Start(0x922e, scriptKey);
        if (i == body->segmentCount - 1) {
            CentipedeBody_GetDirectionFrame((segment->animation.direction + 0x80) & 0xff, &row,
                                            &frame);
            Anim_SetSequence(&segment->animation, segment->animation.script, 1, (u8)row, (u8)frame);
            {
                u32 status = 4;
                status |= segment->animation.status;
                segment->animation.status = status;
            }
        } else {
            CentipedeBody_GetDirectionFrame(segment->animation.direction, &row, &frame);
            Anim_SetSequence(&segment->animation, segment->animation.script, 2, (u8)row, (u8)frame);
            segment->animation.sequence.index = phase;
            if (++phase > 3)
                phase = 0;
        }
        segment->owner = body;
        if (first == 0) {
            segment->unknown109[1] = i * 0x18;
            {
                u32 status = 2;
                status |= segment->animation.status;
                segment->animation.status = status;
            }
        } else
            first++;
    }
}
