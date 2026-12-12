#include "link/wireless/wireless_controller.h"
#include "link/wireless/peer_panel.h"
#include "engine/input.h"
#include "engine/video/display_sprite_playback.h"

void WirelessPeerMenu_InitBackground(struct WirelessPeerMenu *menu, int layer)
{
    struct PaletteResource *palette;
    void *resource = ScriptProc_Start(0xC091, 0xCF15);
    menu->background = resource;
    Bg_SetupLayers(1, 0, resource, 0, 0, 1, &layer);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    palette = ScriptProc_Start(0x92B3, 0x26BB);
    CpuSet(palette->banks, gBgPaletteBuffer, 256);
}
const struct WirelessPeerStyle gWirelessPeerPanelStyles[] = {
    {22842, 0, 0, 0, 0x30, 0x20, {0, 0, 0}}, {22842, 1, 0x19, 0, 0xA0, 0x20, {0, 0, 0}}};

int WirelessPeerPanel_Init(struct WirelessPeerMenu *owner, struct WirelessPeerPanel *panel,
                           int kind)
{
    void *resource;
    struct DisplaySequenceState animation;
    int i;

    resource = ScriptProc_Start(0x922E, 0x4BBF);
    AnimData_Load(panel->graphics, gWirelessPeerPanelStyles[kind].resource);
    AnimData_SelectPaletteBank(panel->graphics, gWirelessPeerPanelStyles[kind].paletteBank +
                                                    WIRELESS_PEER_PALETTE_BASE);
    Sprite_Init(&panel->sprite, panel->graphics,
                gWirelessPeerPanelStyles[kind].priority | WIRELESS_PEER_SPRITE_FLAGS);
    Anim_RestartSequence(&animation, resource, gWirelessPeerPanelStyles[kind].animation, 0, 0);
    PlayerCue_StepSequenceEnded(&panel->sprite, &animation);
    panel->sprite.priority = 1;
    panel->sprite.position.x = gWirelessPeerPanelStyles[kind].x;
    panel->sprite.position.y = gWirelessPeerPanelStyles[kind].y;
    for (i = 0; i < 5; i++)
        AnimSprite_InitLinked(&panel->digits[i], &owner->digitResource, 0, 17, 1, 0, 60, NULL);
    panel->active = 0;
    panel->name[0] = 0;
    panel->confirmationName[0] = 0;
    return 0;
}

void WirelessPeerPanel_Destroy(void *owner, struct WirelessPeerPanel *panel)
{
    int i;
    Sprite_Remove(&panel->sprite);
    for (i = 0; i < 5; i++)
        Anim_Remove(&panel->digits[i]);
}

u32 WirelessPeerPanel_SetAvailable(void *owner, struct WirelessPeerPanel *panel)
{
    panel->sprite.flags &= ~1;
}

u32 WirelessPeerPanel_SetUnavailable(void *owner, struct WirelessPeerPanel *panel)
{
    panel->sprite.flags |= 1;
}

int WirelessPeerPanel_SetNameFromPacket(struct WirelessPeerMenu *owner,
                                        struct WirelessPeerPanel *panel, int peer, int player,
                                        const u8 *packet)
{
    const struct WirelessPeerRoster *roster = (const void *)packet;
    void *name = WirelessExchange_GetPeerEntry(peer);
    panel->flags = 0;
    CpuFill32(0, owner->scratch, sizeof(u32));
    Memory_Copy(owner->scratch, roster->names[player], 16);
    WirelessText_DecodeString(owner->scratch, panel->name, 8);
    Memory_Copy(name, panel->name, 16);
    TextWindow_Refresh(owner->windows[peer], peer + 3);
}

int WirelessPeerPanel_ClearName(struct WirelessPeerMenu *owner, struct WirelessPeerPanel *panel,
                                int peer)
{
    void *name = WirelessExchange_GetPeerEntry(peer);
    int i;
    panel->flags = 0;
    for (i = 0; i < 16; i++)
        panel->name[i] = 0;
    Memory_Copy(name, panel->name, 16);
    TextWindow_Refresh(owner->windows[peer], peer + 3);
}

int WirelessPeerMenu_GetFirstConnectedPlayer(const u8 *handshake)
{
    int slots = Wireless_GetConnectedSlotMask();
    int i;
    for (i = 0; i < 4; i++) {
        if ((slots >> i) & 1) {
            return i + 1;
        }
    }
    return 0;
}

void WirelessPeerPanel_Update(struct WirelessPeerMenu *menu, struct WirelessPeerPanel *panel,
                              int index)
{
    const u8 *status = Wireless_GetPeerHandshakeData();
    int peer;
    if (!index) {
        int value = Wireless_GetLocalSessionId();
        Anim_DrawDecimalDigits(panel->digits, &menu->digitResource, value, 5, 0, 24, 70, 8, 0);
        WirelessPeerPanel_SetAvailable(menu, panel);
    } else if (Wireless_GetConnectedSlotMask()) {
        WirelessPeerPanel_SetAvailable(menu, panel);
    } else {
        WirelessPeerPanel_SetUnavailable(menu, panel);
    }
    if (status) {
        peer = WirelessPeerMenu_GetFirstConnectedPlayer(status);
        if (!index) {
            if (!panel->active) {
                void *name = WirelessExchange_GetPeerEntry(0);
                CpuFill32(0, menu->scratch, sizeof(u32));
                Memory_Copy(name, gGameState->playerName, 16);
                Memory_Copy(panel->name, gGameState->playerName, 16);
                TextWindow_Refresh(menu->windows[0], 3);
                panel->active = 1;
            }
        } else if (peer) {
            if (!panel->active) {
                WirelessPeerPanel_SetNameFromPacket(menu, panel, index, peer, status);
                panel->active = 1;
            }
        } else if (panel->active) {
            WirelessPeerPanel_ClearName(menu, panel, index);
            panel->active = 0;
        }
    }
}

static inline void WirelessPeerMenu_SetState(struct WirelessPeerMenu *menu, u8 state)
{
    menu->state = state;
    menu->entered = 1;
    menu->timer = 0;
}

void WirelessPeerMenu_UpdateCancelInput(struct WirelessPeerMenu *menu)
{
    if (menu->entered)
        menu->entered = 0;
    if (menu->timer > 15) {
        if (Wireless_IsSessionActive()) {
            if (gPadState[0].pressed & B_BUTTON) {
                Wireless_RequestAdvanceConnection();
                WirelessPeerMenu_SetState(menu, 7);
            }
        } else {
            if (gPadState[0].pressed & L_BUTTON) {
                Wireless_RequestAdvanceConnection();
                WirelessPeerMenu_SetState(menu, 7);
            }
        }
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdateDismissibleNotice(struct WirelessPeerMenu *menu)
{
    if (menu->entered) {
        menu->entered = 0;
        TextWindow_Refresh(menu->windows[2], 2);
        Sound_PlaySong(402);
    }
    if (menu->timer > 35) {
        if (gPadState[0].pressed & (A_BUTTON | B_BUTTON)) {
            Wireless_RequestAdvanceConnection();
            WirelessPeerMenu_SetState(menu, 7);
        }
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdatePeerConfirmation(struct WirelessPeerMenu *menu)
{
    u8 connected = Wireless_GetConnectedSlotMask();
    struct WirelessPeerPanel *remote;
    int i;
    if (menu->entered) {
        menu->entered = 0;
        TextWindow_Refresh(menu->windows[2], 7);
        menu->previousSlots = 255;
    }
    if (connected != menu->previousSlots) {
        remote = &menu->panels[1];
        if (connected && (connected == gRfuLinkStatus->connSlotFlag)) {
            if (Wireless_GetPeerHandshakeData()) {
                u8 *name;
                struct AnimSprite *digits;
                int bit;
                i = 0;
                bit = gRfuLinkStatus->connSlotFlag;
                bit &= 1;
                name = menu->panels[1].confirmationName;
                digits = menu->panels[1].digits;
                if (!bit) {
                    while (++i < 4) {
                        if ((gRfuLinkStatus->connSlotFlag >> i) & 1) {
                            break;
                        }
                    }
                }
                remote = &menu->panels[1];
                Memory_Clear(name, 24);
                WirelessText_DecodeString(gRfuLinkStatus->partner[i].gname, name, 11);
                {
                    u8 *packet = gRfuLinkStatus->partner[i].gname;
                    int value = packet[11] | (packet[12] << 8);
                    Anim_DrawDecimalDigits(digits, &menu->digitResource, value, 5, 0, 136, 70, 8,
                                           0);
                }
                for (i = 0; i < 5; i++) {
                    (remote->digits + i)->flags &= ~1;
                }
                TextWindow_SetString(menu->windows[2], 2, remote->confirmationName);
                Sound_PlaySong(495);
            }
            TextWindow_Refresh(menu->windows[2], 8);
        } else {
            TextWindow_Refresh(menu->windows[2], 7);
            for (i = 0; i < 5; i++) {
                (remote->digits + i)->flags |= 1;
            }
        }
        menu->previousSlots = connected;
    }
    if ((gPadState[0].pressed & A_BUTTON) && connected) {
        Wireless_RequestAdvanceConnection();
    }
    if (gPadState[0].pressed & B_BUTTON) {
        if (connected) {
            Wireless_RequestDisconnectPeer();
        } else {
            Wireless_RequestAdvanceConnection();
            WirelessPeerMenu_SetState(menu, 7);
        }
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdateStatusNotice(struct WirelessPeerMenu *menu)
{
    if (menu->entered) {
        menu->entered = 0;
        TextWindow_Refresh(menu->windows[2], 9);
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdatePeerUnavailable(struct WirelessPeerMenu *menu)
{
    if (menu->entered) {
        struct WirelessPeerPanel *remote;
        int i;
        menu->entered = 0;
        remote = &menu->panels[1];
        TextWindow_Refresh(menu->windows[2], 6);
        for (i = 0; i < 5; i++) {
            (remote->digits + i)->flags |= 1;
        }
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdateSearchRestartNotice(struct WirelessPeerMenu *menu)
{
    if (menu->entered != 0) {
        menu->entered = 0;
        TextWindow_Refresh(menu->windows[WIRELESS_PEER_NOTICE_WINDOW],
                           WIRELESS_PEER_SEARCH_RESTART_TEXT);
        Sound_PlaySong(WIRELESS_PEER_NOTICE_SOUND);
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdateResetAfterErrorNotice(struct WirelessPeerMenu *menu)
{
    if (menu->entered != 0) {
        menu->entered = 0;
        TextWindow_Refresh(menu->windows[WIRELESS_PEER_NOTICE_WINDOW],
                           WIRELESS_PEER_RESET_AFTER_ERROR_TEXT);
        Sound_PlaySong(WIRELESS_PEER_NOTICE_SOUND);
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdateExit(struct WirelessPeerMenu *menu)
{
    if (menu->entered != 0) {
        menu->entered = 0;
        Sound_PlaySong(0xde);
        Wireless_RequestResetConnection();
    }
    if (menu->timer == 4) {
        ScreenTransition_SendCommand(3, 4, 4, 4, menu->timer, 0xFFFF, 0);
    }
    if (menu->timer == 0x18) {
        if (menu->completionProcedure != 0)
            Script_Call(menu->completionProcedure, 0);
    }
    menu->timer++;
}

void WirelessPeerMenu_UpdateConnectionState(struct WirelessPeerMenu *menu)
{
    s32 operation = Wireless_GetOperation();
    if (menu->state != 7) {
        if (operation != menu->operation) {
            switch (operation) {
                case 27:
                    WirelessPeerMenu_SetState(menu, 1);
                    break;
                case 7:
                    WirelessPeerMenu_SetState(menu, 2);
                    break;
                case 9:
                    WirelessPeerMenu_SetState(menu, 3);
                    break;
                case 11:
                    WirelessPeerMenu_SetState(menu, 4);
                    break;
                case 28:
                    WirelessPeerMenu_SetState(menu, 5);
                    break;
                case 29:
                    WirelessPeerMenu_SetState(menu, 6);
                    break;
            }
        }
        menu->operation = operation;
    }
}
