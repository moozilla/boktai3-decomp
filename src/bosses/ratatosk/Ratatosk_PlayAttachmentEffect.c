#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void *ActorAttachment_UpdateFromDescriptor(void *, void *, u32, u32, void *, s32, s32, s32);
/* Scene command 9 (Ratatosk_DispatchSceneCommands: the kind from the script, then 180, 180,
 * 250, 100): replace the effect attached to the body. Kinds 4 and 5 also store a parameter and
 * a duration (base.effectParameter and effectDuration). The last two arguments go to
 * ActorAttachment_UpdateFromDescriptor unchanged; their names are provisional. */
void Ratatosk_PlayAttachmentEffect(struct Ratatosk *p, u32 kind, s32 parameter, s32 duration,
                                   u32 scaleX, u32 scaleY)
{
    switch (kind) {
        case 0:
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 0, 1, NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1b1);
            break;
        case 2:
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 0, 0, NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1ec);
            break;
        case 1:
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 0, 3, NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1ec);
            break;
        case 3:
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 0, 2, NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1ed);
            break;
        case 4:
            p->base.effectParameter = parameter;
            p->base.effectDuration = duration;
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 1, 0, &p->base.effectParameter,
                p->base.effectDuration, scaleX, scaleY);
            break;
        case 5:
            p->base.effectParameter = parameter;
            p->base.effectDuration = duration;
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 3, 0, &p->base.effectParameter,
                p->base.effectDuration, scaleX, scaleY);
            break;
        case 6:
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 5, 0, NULL, 0, scaleX, scaleY);
            break;
        case 7:
            p->base.attachmentEffect = ActorAttachment_UpdateFromDescriptor(
                p->base.attachmentEffect, &p->base.body, 4, 0, NULL, 0, scaleX, scaleY);
            break;
        case 8:
            break;
    }
}
