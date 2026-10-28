#ifndef GUARD_RAM_H
#define GUARD_RAM_H

#include "global.h"

/* RAM objects; each row of symbols/ram.csv with header include/ram.h. */
extern u8 *gPanelSpritePool;
extern u8 *gDirectionalSpritePool;
extern void *gActorManager;
extern s32 gSerialConnectionRole;
extern s32 gSerialTransferStatus;
extern u8 *gScriptRecordTable;
extern u8 *gFieldHud;
extern u8 *gSlotController;
extern struct ScreenDelayParameters gScreenDelayParameters;
extern u8 *gActorEffectManager;
extern u32 gSceneEffectPalettePhase;
extern u32 gSpriteBurstManager;
extern struct MotionTargets *gSceneLinkList;
extern u32 gSpritePairPool;
extern const struct EEPROMConfig *gEEPROMConfig;
extern u8 gAnimPanelSavedSelections[];
extern u32 gEffectRandomTableIndex;
extern u16 gMusicSlotSongs[];
extern u8 *gTerrainColumnIndices;
extern struct TerrainColumn *gTerrainColumns;
extern struct Packet gMessagePacket;
extern void *gHresvelgrProjectilePool;
extern struct ProjectilePool *gPooledSpriteManager;
extern struct SpriteEffectPool *gSpriteEffectPool;
extern struct SpatialIndex *gSpatialIndex;
extern struct SceneParticlePool *gSceneParticlePool;
extern u32 gPanelSequence;
extern struct Slot600Manager *gFanCannonManager;
extern u32 gMovingSpritePool;
extern u8 *gSelectionPanel;
extern u32 gSceneProcParticles;
extern u32 gScreenMoteManager;
extern u32 gNamedEntryPool;
extern struct TileTriggerManager *gTileTriggerManager;
extern struct SmallCallbackPool *gCompactParticlePool;
extern void *gMotionEntryManager;
extern u32 gLinkPanel;
extern u16 gSceneSelectionDisplaySlots[];
extern struct Pool *gPursuingActorManager;
extern u32 gSpriteSlots;
extern u32 gScriptedColliderManager;
extern u16 gPlayerNotificationPending;
extern u32 gSegmentDisplay;
extern u32 gActiveRecordMenu;
extern u32 gSerialLatestPacketIndex;
extern s16 gSerialLatestPackets[];
extern struct RegionSpriteManager *gRegionActorPool;
extern u32 gEffectQuad;
extern u8 gSerialInterruptState[];
extern u8 *gCompactSpritePool;
extern u32 gLinkMenuActive;
extern u16 gPlayerCount;
extern u16 gPlayerCueTimer;
extern struct SpriteParticlePool *gSpriteGroup;
extern u32 gSceneStatusIndicatorManager;
extern u8 *gSceneProcSprites;
extern struct FeatherPool *gFadingSpritePool;
extern u8 *gActiveCamera;
extern u32 gTerrainTrapSerial;
extern void *gDirectionBurstEmitter;
extern u32 gNamePlaceholderScript[];
extern u32 gSerialReceivePending;
extern u32 gSerialReceiveIndex;
extern s16 gSerialReceivePackets[];
extern u32 gSceneCallbackPool;
extern u8 *gWoodenCrateManager;
extern u32 gColliderSpritePool;
extern u32 gSlotMonitor;
extern struct ScriptPromptSettings gScriptPromptSettings;
extern u16 gSceneHudMode;
extern u16 gForceDirectionMode;
extern u8 *gAnimatedBodyPool;
extern u32 gRisingSpritePool;
extern u32 gSpriteNoticeManager;
extern u8 *gColliderManager;
extern void *gSceneComposite;
extern u16 gTrackedPlayerId[4];
extern u32 gActorParticlePool;
extern u32 gGrowthHazardManager;
extern struct FragmentBurstPool *gSpriteGroupPool;
extern struct ColorFadeController *gColorFadeController;
extern struct LinkedWidgetSet *gLinkedWidgetSet;
extern struct WeatherState *gWeatherState;
extern struct WindowManager *gWindowManager;
extern struct Transition *gTransition;
extern struct LinkMenu *gLinkMenu;
extern struct ResultMenu *gResultMenu;
extern struct SceneActorControlManager *gSceneActorControlManager;
extern struct ColliderEffectPool *gColliderEffectPool;
extern struct SceneParticleBurstPool *gSceneParticleBurstPool;
extern struct PairSlotPool *gPairSlotPool;
extern struct BurstSparkPool *gBurstSparkPool;
extern struct PaletteFade *gPaletteFade;
extern struct ParticleManager *gParticleManager;
extern struct GameOver *gGameOver;
extern struct SceneNpc *gSceneNpc;
extern struct CloudTask *gCloudTask;
extern struct ScreenParams gScreenParams;
extern struct ScreenTextParameters gScreenTextParameters;
extern struct ScriptCommandTable gScriptCommandTable;
extern struct DebrisPool *gDebrisPool;
extern struct ParticlePool *gParticlePool;
extern struct HomingManager *gHomingManager;
extern struct CommandSet gCommandSet;
extern struct RegionList *gRegionList;
extern struct Snapshot gSnapshot;
extern u32 gShadowManager;              /* shadow task singleton (Shadow_*) */
extern u32 gScaledShadowManager;        /* scaled shadow manager singleton (ScaledShadow_*) */
extern void *gSceneActorEffectsManager; /* scene actor effects manager (SceneActorEffects_*) */
extern u32 gFragmentManager;            /* fragment manager singleton (FragmentManager_*) */
extern u32 gAnimatedParticleManager;    /* animated particle manager (AnimatedParticleManager_*) */
extern void *gFadingParticleManager;    /* fading particle manager (FadingParticleManager_*) */
extern u32 gScanlineWave;               /* scanline wave effect task (ScanlineWave_*) */
extern u32 gPaletteCycle;               /* palette cycle task (PaletteCycle_*) */
extern u32 gCircleWindow;               /* circle window task (CircleWindow_*) */
extern u32 gTileAnimation;              /* tile animation task (TileAnimation_*) */
extern u8 *gTransientSpritePool;        /* transient sprite pool (TransientSpritePool_*) */
extern u32 gSpritePoolManager;          /* sprite pool singleton (SpritePool_*) */
extern struct Actor *gMessageWindow;    /* message window (MessageWindow_*) */
extern struct Window *gScrollingDialogue; /* scrolling dialogue window (ScrollingDialogue_*) */
extern u8 gWirelessSessionState;          /* wireless session state byte (Wireless_*) */
extern u32 gWirelessTradeMenu;            /* wireless trade/exchange menu (WirelessTradeMenu_*) */
extern u32 gScenePool;                    /* scene pool manager (ScenePool_*) */
extern u8 *gScriptedParticlePool;         /* scripted particle pool (ScriptedParticle_*) */
extern u8 *gSunDiscPool;                  /* sun disc pool (SunDiscPool_*) */
extern u8 *gFragmentEffectManager;        /* fragment effect manager (FragmentEffect_*) */
extern u32 gFloorSwitchManager;           /* floor switch manager (FloorSwitch_*) */
extern u32 gSaveMenu;                     /* save menu task (SaveMenu_*) */
extern u8 *gSceneEffectQueue;             /* scene effect queue (SceneEffectQueue_*) */
extern void *gEffectPoolManager;          /* effect pool (EffectPool_*) */
extern void *gVanargandPartController;    /* Vanargand part controller */
extern void *gSparkleEmitter;             /* sparkle emitter (SparkleEmitter_*) */
extern u32 gShipWheel;                    /* ship wheel task (ShipWheel_*) */
extern u16 gInventoryUseFlags;            /* inventory use-permission flags */
extern void *gHresvelgr;                  /* Hresvelgr boss task (Hresvelgr_Create/Destroy) */
extern u32 gRatatoskParticlePool;         /* Ratatosk animated particle pool */
extern u32 gSceneProjectilePool;          /* scene projectile pool (SceneProjectile_*) */
extern u32 gSpriteParticleManager;        /* sprite particle manager (SpriteParticle_*) */
extern u32 gProjectilePool;               /* projectile pool (ProjectilePool_*) */
extern u32 gEnemyParticlePool;            /* enemy particle pool (EnemyParticle_*) */
extern u32 gForgingBook;                  /* forging book task (ForgingBook_*) */
extern u32 gShadowRegistry;               /* shadow registry task (ShadowRegistry_*) */
extern u8 *gSolarController;              /* solar sensor controller (Solar_*) */
extern u32 gScenePauseFlags; /* scene pause/mute flags (bit tests across effects and actors) */
extern s32
    gWeatherCooldownBase; /* weather cooldown timer reset value (Weather_ConfigureCooldown) */
extern s32 gWeatherCooldownSpread; /* random spread added to the weather timer */
extern s32 gWeatherStormActive; /* storm flag, set by Weather_Update, returned by Weather_GetType */
extern s32 gWeatherStormDelay;  /* storm delay countdown (Weather_ActiveStorm) */
extern void *
    gParticleGroupManager; /* particle group singleton: six groups of eight effects (ParticleManager_*) */
extern u8 *gSceneActorTable[8]; /* eight scene actor slots (SceneActors_Register/GetBySlot) */
extern void *gActorPoolManager; /* actor pool singleton (ActorPool_*) */
extern u32
    gWirelessStatus; /* wireless status used while no controller exists (Wireless_GetStatus) */
extern struct SceneParticlePool *
    gSceneParticleSingleton; /* scene particle pool singleton (SceneParticlePool_EnsureSingleton) */
extern void *gCallbackPool;  /* callback pool / member manager singleton (Pool184_*) */
extern u32 gRegistry1745Mode;            /* session mode of registry routine 1745 */
extern void *gRegistry3C9FTask;          /* task of registry routine 3C9F */
extern void *gRegistryE7BCManager;       /* manager of registry routine E7BC */
extern s32 gOffsetActorAnimationRepeats; /* repeat counter of OffsetActor_UpdateRepeatedAnimation */
extern s32 gHresvelgrChargeCount;   /* repeated-charge counter (Hresvelgr_UpdateRepeatedCharge) */
extern s32 gHresvelgrHazardIndex;   /* nearest active growth hazard (Hresvelgr_UpdateHazardVisit) */
extern u32 gHresvelgrVolleyState;   /* random volley phase (Hresvelgr_UpdateRandomVolleyPhase) */
extern s32 gHresvelgrVolleyCounter; /* alternating volley counter */
extern void *gRegistryF3E4Actor;    /* actor of registry routine F3E4 (sprite 0x3641) */
extern u16 gSceneNpcBlendedPalette[16]; /* palette written by SceneNpc_BlendPalette */
extern u32 gOptionMenuParams[8];        /* option menu parameters set from script */
extern u32 gOptionsScreenParams[10];    /* options screen parameters */
extern u32 gScreenParams2E8[4];         /* screen parameters 2E8 */
extern u32 gTimeRegionMenuParams[5];    /* time region menu parameters */
extern u32 gTimeDateMenuParams[5];      /* date menu parameters */
extern u32 gPasswordEntryParams[7];     /* password entry menu parameters */
extern u32 gScriptMessageParams[3];     /* script message text and value */
extern u32 gGameStartParams[7];         /* game start menu parameters */
extern u32 gSoundTestParams[2];         /* sound test script and track text */
extern u32 gScreenParams3D0[10];        /* screen parameters 3D0 (idle and music timers) */
extern s32
    gActionFreezeTimer; /* counts down after a lightning flash; positive pauses actor updates */
extern void *gSceneActorManager;        /* scene actor manager singleton */
extern void *gWirelessController;       /* wireless controller singleton */
extern u16 gPlayerCatalogSavedOption;   /* catalog option saved with the player state */
extern u16 gPlayerLevelOverride;        /* level used by sub_0815910C in state 6 */
extern u16 gPlayerSavedValue536;        /* saved copy of player field 0x536 */
extern u16 gPlayerActionSelectionStamp; /* action selection stamp (Player_SaveStateSnapshot) */
extern u16 gPlayerEnergyBurstLatch;     /* latch set by Player_UpdateEnergyBurst */
extern u16 gParticleEffectPendingCount; /* pending particle effects */
extern u8 *gPlayerAttackEffect;         /* player attack effect singleton */
extern u16 gHudResetFlag;               /* set by Hud_ResetGlobals */
extern u8 gNameEntrySlots[2];           /* name entry cursor slots */
extern s32 gScreenTextSavedX1C;         /* saved field 0x1C of the screen text parameters */
extern u32 gSaveSignature;              /* signature word of the main save state */
extern u32 gHeapEndGuard;               /* heap end guard word (0x516B92EE) */
extern u8
    gBackgroundMapBuffers[0x2000];  /* four 0x800-byte background maps (Video_GetBackgroundMap) */
extern u32 gTileUploadQueue[];      /* object tile upload queue (ObjGfx_LoadTiles) */
extern u8 gResourceRegistry[0x400]; /* resource registry entries (ResourceRegistry_*) */
extern u8
    gGameStateStorage[0x3C00];     /* storage for the game state regions, offset by timer jitter */
extern u16 gPlayerTraversalMode;   /* traversal mode (0, 2, 4) tested by collision and cell gates */
extern u16 gPlayerCueActive;       /* player cue / orbit background active flag */
extern u16 gForceThreshold;        /* directional force strength threshold */
extern u16 gPlayerTraversalActive; /* traversal active flag tested by collision and cell gates */
extern u16 gForceAngle;            /* directional force angle (0-255) */
extern u16 gPlayerScriptStatus[2]; /* script status words saved with the player state */
extern void *gPendingPlayerNotification; /* pending player notification record */
extern u16 gForceMagnitude;              /* directional force magnitude */
extern u8 *gActorAnimationController;    /* actor animation controller singleton */
extern const u16 gRandomTable[]; /* random value table indexed by gRandomIndex (1024 entries) */

#endif
