#ifndef GUARD_SCENE_HUD_DISPLAY_H
#define GUARD_SCENE_HUD_DISPLAY_H
#include "ui/hud/scene_hud_map.h"
#include "engine/video/display_animation.h"
#include "ui/widgets/scene_input.h"
#include "scene/collision/contact_actor.h"
#include "engine/math/scene_vec.h"
#include "scene/scene_value_equipment.h"
#include "effects/projectiles/contact_swarm_sprite.h"
#include "engine/video/render.h"
#include "ui/hud/field_hud_widgets.h"
#include "engine/task.h"
#include "engine/video/sprite_oam.h"

struct SpriteEffectTileResource;
struct DarkLoanScreen;

struct SceneHudControlAnimation {
    u8 unknown0[8];
    u32 flags;
    u8 unknownC[0x14];
};
struct SceneHudWidgetMotion {
    struct ContactPosition from, to;
    s16 bendX, bendY;
    u8 unknown14[4];
    u16 timer, duration;
    u8 active, unknown1D[3];
};
/* View of the input grid at SceneHudState + 0x4384; rows overlap auxiliary selectors. */
struct SceneHudActionGrid {
    u8 flags;
    u8 unknown1[2];
    u8 current;
    u8 unknown4[5];
    u8 saved;
    u8 unknownA[2];
    u8 cells[9][4];
};
struct SceneHudTertiaryOption {
    u8 slot;
    s8 icon;
    u8 unknown2[2];
};
struct SceneHudPrimaryOption {
    s8 value;
    s8 icon; /* above five: drawn as an attribute icon directly */
    u8 unknown2[2];
};
struct SceneHudSecondaryOption {
    s8 value, unlockIndex;
    u8 enabled, icon;
    s32 actionValue;
};
/* View of the stride-eight secondary option records at SceneHudState + 0xDA8. */
struct SceneHudSecondaryView {
    u8 unknown0[0xDA8];
    struct SceneHudSecondaryOption options[16];
};
struct SceneHudNavigationPage {
    u8 map;
    u8 layerScreen, focusX, focusY, widthTiles, heightTiles;
    s8 neighbors[4];
    u8 solidLinks;
    s8 alternate[4];
    u8 message;
};

/* Where a floor is drawn: its navigation page and tile position on that page. */
struct MapFloorLocation {
    u8 page, x, y, pad;
};

struct MapMenuMarker {
    u8 type, page, x, y;
};

/* Scene HUD owner: offsets established by 081651B0, 081658C8 and its initializer 08178FC8. */
struct SceneHudState {
    struct Task task;
    void *panelResource; /* 0x18: passed to panel initialization */
    void *resource1C;
    void *mapLayerMap;        /* 0x20: tilemaps of the area map screens */
    void *accountLayerMap;    /* 0x24: selection/detail background map */
    void *largePanelResource; /* 0x28: background used in HUD mode eight */
    const u16 *panelConfig;   /* 0x2C: passed to panel initialization */
    const u16 *config30, *config34;
    const u16 *largePanelConfig;         /* 0x38 */
    const void *actionTextScript;        /* 0x3C */
    const u8 *timedMessageScript;        /* 0x40 */
    const void *optionAScript;           /* 0x44: -a script pointer, meaning tentative */
    const void *unlockTextScript;        /* 0x48 */
    const void *actionDescriptionScript; /* 0x4C */
    u8 unknown50[4];
    const void *optionUpperAScript;              /* 0x54: -A */
    const void *optionLScript;                   /* 0x58: -l */
    const void *optionUpperEScript;              /* 0x5C: -E */
    s32 optionEValue;                            /* 0x60: -e */
    struct AnimSpriteResource widgetResource[2]; /* 0x64 */
    struct AnimSpriteResource motionResource;    /* 0xA4: keyframe resource */
    struct AnimSpriteResource accountResource;   /* 0xC4: account prompt glyphs and keyframes */
    struct AnimSpriteResource unknownE4;
    struct AnimSpriteResource actionResultResources[2]; /* 0x104: normal and bonus keyframes */
    struct AnimSpriteResource controlAnimationResource; /* 0x144 */
    struct AnimSpriteResource comparisonResource;       /* 0x164 */
    struct ContactSwarmSprite promptSprite;             /* 0x184 */
    u8 unknown1B0[0x1C];
    struct DisplaySequenceState promptSequence; /* 0x1CC */
    const void *promptSequenceResource;         /* 0x1DC */
    struct BackgroundLayer savedBackground; /* 0x1E0: field BG1 state while pause menu is open */
    u8 savedBackgroundMap[0x800];           /* 0x210: field BG1 tilemap */
    u16 savedBlendControl;                  /* 0xA10 */
    u16 savedMenuMode;                      /* 0xA12: restored after page fade */
    u16 savedBackgroundControl;             /* 0xA14: BG1CNT */
    u8 unknownA16[2];
    u16 blendedPalette[16]; /* 0xA18 */
    u16 blendSourceBank, blendTargetBank;
    u8 blendFrame, blendDuration, blendActive;
    u8 actionOwnerIndex;        /* 0xA3F: index into party actor pointers */
    struct Player *actionOwner; /* 0xA40 */
    u8 unknownA44[8];
    u16 pageFadeTimer;                              /* 0xA4C */
    u16 actionTransferDelay;                        /* 0xA4E: frames after icon transfer */
    void (*updateCallback)(struct SceneHudState *); /* 0xA50 */
    void *pageCallback;                             /* 0xA54 */
    u8 comparisonModifier;                          /* 0xA58: modifier-key comparison preview */
    u8 auxiliaryToggle;                             /* 0xA59: returned by panel toggle */
    u16 creationParameter;                          /* 0xA5A */
    u16 initializationState;                        /* 0xA5C */
    u8 controlMode;                                 /* 0xA5E: modes above two suppress controls */
    s8 previousPage;                                /* 0xA5F: initialized to -1 */
    u16 healthMeterBlinkTimer;                      /* 0xA60 */
    u16 energyMeterBlinkTimer; /* 0xA62: advances while the energy meter flashes */
    u16 meterPulseFrame;       /* 0xA64: 60-frame HUD meter pulse */
    u16 fieldValueMode;        /* 0xA66 */
    u16 *fieldValueSource;     /* 0xA68 */
    u8 playerValueEnabled, messageDisplayTimer;
    u16 timedStateParameter;                            /* 0xA6E: sixth argument to 081781B4 */
    u16 timedStateStart;                                /* 0xA70: negative input clamps to zero */
    u16 timedStateValue;                                /* 0xA72 */
    u16 timedStateTimer;                                /* 0xA74: initialized to 300 */
    u8 timedStateKind, timedStatePhase;                 /* 0xA76: phase zero or six */
    u16 secondaryGaugeValue, secondaryGaugeMaximum;     /* 0xA78 and 0xA7A */
    u16 secondaryGaugeTimer;                            /* 0xA7C: frames left on the second gauge */
    u8 secondaryGaugeFlashTimer, transientGaugeVisible; /* 0xA7E and 0xA7F */
    u16 pulseFrame;                                     /* 0xA80: wraps at 128 */
    u8 unknownA82[4];
    u16 warningBlinkTimer; /* 0xA86 */
    s16 storedEnergy;
    u16 storedEnergyTimer, storedEnergyFlash;
    u8 unknownA8E[6];
    u8 panelInitialized; /* 0xA94: cleared during gameplay HUD resource setup (tentative) */
    u8 unknownA95[4];
    u8 energyTimerVisible; /* 0xA99: set after drawing the four energy timer digits */
    u8 pageTransitions[2]; /* 0xA9A: cleared when returning to the field HUD */
    struct SceneHudControlAnimation controlAnimation; /* 0xA9C */
    u8 unknownABC[0x40];
    u8 timedStatusIconVisible;
    u8 actionRefreshRequested; /* 0xAFD */
    u8 timedEventLabelVisible, countdownEnabled;
    u8 actionCueInitialized, actionCueSuppressed; /* 0xB00 */
    u8 previousCueGroup, previousCueSelection;    /* 0xB02 */
    const u16 *countdownValue;
    struct AnimSprite countdownDigits[3]; /* 0xB08 */
    u32 selectorFlags;                    /* 0xC28 */
    u8 unknownC2C[0x28];
    u8 cursorPalette[0x1C];      /* 0xC54: palette-bank animation data of the cursor (tentative) */
    u8 primaryVisible;           /* 0xC70 */
    u8 primarySlideTimer;        /* 0xC71: remaining three-pixel slide steps */
    s8 primarySelection;         /* 0xC72 */
    u8 primaryBlinkTimer;        /* 0xC73: 60-frame icon blink */
    s16 *primarySelectionOutput; /* 0xC74 */
    struct SceneHudPrimaryOption primaryOptions[4];
    struct AnimSprite primaryWidgets[3]; /* 0xC88 */
    s8 secondaryFirstValue;              /* 0xDA8: first value of stride-eight option records */
    s8 secondaryUnlockIndex;             /* 0xDA9: indexed with stride eight */
    u8 secondaryEntryEnabled, secondaryEntryIcon; /* 0xDAA: indexed with stride eight */
    s32 secondaryActionValue;                     /* 0xDAC: indexed with stride eight */
    u8 unknownDB0[0x78];
    struct AnimSprite secondaryWidgets[3]; /* 0xE28 */
    s8 selection;                          /* 0xF48 */
    u8 callbackBurstTimer;                 /* 0xF49: set to six with the panel burst (tentative) */
    s8 tertiarySelection;                  /* 0xF4A */
    u8 tertiaryVisible;                    /* 0xF4B */
    u8 tertiarySlideTimer;                 /* 0xF4C */
    u8 equipmentOptionCount;               /* 0xF4D: leading secondary options that are equipment */
    u8 unknownF4E[2];
    struct SceneHudTertiaryOption tertiaryOptions[8]; /* 0xF50 */
    struct AnimSprite tertiaryWidgets[3];             /* 0xF70 */
    struct AnimSprite extraWidgetsA[3];               /* 0x1090 */
    struct AnimSprite extraWidgetsB[3];               /* 0x11B0 */
    struct AnimSprite extraWidgetsC[3];               /* 0x12D0 */
    u8 unknown13F0;
    u8 secondaryInputEnabled; /* 0x13F1 */
    u8 secondaryCount;        /* 0x13F2 */
    u8 secondarySlideTimer;   /* 0x13F3 */
    u8 unknown13F4[0x20];
    u8 mode; /* 0x1414: snapshot of gSceneHudMode */
    u8 unknown1415;
    u8 pageEnabled[10]; /* 0x1416: script -o visibility list */
    struct AnimSprite
        categoryWidgets[30]; /* 0x1420: ten controls, eight action icons, twelve unlock icons */
    u8 unknown1F60[0xC0];
    struct AnimSprite modeWidget; /* 0x2020 */
    u8 unknown2080[0x4E0];
    struct AnimSprite actionPanelWidgets[3]; /* 0x2560 */
    u8 unknown2680[0x22];
    u16 actionFeedbackY; /* 0x26A2: transient action feedback animation */
    u8 unknown26A4[0x3C];
    struct AnimSprite settingsValues[3]; /* 0x26E0: glyphs for the three settings */
    u8 unknown2800[0x240];
    struct SceneHudControlAnimation actionAnimation; /* 0x2A40 */
    u8 unknown2A60[0x40];
    struct AnimSprite motionWidgets[15]; /* 0x2AA0: extent bounded by valueWidgets */
    struct AnimSprite valueWidgets[2];   /* 0x3040, 0x30A0: widget indices 75 and 76 */
    u8 unknown3100[0xC0];
    struct AnimSprite statusIcons[4];           /* 0x31C0 */
    struct AnimSprite comparisonIndicators[2];  /* 0x3340 */
    struct AnimSprite statMarkers[3][3];        /* 0x3400: base, bonus, delta */
    struct AnimSprite settingsArrows[2];        /* 0x3760: left and right */
    struct AnimSprite mapPositionMarkers[2];    /* 0x3820 */
    struct AnimSprite directionalIndicators[4]; /* 0x38E0 */
    struct AnimSprite navigationArrows[4];      /* 0x3A60: up, down, left, right. */
    struct AnimSprite accountAnimation;         /* 0x3BE0 */
    struct AnimSprite accountChoices[2];        /* 0x3C40 */
    struct AnimSprite accountCursor;            /* 0x3D00 */
    struct AnimSprite accountCountDigits[3];    /* 0x3D60 */
    struct AnimSprite accountValueDigits[4];    /* 0x3E80 */
    struct AnimSprite accountRateIcon;          /* 0x4000 */
    struct AnimSprite accountTotalDigits[4];    /* 0x4060 */
    struct AnimSprite transferWidgets[2];       /* 0x41E0: hidden after action transfer */
    u8 statusRefreshRequested;                  /* 0x42A0 */
    u8 pageRepeatTimer;                         /* 0x42A1: held shoulder-button repeat */
    u8 clockSelection;                          /* 0x42A2: base time, time A or time B */
    u8 unknown42A3;
    struct AnimSprite comparisonActionWidget; /* 0x42A4 */
    struct AnimSprite comparisonUnlockWidget; /* 0x4304 */
    u16 comparisonPalette[16];                /* 0x4364 */
    u8 actionInput[3];  /* 0x4384: action-grid input state, extent tentative */
    u8 actionCursor;    /* 0x4387: position lookup index */
    u8 actionGridGroup; /* 0x4388: values above one select unlock confirmation */
    u8 unknown4389;
    u8 actionSelection; /* 0x438A: selected action lookup */
    u8 unknown438B[2];
    u8 savedActionSelection; /* 0x438D */
    u8 unknown438E[0x26];
    u16 overridePalette[16];  /* 0x43B4 */
    u8 highlightPalettePhase; /* 0x43D4 */
    u8 unknown43D5[3];
    u16 savedDisplayControl;                        /* 0x43D8 */
    u16 savedMosaicHalfword, savedMosaicParameter;  /* 0x43DA */
    u8 savedSpriteMosaicAttribute, savedMosaicByte; /* 0x43DE */
    u16 savedFade[4];                               /* 0x43E0: BG color/banks, OBJ color/flags */
    u8 directionRepeatTimer;                        /* 0x43E8 */
    u8 binaryChoice; /* 0x43E9: left/right toggles; A confirms, B cancels */
    u8 unknown43EA[2];
    struct SceneHudWidgetMotion widgetMotions[1]; /* 0x43EC: indexed, count unconfirmed */
    u8 unknown440C[0x20];
    struct ContactPosition actionTargets[15]; /* 0x442C: indexed alongside motionWidgets */
    u8 unknown44A4[0x3BC];
    u8 actionCategory;      /* 0x4860: action lookup category */
    u8 actionTransferBonus; /* 0x4861: bonus animation/palette selection (tentative) */
    u8 selectedStat,
        appliedStatIncrease; /* 0x4862: base-stat bonus selection and clamped increase */
    u8 scriptPanelIndex;     /* 0x4864: script -i (tentative) */
    u8 unknown4865;
    s16 appliedStatB;  /* 0x4866: nonnegative stat B change */
    u16 previousStatA; /* 0x4868: value shown before an item effect */
    u16 savedStatA;    /* 0x486A: restored after a previewed item effect */
    u16 previousStatB; /* 0x486C */
    u16 savedStatB;    /* 0x486E: restored after a previewed item effect */
    u8 particleEffectRequested, particleEffectMode; /* 0x4870 */
    u16 particleEffectKind;                         /* 0x4872 */
    u8 primaryEffectRequested, primaryEffectMode;   /* 0x4874 */
    u8 unknown4876[2];
    u32 pageExitScript;                               /* 0x4878 */
    u8 secondaryEffectRequested, secondaryEffectMode; /* 0x487C */
    u8 unknown487E;
    u8 effectActive;  /* 0x487F: cleared when previewed stats are restored */
    u32 effectScript; /* 0x4880 */
    struct SceneValueEquipment alternateEquipment; /* 0x4884 */
    u8 unknown4894[4];
    s8 comparisonProfiles[0x10]; /* 0x4898: profile index per party member, extent tentative */
    u16 entryCount;              /* 0x48A8: list-menu count */
    u8 rowIndex;
    s8 allocationDescription; /* 0x48AB: -1 when no description update is pending */
    u8 comparisonValues[3];   /* 0x48AC: capped combined stat values */
    u8 unknown48AF;
    s16 comparisonDeltas[3];  /* 0x48B0: signed bar adjustments after offsets */
    s16 comparisonOffsets[3]; /* 0x48B6: signed bar adjustments */
    u8 pageInputCooldown;     /* 0x48BC */
    u8 unknown48BD[3];
    u8 settingsRow;                     /* 0x48C0: cursor in the three-setting panel */
    u8 savedSettings[3];                /* 0x48C1: pending values of the three settings */
    s32 primaryTextWindow;              /* 0x48C4: status description text */
    s32 timedMessageWindow;             /* 0x48C8 */
    s32 settingsWindows[3][2];          /* 0x48CC: label and value window IDs per row */
    u8 accountSelection;                /* 0x48E4: account prompt choice */
    u8 pageReturnToParent;              /* 0x48E5 */
    u8 selectedQuantity;                /* 0x48E6: multiplied by valueRate */
    u8 loanOptionV;                     /* 0x48E7: script -V, passed to the loan display */
    u8 quantityArrowFrame;              /* 0x48E8: arrow keyframe base, 0x13 up and 0x16 down */
    u8 quantityArrowTimer;              /* 0x48E9: arrow animation, wraps at sixteen */
    u16 valueRate;                      /* 0x48EA */
    u16 balanceLimitTimer;              /* 0x48EC: frames left of the over-limit warning */
    u16 balanceLimitShown;              /* 0x48EE: over-limit message already shown */
    u32 accountCompletionScript;        /* 0x48F0: script -d, run after account confirmation */
    struct DarkLoanScreen *loanDisplay; /* 0x48F4: optional child account display */
    struct SceneHudNavigationPage *navigationPages; /* 0x48F8 */
    const struct MapFloorLocation *floorLocations;  /* 0x48FC: one per floor of the area */
    struct MapMenuMarker *mapMarkers;               /* 0x4900 */
    u8 navigationPage, showAllMapLinks;
    u8 unknown4906[2];
    s8 navigationDestinations[4]; /* -1 when there is no displayed link. */
    u16 mapScrollX, mapScrollY;   /* 0x490C */
    s16 mapMinScrollX, mapMinScrollY, mapMaxScrollX, mapMaxScrollY;
    s16 mapFocusX, mapFocusY;
    u16 currentMapPage; /* 0x491C */
    u16 mapPositionX, mapPositionY;
    u16 otherMapPage, otherMapX, otherMapY;
    u32 hideSpecialMarkers;              /* 0x4928 */
    struct FieldHudWidgets fieldWidgets; /* 0x492C */
    u8 initializationFlag;               /* 0x4CD8: cleared by both initializers */
    u8 unknown4CD9[3];
    const struct SpriteEffectTileResource *numberDigitResource; /* 0x4CDC */
    struct SpriteDrawable numberDigits[4]; /* 0x4CE0: temporary action-value digits */
    s8 categoryEntrySlots[8];              /* 0x4D80 */
    s8 unlockEntrySlots[8];                /* 0x4D88 */
    s8 equippedIconSlots[8]; /* 0x4D90: inventory slot for each visible equipped icon */
};
u32 SunClock_GetBaseHour(void);
u32 SunClock_GetBaseMinute(void);
struct SceneInputGrid;
u32 SceneInput_TestGridFlags(struct SceneInputGrid *, u32);
void SceneHud_SetKeyframePaletteBank(struct AnimSprite *, u32);
void SceneHud_SetTimedState(u32 unused, s32 start, u32 value, u32 kind, u32 phaseEnabled,
                            u32 parameter);
#endif
