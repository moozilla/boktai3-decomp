#include "bosses/ratatosk/ratatosk.h"
#include "engine/video/render.h"
#include "scene/actor/scene_event_dispatch.h"

u32 Ratatosk_GetBasePaletteBank(void *);
void CpuSet(const void *, void *, u32);
void Ratatosk_RefreshPalette(void *);
void ScaledShadow_Enable(void *);
void Ratatosk_PlayAttachmentEffect(void *, s32, s32, s32, s32, s32);
void Ratatosk_FireTrackingShot(void *, void *, s32);
void Ratatosk_FireTrackingShotSpread(void *, void *, s32);

/* A scene event command with its s16 arguments (SceneEventCommand::value onwards). */
struct RatatoskCommand {
    u16 id;
    u8 receiverKind, trigger;
    u16 unknown4;
    u8 kind, argumentCount;
    s16 args[3];
};
static inline void Palette_SelectResource(struct Ratatosk *p, u32 id)
{
    const u32 originalId = id;
    if (originalId == 0)
        p->animation.palette = p->paletteAlternate;
    else if (originalId == 501)
        p->animation.palette = p->paletteAlternate2;
    else {
        CpuSet(gPaletteBankData + (id *= 32), p->paletteBase, 0x04000008);
        p->animation.palette = p->paletteBase;
    }
}
// confidence=low: dispatches queued scene-message commands to Ratatosk states and effects.
void Ratatosk_DispatchSceneCommands(struct Ratatosk *p)
{
    struct Ratatosk *actor = p;
    struct SceneEventReceiver *receiver = &p->base.messages.queue;
    struct ContactPosition position;
    s32 i;
    i = 0;
    if (i < receiver->count[gSceneEventDispatchState->phase])
        do {
            struct SceneEventDispatchState *dispatch = gSceneEventDispatchState;
            struct RatatoskCommand *command = (void *)receiver->pending[dispatch->phase][i];
            SceneMessages_SetPendingTrigger(receiver, (struct SceneEventCommand *)command);
            switch (command->kind) {
                case 0:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_STAND);
                    break;
                case 1:
                    actor->base.savedFacing = (command->args[0] + 5) << 5;
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_IDLE);
                    break;
                case 3:
                    actor->base.savedFacing = (command->args[0] + 5) << 5;
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_IDLE_EIGHT_WAY);
                    break;
                case 4:
                    actor->base.savedFacing = (command->args[0] + 5) << 5;
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_STRETCH);
                    break;
                case 10:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_KNOCKBACK);
                    break;
                case 11:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_DEFEAT);
                    break;
                case 12:
                    p->destination.x = command->args[0];
                    p->destination.y = command->args[1];
                    p->destination.z = command->args[2];
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_DASH);
                    break;
                case 19:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_POSE);
                    break;
                case 37:
                    p->paletteToggle = 0;
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_RAISE_RING);
                    break;
                case 38:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_LASH);
                    break;
                case 39:
                    p->paletteToggle = 1;
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_RAISE_RING);
                    break;
                case 40:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_TWIRL_THEN_IDLE);
                    break;
                case 41:
                    p->stateParameter = command->args[0];
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_GESTURE);
                    break;
                case 42:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_POSE_VARIANT);
                    break;
                case 43:
                    if (command->args[0] == 0)
                        Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                             RATATOSK_SCRIPTED_VANISH_THEN_STAND);
                    else
                        Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                             RATATOSK_SCRIPTED_APPEAR_THEN_IDLE);
                    break;
                case 15: {
                    s32 paletteValue;
                    if (command->args[0] == 0) {
                        p->blendStep = 0;
                        p->blendMode = 0;
                        p->blendBank = Ratatosk_GetBasePaletteBank(p);
                        Palette_SelectResource(p, Ratatosk_GetBasePaletteBank(p));
                    } else {
                        paletteValue = command->args[1];
                        if (paletteValue == 0)
                            Ratatosk_SetPaletteEffect(p, 3, 501, 5);
                        else
                            Ratatosk_SetPaletteEffect(p, 3, 500, 5);
                    }
                    Trigger_ConsumePending(&actor->base.messages, 1);
                    break;
                }
                case 16: {
                    s32 paletteValue = command->args[0];
                    if (paletteValue == 0)
                        Ratatosk_SetPaletteEffect(p, 1, 498, 5);
                    else {
                        paletteValue = command->args[1];
                        if (paletteValue == 0)
                            Ratatosk_SetPaletteEffect(p, 2, 501, 5);
                        else
                            Ratatosk_SetPaletteEffect(p, 2, 500, 5);
                    }
                    Trigger_ConsumePending(&actor->base.messages, 1);
                    break;
                }
                case 9:
                    Ratatosk_PlayAttachmentEffect(actor, command->args[0], 180, 180, 250, 100);
                    Trigger_ConsumePending(&actor->base.messages, 1);
                    break;
                case 2:
                    actor->base.body.position.x = command->args[0];
                    actor->base.body.position.y = command->args[1];
                    actor->base.body.position.z = command->args[2];
                    p->animation.position.x = actor->base.body.position.x;
                    p->animation.position.y = actor->base.body.position.y + p->distance;
                    p->animation.position.z = actor->base.body.position.z;
                    Trigger_ConsumePending(&actor->base.messages, 1);
                    break;
                case 5:
                    actor->base.savedFacing = (command->args[0] + 5) << 5;
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_TURN);
                    break;
                case 7:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_FADE_SHAKE_THEN_IDLE);
                    break;
                case 8:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_SHAKE_THEN_STAND);
                    break;
                case 44:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_CHAKRAM_POSE);
                    break;
                case 45:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_CHAKRAM_POSE_SHORT);
                    break;
                case 46:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_HURT_POSE);
                    break;
                case 47:
                    position.x = actor->base.body.position.x;
                    position.y = actor->base.body.position.y;
                    position.z = actor->base.body.position.z;
                    Ratatosk_FireTrackingShot(p, &position, command->args[0]);
                    Trigger_ConsumePending(&actor->base.messages, 1);
                    break;
                case 48:
                    position.x = actor->base.body.position.x;
                    position.y = actor->base.body.position.y;
                    position.z = actor->base.body.position.z;
                    Ratatosk_FireTrackingShotSpread(p, &position, command->args[0]);
                    Trigger_ConsumePending(&actor->base.messages, 1);
                    break;
                case 49:
                    p->shotTarget.x = command->args[0];
                    p->shotTarget.y = command->args[1];
                    p->shotTarget.z = command->args[2];
                    Trigger_ConsumePending(&actor->base.messages, 1);
                    break;
                case 50:
                    Ratatosk_StartAction(actor, RATATOSK_MODE_SCRIPTED, 0,
                                         RATATOSK_SCRIPTED_WHIP_SPIN);
                    break;
            }
            Ratatosk_RefreshPalette(p);
            AnimSprite_Show(&p->animation);
            ScaledShadow_Enable(&p->shadow);
        } while (++i < receiver->count[gSceneEventDispatchState->phase]);
}
