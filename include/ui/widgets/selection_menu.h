#ifndef GUARD_SELECTION_MENU_H
#define GUARD_SELECTION_MENU_H
#include "ui/widgets/scene_input_panel.h"

/* Tentative actor/item combination menu, allocated as 0xDB4 bytes. */
struct SelectionMenu {
    struct Task task;
    u8 unknown18[4];
    u8 callbackPending, selectedSlot, choiceCount, repeatTicks;
    u8 horizontalChoice, choices[2], unknown23, statisticsPage;
    u8 unknown25[3];
    u32 frame;
    u8 unknown2C[8];
    u32 availableSlots;
    struct ContactPosition choiceTarget;
    u16 cancelScript, confirmScript;
    u8 graphicData[8];
    struct AnimSpriteResource panelResource, iconResource;
    struct DisplaySequenceSprite panel;
    u8 panelGraphics[0x1C];
    struct AnimSprite panels[2], cursors[3], markers[8];
    struct AnimSprite highlight, heading, icons[19];
    u8 result[16];
    void (*callback)(struct SelectionMenu *);
    const u8 *actorMessages, *itemMessages, *promptMessages;
};
struct SelectionMenuItem {
    u8 graphic, unknown1[9], available, unknownB[5];
};
struct SelectionMenuActor {
    u8 unknown0[2], level, unknown3[21];
    u32 restrictions[2];
};
extern struct SelectionMenuItem gConsumableDefinitions[];
extern struct SelectionMenuActor gEquipmentDefinitions[];
#endif
