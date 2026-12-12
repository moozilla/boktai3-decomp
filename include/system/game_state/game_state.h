#ifndef GUARD_GAME_STATE_H
#define GUARD_GAME_STATE_H

#include "global.h"
#include "scene/scene_value_equipment.h"

/* Saved defeat counts. The actor categories follow MonsterCategory. Some
 * variants share one count even when they have separate bestiary entries. */
struct EnemyDefeatCounts {
    s16 total;
    s16 ghoul, mummy, spider, golem, skeleton;
    s16 tentacle, mimic, sword, axe, octopus;
    s16 lun, bat, crow, dog, slime;
    s16 bee, ghost, ivy;
    s16 counter55E; /* Ratatosk and script command 8954 */
    s16 vorn;
    s16 dragonPuppy, windCannon, vulcanCannon, garmrStatue;
    s16 screamer, poisonHand, popbud;
    u8 unk570[4];
    s16 statue, plasmaCannon, axeArmor;
    u8 unk57A[2];
    s16 muspellHead, armor;
};

/*
 * The main game-state block behind gGameState (guess: save data plus world state; clearing
 * 0x30..0x779 resets a game). Known fields come from the offsets accessed across src/.
 * Unknown ranges are u8 unkXXX[N].
 * Names are provisional, "(guess)" marks unconfirmed interpretations. Array lengths are
 * bounded by the next known field, not proven.
 */
struct GameState {
    u32 saveSignature;
    u8 unk4[4];
    u16 values08[5]; /* (guess) */
    u16 unk12;
    s16 unk14;
    u8 unk16[2];
    s16 baseStats[3]; /* 0x18: combined with stat bonuses by 0813B4C8 */
    u8 unk1E[2];
    s16 statBonuses[3]; /* 0x20: added to normal and alternate-mode stats */
    u8 unk26[2];
    s16 life; /* (guess) current; (lifeMax - life) / lifeMax is a ratio in Player_ModifyValueByRemainingLife */
    s16 lifeMax; /* (guess) */
    u16 unk2c;
    u8 unk2E[0x2];
    s16 positionX, positionY,
        positionZ; /* (guess) saved player position; Memory_Clear(+0x30, 0x74a) resets the save-dependent part */
    s16 unk36;
    u16 alternateStatA, alternateStatB; /* 0x38: saved alternate-mode current stats */
    u8 unk3C[4];
    s16 level; /* (guess) compared against actor levels */
    u8 unk42[6];
    s32 rewardTotal;      /* 0x48: capped at 999999; tentative reward accumulator */
    u32 unlockMask;       /* (guess) bit set per index */
    s16 itemSlot;         /* 0..7 for swords, 8..15 for frames */
    s16 selected;         /* (guess) index into the slot tables */
    s16 selectedLensSlot; /* 0x54: index into equippedLensSlots */
    u8 unk56[2];
    s16 equippedAccessorySlots[4]; /* Carried slot for head, body, arms, feet. -1 is empty. */
    s16 abilityVariant; /* 0x60: selects alternate-mode ability four or five (tentative) */
    u8 unk62[6];
    s16 equippedSlots[16]; /* Inventory indices for eight swords then eight frames. -1 is empty. */
    s16 slots88[4];        /* (guess) indexed by `selected` */
    s16 equippedLensSlots[8];        /* 0x90: inventory indices, -1 is empty */
    s16 itemIds[48];                 /* First 16 carried, then 32 in storage. */
#define ITEM_STATE_OVERRIDE   0x8000 /* the item is shown as a replacement item (guess) */
#define ITEM_STATE_VALUE_MASK 0x7fff
#define ITEM_STATE_LIMIT_UNIT 32 /* ItemDefinition limits count in these steps */
    s16 itemStates[48];          /* Packed per-slot state, see ITEM_STATE_* above. */
    s16 accessoryIds[48];        /* First 16 carried, then 32 in storage. -1 is empty. */
    struct SceneValueEquipment equipmentEntries[48];
    s16 frameIds[16]; /* Frame IDs start at one. The pause menu and script use the first twelve. */
    u32 unk4E0;
    s32 unk4E4;
    s32 unk4E8;
    u32 unk4EC;
    u32 date; /* (guess) day number from the RTC (SunClock_GetPackedDate) */
    s32 hour; /* (guess) RTC time at the last check */
    s32 minute;
    s32 second;
    u8 unk500[2];
    s16 playerParticleRate; /* 0x502: nonzero enables player particles; above 2499 doubles cadence */
    u8 unk504[8];
    s32 menuRewardBalance; /* 0x50C: confirmation adds 50 per count, capped at 9999 (tentative). */
    u8 unk510[0xC];
    s32 unk51C, unk520; /* encoded record fixed-point fields; meanings tentative */
    u8 unk524[0x10];
    s16 loanCount; /* 0x534: dark loans taken (tentative) */
    s16 unk536;
    struct EnemyDefeatCounts defeats; /* 0x538 */
    u8 unk580[0xA];
    /* Defeats credited to the first matching reaction bit (7..11).
     * Player_GetScaledTargetFlagBonus awards one point per 64, up to 10. */
    s16 targetFlagBonuses[5]; /* 0x58A */
    u8 unk594[2];
    s16 flags596;      /* (guess) bit mask, bits 0-9 */
    s16 solarBankRate; /* 0x598: daily balance multiplier, in units of 1/64 */
    u8 unk59A[4];
    s16 lap;    /* Extra-playthrough indicator on the save summary. */
    s32 region; /* current region/scene id (guess); compared by interactable controllers */
    u32 unk5A4;
    s16 form; /* (guess) selects behavior in TextState_GetPairSpeakerLabel */
    s16 unk5AA;
    u16 savedX; /* (guess) position copied by SpinningApproach_InitMotion */
    u16 savedY;
    u16 savedZ;
    u16 unk5B2; /* set from a script value */
    u8 unk5B4[0x4];
    u32 unk5B8;
    u32 unk5BC;
    s32 mapMarkerFlags[16]; /* 0x5C0: marker bits per area, indexed by savedX (tentative) */
    u32 unk600;
    s32 contactThreshold;  /* 0x604: randomized 200..299 after player threshold event (tentative) */
    u32 statHundredths;    /* 0x608: restored by player initialization */
    u32 playerStatusValue; /* 0x60C: synchronized by Player_ClampStatsAndSyncStatus. */
    s16 unk610;
    s16 unk612;
    s32 unk614;
    s32 unk618;
    s32 unk61C;
    s32 counters620[2]; /* tentative: elapsed ticks for a player timed script event */
    s32 counters628[4]; /* (guess) indexed by idx */
    s32 modeTwoInputTicks, modeOneInputTicks; /* 0x638: input-held ticks, tentative */
    s32 counters640[5]; /* 08228090: compared after division by 54000; meaning tentative. */
    u8 unk654[0xC];
    s16 unk660, unk662, unk664; /* encoded record fields; meanings tentative */
    s16 unk666[5];
    u8 unk670[0x80];
    u32 bestiaryUnlocked[3];
    u32 unknown6FC;
    u32 bestiaryPairFlags[8];
    u32 discoveredAccessories[2]; /* 0x720, one bit per accessory ID */
    u32 flags728;
    u32 flags72C;
    u32 flags730;
    u8 unk734[0x10];
    u16 unk744;
    u8 unk746[2];
    u32 unlockedEquipment[2]; /* 0x748 (guess): bit per equipment id the shop catalog offers */
    u32 unlockedItems[2];     /* 0x750 (guess): bit per item id the shop offers; a sale sets it */
    s16 savedRiderLife;
    s16 unk75A;
    u8 unk75C[2];
    u8 unk75E, unk75F;
    u8 unk760[0x18];
    u8 continuationStart[4];
    s32 unk77C;
    u8 playerName[32]; /* (guess) */
    u16 unk7A0[4];
    u8 modifierIdsBytes[8]; /* tentative: four packed s16 source IDs; 0803F95C/0803FDBC */
    s16 unk7B0;
    s16 clockDisplayValue; /* 0x7B2: printed below base hour/minute, tentative */
    s16 unk7B4;
    s16 linkScoreFirstRow; /* 0x7B6: first number on the link score panel. */
    u32 unk7B8[4];
    s32 unk7C8[12];
    s16 unk7F8;
    s16 linkScoreOtherRows[2]; /* 0x7FA: second and third numbers on the panel. */
    u16 styleParameterE;       /* 0x7FE: copied by SceneActorStyle initializer. */
    s16 unk800[13];
    s16 unk81A;
    u32 unk81C;
    u32 linkResultFlags; /* 0x820: one bit per link outcome seen; confidence=low */
    u8 unk824[0x4];
    s16 lensIds[8]; /* -1 is empty. */
    u16 unk838[16];
    u8 unk858[4];
    u16 savedTetherMode; /* 0x85C: copied by player-state snapshot (tentative) */
    s16 unk85E;
    u8 unk860[0x8];
    u32 flags868; /* (guess) bit 1: feature enabled */
    u16 unk86C;   /* also read as a u32 by CoffinBike_UpdateTask */
    u16 flag86E;
    s16 timeDisplaySelection;
    u8 unk872[2];
    s16 unk874;
    s16 unk876;
    u8 unk878[0x2];
    s16 unk87A;
    /* The indexed increment functions at 08227E2C and 08227E5C operate
     * on adjacent sets of counters. Player indexing is tentative. */
    s16 defeatsByPlayer[4];      /* 0x87C. Enemy deaths increment slot zero. */
    u16 actorDefeatsByPlayer[4]; /* tentative, incremented by the actor defeat record */
    s32 unk88C;
    s16 unk890;
    s16 unk892;
    s16 unk894;
};

/* 0x02000710 */
extern struct GameState *gGameState;

/* Backup of gGameState, and the active/backup pair of the shared
 * script-variable region (0x400 bytes each); gScriptLocalVariables is the separate,
 * unbacked local-variable region. Selected together by GameState_SelectRamBase. */

#endif
