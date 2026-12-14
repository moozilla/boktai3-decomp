#ifndef GUARD_MIMIC_STATES_H
#define GUARD_MIMIC_STATES_H

/* The Mimic's flags, actions, controls and animation slots, shared by mimic.c and the five
 * Mimic actions at the end of dog.c (docs/subsystems/monsters.md, "Mimic"). */

/* Mimic.flags. */
enum MimicFlag {
    /* Leaping back to the home position (Mimic_RouteHome) instead of at the target; set by a
     * give-up and by Mimic_ReturnAfterHit, cleared on waking and when it lands on its home cell
     * (Mimic_Land), where it closes again. */
    MIMIC_FLAG_RETURN_HOME = 0x1,
};

/* State 0, phase 0 (RoomActor.actionCallbacks = sMimicActionHandlers). Entries 1, 3, 5-7, 9
 * and 10 are the shared route steps (the same slots as the Dog's); 4 and 11-14 are empty. */
enum MimicAction {
    MIMIC_ACTION_WAIT_CLOSED = 0,       /* Mimic_WaitClosed */
    MIMIC_ACTION_OPEN = 2,              /* Mimic_Open */
    MIMIC_ACTION_RETURN_AFTER_HIT = 8,  /* Mimic_ReturnAfterHit */
    MIMIC_ACTION_LEAP = 15,             /* Mimic_Leap */
    MIMIC_ACTION_LAND = 16,             /* Mimic_Land */
    MIMIC_ACTION_GIVE_UP = 17,          /* Mimic_GiveUpChase */
};

/* The kind argument of SceneActorChase_SetControl for the Mimic's controls. */
enum MimicControlKind {
    MIMIC_CONTROL_CLOSED = 0,    /* onStanding, Mimic_PlayClosed */
    MIMIC_CONTROL_OPEN = 1,      /* onAlternateEntry, Mimic_PlayOpen */
    MIMIC_CONTROL_LEAP = 0x23,   /* Mimic_PlayLeap */
    MIMIC_CONTROL_LAND = 0x24,   /* Mimic_PlayLanding */
    MIMIC_CONTROL_GIVE_UP = 0x25, /* Mimic_PlayGiveUp */
    MIMIC_CONTROL_DROP = 0x26,   /* Mimic_PlayDrop (keyword 'f') */
};

/* Animation profile slots (SceneActorAnimation_SelectEntryFlags). 15 and 16 are low
 * confidence: 16 opens the chest and ends a landing next to a target, 15 ends one without. */
enum MimicAnimationSlot {
    MIMIC_ANIMATION_CLOSED = 0,
    MIMIC_ANIMATION_HIT = 3,
    MIMIC_ANIMATION_DEFEAT = 10,
    MIMIC_ANIMATION_LEAP = 14,
    MIMIC_ANIMATION_LAND_SHUT = 15,
    MIMIC_ANIMATION_OPEN = 16,
};

#endif
