#ifndef GUARD_UI_TITLE_TUTORIAL_OTENKO_H
#define GUARD_UI_TITLE_TUTORIAL_OTENKO_H

#include "engine/task.h"
#include "engine/video/display_sequence.h"
#include "engine/video/sprite.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/contact_position.h"

/* Title-tutorial Otenko (081E34C4-081EA78C, src/ui/title/tutorial_otenko.c).
 *
 * The sunflower that floats beside the text of the tutorial demos ("解説デモ") the title screen
 * plays when it is left alone, and that the Options screen replays. One task, a singleton
 * (gTutorialOtenko), created by script command 8AAB and driven by the commands listed in
 * docs/subsystems/ui.md. Measured on 2026-12-14 in the title demo (ShinBok2 save, frames
 * 11900-15400): the controller lives at 020021C4; mode, phase, animation, mirrored, bob and the
 * curve fields below were watched there. Fields marked (low) were not seen changing.
 *
 * The object also carries sixteen hint markers (struct TutorialOtenkoMarker): field spots the
 * player can face and press A at to call Otenko. No shipped script creates one (command A3AA is
 * never used), so that half is read from the code only. */

/* Sprite graphics block AnimData_Load fills (resource 97D3 for Otenko, A850 for a marker). */
struct TutorialOtenkoGraphics {
    u8 header[12];      /* the palette bank buffer AnimData_SelectPaletteBank writes */
    const u16 *palette; /* active 16-color palette */
    u8 unknown10[12];
};

/* TutorialOtenko.mode: which handler runs each frame (TutorialOtenko_UpdateMode). */
enum TutorialOtenkoMode {
    TUTORIAL_OTENKO_MODE_INACTIVE,   /* nothing runs; TutorialOtenko_Update returns early */
    TUTORIAL_OTENKO_MODE_MARKERS,    /* hidden; the hint markers wait for the player */
    TUTORIAL_OTENKO_MODE_MOTION,     /* a move or entrance: sTutorialOtenkoMotionHandlers[phase] */
    TUTORIAL_OTENKO_MODE_EXPRESSION, /* at rest, a face: sTutorialOtenkoExpressionHandlers[phase] */
};

/* Phases of TUTORIAL_OTENKO_MODE_MARKERS. TutorialOtenko_UpdateMarkers does not read them; they
 * record why Otenko is away. */
enum TutorialOtenkoMarkersPhase {
    TUTORIAL_OTENKO_MARKERS_PLACED = 1, /* a plain or switch marker was placed */
    TUTORIAL_OTENKO_MARKERS_AWAY,       /* a marker was activated, or Otenko hid */
    TUTORIAL_OTENKO_MARKERS_SWITCHED,   /* a switch marker was activated */
    TUTORIAL_OTENKO_MARKERS_GLOWING,    /* a glowing marker was placed */
};

/* Phases of TUTORIAL_OTENKO_MODE_MOTION. */
enum TutorialOtenkoMotion {
    TUTORIAL_OTENKO_MOTION_HOVER,               /* animation 0, bobbing in place */
    TUTORIAL_OTENKO_MOTION_APPEAR_IN_FIELD, /* animation 1 in the field, then hover, shadow on */
    TUTORIAL_OTENKO_MOTION_APPEAR_ON_SCREEN, /* animation 1 at half size on screen, then smile */
    TUTORIAL_OTENKO_MOTION_APPEAR_AT_MARKER, /* animation 1 above a marker, song 286, then fly */
    TUTORIAL_OTENKO_MOTION_APPEAR_AT_MARKER_QUIETLY, /* the same without the song */
    TUTORIAL_OTENKO_MOTION_SHOW_IN_FIELD, /* show in the field at once, shadow on (low) */
    TUTORIAL_OTENKO_MOTION_SHOW_AT_REST,        /* appear full size on screen (title demo start) */
    TUTORIAL_OTENKO_MOTION_HIDE,                /* hide and rearm the markers */
    TUTORIAL_OTENKO_MOTION_FLY_TO_REST,         /* 32-frame arc to the rest corner */
    TUTORIAL_OTENKO_MOTION_FLY_TO_POINT,        /* 32-frame arc to a script point */
    TUTORIAL_OTENKO_MOTION_WALK_TO_TARGET,      /* walk on the ground to a script point */
    TUTORIAL_OTENKO_MOTION_PALETTE_FADE,        /* animation 11, palette fade in */
    TUTORIAL_OTENKO_MOTION_PALETTE_FADE_BACK,   /* animation 19, palette fade back */
    TUTORIAL_OTENKO_MOTION_SIGNAL,              /* animation 18, then run completionScript */
    TUTORIAL_OTENKO_MOTION_GLOW,                /* animation 12, glowing palette 346 */
    TUTORIAL_OTENKO_MOTION_BURST,               /* blink faster and faster, burst, hide */
};

/* Phases of TUTORIAL_OTENKO_MODE_EXPRESSION. Phase N plays animation N + 1 of the table at
 * TutorialOtenko.animationTable while Otenko bobs at rest. Faces seen in the title demo
 * (phases 1, 2, 3, 5, 6) and by setting the phase there (4, 7, 8, 9, 10, 11, 13). */
enum TutorialOtenkoExpression {
    TUTORIAL_OTENKO_EXPRESSION_NONE,
    TUTORIAL_OTENKO_EXPRESSION_SMILE,      /* animation 2: open eyes, smiling */
    TUTORIAL_OTENKO_EXPRESSION_TALK,       /* animation 3: mouth opening and closing */
    TUTORIAL_OTENKO_EXPRESSION_GRIN,       /* animation 4: eyes squeezed, tilted */
    TUTORIAL_OTENKO_EXPRESSION_STERN,      /* animation 5: frowning brows */
    TUTORIAL_OTENKO_EXPRESSION_DOZE,       /* animation 6: eyes shut, slow bob; also after idling */
    TUTORIAL_OTENKO_EXPRESSION_WORRY,      /* animation 7: knitted brows */
    TUTORIAL_OTENKO_EXPRESSION_DISMAY,     /* animation 8 (low: read from a small render) */
    TUTORIAL_OTENKO_EXPRESSION_SURPRISE,   /* animation 9: wide eyes, then a hop */
    TUTORIAL_OTENKO_EXPRESSION_VANISH,     /* animation 10: becomes a ball of light, then hides */
    TUTORIAL_OTENKO_EXPRESSION_GROW,       /* scale up to full size */
    TUTORIAL_OTENKO_EXPRESSION_SHRINK,     /* scale down to half size */
    TUTORIAL_OTENKO_EXPRESSION_JINGLE,     /* not a phase: TutorialOtenko_SetExpression plays song 288 */
    TUTORIAL_OTENKO_EXPRESSION_FADE,       /* animation 11 with the palette fade */
    TUTORIAL_OTENKO_EXPRESSION_RELEASE,    /* not a phase: SetExpression clears script control */
};

/* Frames of idling before Otenko dozes. */
#define TUTORIAL_OTENKO_NIGHT_IDLE_DELAY (30 * 60)
#define TUTORIAL_OTENKO_DAY_IDLE_DELAY (3 * 60 * 60)

/* Where Otenko rests, in screen coordinates (the lower left of the text box in the demo). */
#define TUTORIAL_OTENKO_REST_X 25
#define TUTORIAL_OTENKO_REST_Y 102

/* The name (message id) a command uses when it has to create Otenko itself: the key of the
 * scene NPC Otenko_CreateFromScript (BB34). The title demo passes 9D13 to 5B01 instead. */
#define TUTORIAL_OTENKO_DEFAULT_NAME 0xBB34

/* Palette banks of Otenko's sprite (AnimData_SelectPaletteBank). Read from the code: NORMAL at
 * every entrance, FADED after TutorialOtenkoPalette_BeginFade, GLOW in the glowing pose. */
#define TUTORIAL_OTENKO_PALETTE_NORMAL 343
#define TUTORIAL_OTENKO_PALETTE_FADED 344
#define TUTORIAL_OTENKO_PALETTE_GLOW 346

/* Songs, named from where they play (not listened to). */
#define SE_TUTORIAL_OTENKO_APPEAR 286 /* appearing, and on activating a marker */
#define SE_TUTORIAL_OTENKO_VANISH 287 /* turning into light */
#define SE_TUTORIAL_OTENKO_CHIME 288  /* 12 frames after a marker, by day; SetExpression 12 */

/* Script-call handles (completionScript, ...) are procedure ids passed to Script_Call. */

/* TutorialOtenkoMarker.control bits. */
#define TUTORIAL_OTENKO_MARKER_ENTERED 1 /* the callback runs its first frame (cleared by it) */
#define TUTORIAL_OTENKO_MARKER_FREE 2    /* not yet configured by a script */
#define TUTORIAL_OTENKO_MARKER_ACTIVE 4  /* configured; its callback runs */
#define TUTORIAL_OTENKO_MARKER_GLOWING 8 /* marker type 1 */
#define TUTORIAL_OTENKO_MARKER_SWITCH 16 /* marker type 2: activating it releases instead */

struct TutorialOtenko;
struct TutorialOtenkoMarker;
typedef void (*TutorialOtenkoMarkerFn)(struct TutorialOtenko *, struct TutorialOtenkoMarker *);

/* The marker's own state, after the sprite data (0xAC-0xDB of the marker). The placing command
 * reaches it through one pointer, so it is a block of its own. */
struct TutorialOtenkoMarkerState {
    TutorialOtenkoMarkerFn callback;         /* 0x00 (0xAC) */
    u8 index;                                /* 0x04 (0xB0): slot number */
    u8 control;                              /* 0x05 (0xB1): TUTORIAL_OTENKO_MARKER_* */
    u8 orientation;                          /* 0x06 (0xB2): 'r': 0 faces along z, else along x */
    u8 controlFlag;                          /* 0x07 (0xB3): 'A': script control flag set on use */
    u8 highlight;                            /* 0x08 (0xB4): 0-10, rises while it is the nearest */
    u8 unknownB5[3];
    s32 regionCount;                         /* 0x0C (0xB8): 'm' list, else the region holding it */
    s32 regions[4];                          /* 0x10 (0xBC): shown only while the player is in one */
    u8 unknownCC[2];
    u8 flyVariant;                           /* 0x22 (0xCE): 'u', copied to TutorialOtenko.flyVariant */
    u8 countdown;                            /* 0x23 (0xCF): decremented each frame while nonzero */
    u16 paletteBank;                         /* 0x24 (0xD0): 104 or 107; +1 and +2 are the highlights */
    u8 unknownD2[2];
    s32 distanceSquared;                     /* 0x28 (0xD4): to the player, this frame */
    u8 inRange;                              /* 0x2C (0xD8): close, facing and level this frame */
    u8 unknownD9[3];
};

/* A hint marker (0xDC bytes): a sprite on the floor. When the player stands within
 * TutorialOtenko.interactionRadius, faces it and presses A, startScript runs and Otenko pops out
 * of it (TutorialOtenko_TryInteraction). Read from the code only (no shipped script places one). */
struct TutorialOtenkoMarker {
    struct DisplaySequenceSprite sprite;     /* 0x00: drawn 60 units in front of `world` */
    struct TutorialOtenkoGraphics graphics;  /* 0x2C */
    struct ContactPosition world;            /* 0x48: where the player must stand next to */
    u8 unknown50[0x54];
    u32 completionScript;                    /* 0xA4: 'C', copied to Otenko when he appears */
    u32 startScript;                         /* 0xA8: 'a', run when the player activates it */
    struct TutorialOtenkoMarkerState state;  /* 0xAC */
};

typedef char TutorialOtenkoMarkerSizeCheck[sizeof(struct TutorialOtenkoMarker) == 0xDC ? 1 : -1];

/* Otenko's own sprite and what draws it (0xDDC-0xE7A of struct TutorialOtenko). The bob reaches
 * bobStep from the sprite (TutorialOtenko_Bob), so the two belong to one block. */
struct TutorialOtenkoFigure {
    struct DisplaySequenceSprite sprite;    /* 0x00 (0xDDC) */
    struct TutorialOtenkoGraphics graphics; /* 0x2C (0xE08): resource 97D3 */
    struct DisplaySequenceState anim;       /* 0x48 (0xE24) */
    u8 shadow[0x40];                        /* 0x58 (0xE34): Shadow_Initialize block */
    void *animationTable;                   /* 0x98 (0xE74): resource 922E, type C6A0 */
    u16 bobTimer;                           /* 0x9C (0xE78): counts frames; the bob moves every 4th */
    s8 bobStep;                             /* 0x9E (0xE7A): added to y (measured +1/-1) */
};

struct Player;

struct TutorialOtenko {
    struct Task task;
    struct Player *owner;                       /* 0x18: player 0 */
    struct TutorialOtenkoMarker markers[16];    /* 0x1C */
    struct TutorialOtenkoFigure figure;         /* 0xDDC: Otenko himself */
    u16 counter;                                /* 0xE7C: (low) only cleared */
    u8 unknownE7E[2];
    struct SceneActorBody body;                 /* 0xE80: registered under messageId */
    s16 deltaX, deltaY, deltaZ;                 /* 0xEC8: per-step move, or the arc's span */
    u8 unknownECE[2];
    s16 targetX, targetY, targetZ;              /* 0xED0 */
    u8 unknownED6[2];
    s16 startX, startY, startZ;                 /* 0xED8: where an arc began */
    u8 unknownEDE[2];
    struct ContactPosition bodyPosition;        /* 0xEE0: copied into body each motion frame */
    u16 fadeTo[16];                             /* 0xEE8: palette 1 of the graphics */
    u16 fadeFrom[16];                           /* 0xF08: palette 0 of the graphics */
    u16 fadeOutput[16];                         /* 0xF28: the blend, shown while fading */
    const u16 *savedPalette;                    /* 0xF48 */
    s16 fadeStep;                               /* 0xF4C: 0..fadeLength (measured) */
    u16 fadeLength;                             /* 0xF4E: 50 */
    u32 completionScript;                       /* 0xF50: run when the current move ends */
    u32 fadeScript;                             /* 0xF54: run when a fade or signal ends */
    u8 animationDone;                           /* 0xF58: DisplaySequence_StepSprite's result */
    u8 animation;                               /* 0xF59: the animation last started */
    u16 mode : 4;                               /* 0xF5A: enum TutorialOtenkoMode */
    u16 phase : 12;
    u16 oldMode;                                /* 0xF5C */
    u16 interactionRadius;                      /* 0xF5E: 200; marker reach */
    u16 heading;                                /* 0xF60: 0-255 toward the target */
    s16 markerHeading;                          /* 0xF62: -64 or 64 from the last marker */
    u8 entryPending;                            /* 0xF64: bit 0: the phase just changed */
    u8 entrance;                                /* 0xF65: 's' of command 5B01, picks the first move */
    u8 directionRow;                            /* 0xF66: animation row for 8-way facing */
    s8 targetFacing;                            /* 0xF67: 'd', -1 keeps the walking direction */
    u8 facing;                                  /* 0xF68: 0-7 */
    s8 bend;                                    /* 0xF69: +1 or -1, which way an arc bows */
    u8 controlFlag;                             /* 0xF6A: 'A', for ScriptUtility_SetControlFlag */
    u8 flip;                                    /* 0xF6B: mirror the walking row */
    u8 mirrored;                                /* 0xF6C: 'r' of 30A3: mirror the faces (measured) */
    u8 entranceMirrored;                        /* 0xF6D: 'r' of 5B01: mirror the entrances */
    u8 unknownF6E;
    u8 isDaytime;                               /* 0xF6F: grow to full size after flying */
    u8 unknownF70[6];
    u8 releaseControl;                          /* 0xF76: clear script control after vanishing */
    u8 flyVariant;                              /* 0xF77: rest height after flying (0: 102) */
    u8 unknownF78[2];
    u16 restY;                                  /* 0xF7A: y saved when dozing starts */
    u8 heightSettled;                           /* 0xF7C */
    u8 woken;                                   /* 0xF7D: input arrived while dozing */
    u16 savedPhase;                             /* 0xF7E: expression to return to */
    u16 blinkTimer;                             /* 0xF80 */
    s16 blinkInterval;                          /* 0xF82: shrinks from 15 to 0, then burst */
    u16 idleDelay;                              /* 0xF84: frames of no input before dozing */
    u8 savedFrame, savedTimer;                  /* 0xF86: playback kept across expressions */
    u8 jingleDelay;                             /* 0xF88 */
    s8 nearestMarker;                           /* 0xF89: -1 if none in range */
    u16 messageId;                              /* 0xF8A: script name; a 0 message kills it */
    void (*paletteFn)(struct TutorialOtenko *); /* 0xF8C: fade step, if fading */
    void (*idleFn)(struct TutorialOtenko *);    /* 0xF90: rest, idle-wait and doze steps */
    void (*scaleFn)(struct TutorialOtenko *);   /* 0xF94: grow step, if growing */
    void (*soundFn)(struct TutorialOtenko *);   /* 0xF98: delayed jingle */
    s32 timer;                                  /* 0xF9C */
    u32 frameCount;                             /* 0xFA0: frames since creation */
};

typedef char TutorialOtenkoSizeCheck[sizeof(struct TutorialOtenko) == 0xFA4 ? 1 : -1];

#endif /* GUARD_UI_TITLE_TUTORIAL_OTENKO_H */
