#include "link/wireless/link_indicator.h"

struct WirelessLinkIndicator *WirelessLinkIndicator_Get(void)
{
    return gWirelessLinkIndicator;
}

void WirelessLinkIndicator_SelectStrengthFrame(struct WirelessLinkIndicator *indicator,
                                               s32 strength)
{
    u32 frame;
    if (strength > LINK_STRENGTH_STRONG) {
        s32 phase = indicator->animationTick & 31;
        if (phase <= 7) {
            frame = LINK_INDICATOR_ONE_BAR;
        } else if (phase <= 15) {
            frame = LINK_INDICATOR_TWO_BARS;
        } else if (phase <= 23) {
            frame = LINK_INDICATOR_THREE_BARS;
        } else {
            frame = LINK_INDICATOR_FOUR_BARS;
        }
    } else if (strength > LINK_STRENGTH_MEDIUM) {
        s32 phase = indicator->animationTick & 31;
        if (phase <= 9) {
            frame = LINK_INDICATOR_ONE_BAR;
        } else if (phase <= 19) {
            frame = LINK_INDICATOR_TWO_BARS;
        } else {
            frame = LINK_INDICATOR_THREE_BARS;
        }
    } else if (strength > LINK_STRENGTH_WEAK) {
        s32 phase = indicator->animationTick & 31;
        if (phase <= 9) {
            frame = LINK_INDICATOR_NO_BARS;
        } else if (phase <= 19) {
            frame = LINK_INDICATOR_ONE_BAR;
        } else {
            frame = LINK_INDICATOR_TWO_BARS;
        }
    } else {
        s32 phase = indicator->animationTick & 31;
        if (phase <= 15) {
            frame = LINK_INDICATOR_ONE_BAR;
        } else {
            frame = LINK_INDICATOR_NO_BARS;
        }
    }
    indicator->animationTick++;
    if (frame != indicator->selectedFrame) {
        indicator->selectedFrame = frame;
        Anim_LoadKeyframe(&indicator->animation, &indicator->resource, frame, 0);
    }
}

/* WirelessLinkIndicator_UpdateChildStatus: Updates the indicator from child strength slot zero and shows it in child mode; hides it in parent mode */

void WirelessLinkIndicator_UpdateChildStatus(struct WirelessLinkIndicator *indicator)
{
    struct RfuLinkStatus *status = gRfuLinkStatus;
    if (status->parentChild == MODE_CHILD) {
        WirelessLinkIndicator_SelectStrengthFrame(indicator, status->strength[0]);
        indicator->animation.flags &= ~1;
    } else
        indicator->animation.flags |= 1;
}

void WirelessLinkIndicator_UpdateLinkStatus(struct WirelessLinkIndicator *indicator)
{
    if (!Wireless_GetStatus()) {
        s32 strength = 255;
        if (Wireless_IsSessionConnected()) {
            struct RfuLinkStatus *status = gRfuLinkStatus;
            if (status->parentChild == MODE_CHILD) {
                s32 slot = Wireless_GetConnectedParentSlot();
                strength = gRfuLinkStatus->strength[slot];
                WirelessLinkIndicator_SelectStrengthFrame(indicator, strength);
            } else {
                s32 index;
                for (index = 0; index <= 3; index++) {
                    if ((status->connSlotFlag >> index) & 1) {
                        if (strength > status->strength[index])
                            strength = status->strength[index];
                    }
                }
                if (!gRfuLinkStatus->connSlotFlag) {
                    WirelessLinkIndicator_SelectStrengthFrame(indicator, 0);
                } else {
                    WirelessLinkIndicator_SelectStrengthFrame(indicator, strength);
                }
            }
            indicator->animation.flags &= ~1;
        } else {
            indicator->animation.flags |= 1;
        }
    }
}

s32 WirelessLinkIndicator_Update(struct WirelessLinkIndicator *indicator)
{
    WirelessLinkIndicator_UpdateLinkStatus(indicator);
    ++indicator->frame;
    return 0;
}

s32 WirelessLinkIndicator_Destroy(struct WirelessLinkIndicator *indicator)
{
    Anim_Remove(&indicator->animation);
    gWirelessLinkIndicator = NULL;
    return 0;
}

s32 AnimSprite_InitLinked(void *, void *, u32, u32, u32, u32, u32, void *);

s32 WirelessLinkIndicator_Initialize(struct WirelessLinkIndicator *indicator)
{
    const struct ProjectedDisplayResource *resource;
    gWirelessLinkIndicator = indicator;
    resource = ScriptProc_Start(0xCB05, 0x7C8B);
    if (!resource) {
        return -1;
    }
    indicator->resource = *resource;
    ResourceHeader_Relocate(&indicator->resource, (void *)resource);
    AnimSprite_InitLinked(&indicator->animation, &indicator->resource, 34, 17, 0, 0, 60, NULL);
    return 0;
}

struct WirelessLinkIndicator *WirelessLinkIndicator_Create(void)
{
    struct WirelessLinkIndicator *indicator = WirelessLinkIndicator_Get();
    if (indicator)
        return indicator;
    indicator = Task_Create(11, sizeof(*indicator));
    if (indicator) {
        Task_SetCallbacks(indicator, (void (*)(void *))WirelessLinkIndicator_Update,
                          (void (*)(void *))WirelessLinkIndicator_Destroy);
        if (WirelessLinkIndicator_Initialize(indicator) < 0) {
            Task_Kill(indicator);
            return 0;
        }
    }
    return indicator;
}

void WirelessLinkIndicator_SetPosition(u32 x, u32 y)
{
    struct WirelessLinkIndicator *indicator = WirelessLinkIndicator_Create();
    if (indicator) {
        struct ProjectedDisplayEntry *animation = &indicator->animation;
        animation->position.x = x;
        animation->position.y = y;
    }
}
