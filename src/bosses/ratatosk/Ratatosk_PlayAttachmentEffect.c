#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void *ActorAttachment_UpdateFromDescriptor(void *, void *, u32, u32, void *, s32, s32, s32);
/* Scene command 9 (Ratatosk_DispatchSceneCommands: the kind from the script, then 180, 180,
 * 250, 100): replace the effect attached to the body. Kinds 4 and 5 also store a parameter and
 * a duration (attachmentParams). The last two arguments go to
 * ActorAttachment_UpdateFromDescriptor unchanged; their names are provisional. */
void Ratatosk_PlayAttachmentEffect(struct Ratatosk *p, u32 kind, s32 parameter, s32 duration,
                                   u32 scaleX, u32 scaleY)
{
    switch (kind) {
        case 0:
            p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 0, 1,
                                                                 NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1b1);
            break;
        case 2:
            p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 0, 0,
                                                                 NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1ec);
            break;
        case 1:
            p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 0, 3,
                                                                 NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1ec);
            break;
        case 3:
            p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 0, 2,
                                                                 NULL, 0, scaleX, scaleY);
            Sound_PlaySong(0x1ed);
            break;
        case 4:
            p->attachmentParams[0] = parameter;
            p->attachmentParams[1] = duration;
            p->attachment = ActorAttachment_UpdateFromDescriptor(
                p->attachment, &p->body, 1, 0, p->attachmentParams, p->attachmentParams[1], scaleX,
                scaleY);
            break;
        case 5:
            p->attachmentParams[0] = parameter;
            p->attachmentParams[1] = duration;
            p->attachment = ActorAttachment_UpdateFromDescriptor(
                p->attachment, &p->body, 3, 0, p->attachmentParams, p->attachmentParams[1], scaleX,
                scaleY);
            break;
        case 6:
            p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 5, 0,
                                                                 NULL, 0, scaleX, scaleY);
            break;
        case 7:
            p->attachment = ActorAttachment_UpdateFromDescriptor(p->attachment, &p->body, 4, 0,
                                                                 NULL, 0, scaleX, scaleY);
            break;
        case 8:
            break;
    }
}
