#ifndef GUARD_ACTOR_ATTACHMENT_MANAGER_H
#define GUARD_ACTOR_ATTACHMENT_MANAGER_H
/* Depends on the neighboring worker's shared slot layout. */
#include "scene/actor/actor_attachment_state.h"
struct ActorAttachmentSlotView *ActorAttachment_AllocateSlot(struct ActorAttachmentManagerView *);
struct ActorAttachmentSlotView *
ActorAttachment_AllocateSlotHeader(struct ActorAttachmentManagerView *);
struct ActorAttachmentManagerView *ActorAttachment_CreateManager(void);
struct ActorAttachmentSlotView *ActorAttachment_ReleaseResource(struct ActorAttachmentSlotView *,
                                                                u32, void *);
struct ActorAttachmentSlotView *
ActorAttachment_ReleasePartsResource(struct ActorAttachmentSlotView *, u32, void *);
struct ActorAttachmentSlotView *
ActorAttachment_CreateSpriteSlot(u8, struct ContactPosition *, void *, s32, s32, u32, void *,
                                 struct ActorAttachmentFollowView *);
struct ActorAttachmentSlotView *
ActorAttachment_CreateValueSpriteSlot(u8, struct ContactPosition *, void *, s32, s32, u32, s16 *,
                                      s16, u32, void *, struct ActorAttachmentFollowView *);
struct ActorAttachmentSlotView *
ActorAttachment_CreateSinglePartSlot(u8, struct ContactPosition *, void *, s32, u32,
                                     struct ActorAttachmentFollowView *);
struct ActorAttachmentSlotView *
ActorAttachment_CreateThreePartSlot(u8, struct ContactPosition *, void *, s32, u32, s16 *, s32,
                                    struct ActorAttachmentFollowView *, void *);
struct ActorAttachmentSlotView *
ActorAttachment_CreateFixedSpriteSlot(struct ContactPosition *, void *, s32, s32, u32, void *,
                                      struct ActorAttachmentFollowView *);
struct ActorAttachmentSlotView *
ActorAttachment_CreateAlternateSpriteSlot(struct ContactPosition *, void *, s32, s32, u32, void *,
                                          struct ActorAttachmentFollowView *);
struct ActorAttachmentSlotView *
ActorAttachment_CreateMeterPartsSlot(u8, struct ContactPosition *, void *, s32, u32, s16 *, s32,
                                     s32, struct ActorAttachmentFollowView *, void *);
struct ActorAttachmentSlotView *
ActorAttachment_CreatePartsSlotWithCount(u8, struct ContactPosition *, void *, s32, u32, s16 *, s32,
                                         s32, struct ActorAttachmentFollowView *, void *);
s32 ActorAttachment_IsUnavailable(struct ActorAttachmentSlotView *);
#endif
