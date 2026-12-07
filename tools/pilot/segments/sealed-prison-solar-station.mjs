import { waitForField } from '../tactics/white-forest-merchant.mjs';

// Bank 0004 (story 23, scene 2799) on the unchanged battery: the room has a Solar Station
// (character DC21, ResourceStation_CreateFromScript) at (384,1152), the wallet (GameState
// +0x77C) holds 500 and energy is full (150). The room has nothing to shoot, and shots that
// hit nothing fail the take's play standard, so energy stays full and the station moves
// nothing (the transfer still runs every frame of sequence 8).
// 1. Hold A in the open: with nothing nearby, Player_SelectActionSequence starts sequence 7
//    (Player_UpdateUnflaggedResourceRecovery), which asks Player_CanRecoverResourceWhileUnflagged
//    once the pose is up (no sunlight here, so it settles in phase 3).
// 2. At the station press and hold A: ResourceStation_CheckInteraction sees A pressed in
//    sequence 7 and starts sequence 8 (Player_BeginResourceStationInteraction,
//    Player_UpdateHeldInteraction); while A is held and energy is below its maximum,
//    ResourceStation_TransferStoredResource moves one unit a frame from the wallet.
// 3. Walk up-left into the wall beside the station: walking diagonally against a wall for
//    5 frames starts sequence 4 (back to the wall, Player_UpdateObjectPush), and holding R
//    there calls Player_BeginDirectionalCameraOffset (Player_UpdateCameraInput).
// Reviewed: wallet, energy and camera offset (observer player-station-camera-v1) on arrival,
// after the station and at the close. What the outcome shows is the camera offset only:
// wallet and energy stay 500 and 150 (nothing moved), and the sensor is not calibrated,
// so the game reads no sunlight. Making the station visible needs energy below its
// maximum first; at story 23 Django has no gun and no ability that spends energy here
// (sword strikes, held B and L with every Select ability left 150/150), so a real
// station recipe needs a bank with spent energy and a reachable station (0003, energy
// 40/150 in scene 2744, is the nearest candidate; notes/audit-fixes_2026-12-07.md).
export default {
  id: 'sealed-prison-solar-station',
  title: 'Sealed Prison - charge pose and the Solar Station at full energy (nothing moves), then look out from the wall',
  save: 'build/saves/0004.sav',
  rawBattery: true,
  *play(p) {
    yield* p.continueSave();
    if (!(yield* waitForField(p, 80)) || p.scene !== 2799) return false;
    p.beginSegment();
    const g = p.lib.session.g;
    const player = () => g.$.gPlayers[0];
    const wallet = () => g.s32(g.u32(g.types.globals.gGameState.addr) + 0x77c);
    const review = () => p.review('observer', { observer: 'player-station-camera-v1', scene: p.scene, wallet: wallet(),
      energy: player().currentStatB, cameraOffsetActive: player().cameraOffsetActive });
    review();
    p.caption('Hold A in the open: the charge pose');
    yield* p.hold('a', 90);
    if (player().tetherMode !== 7) return false;
    yield* p.wait(30);
    p.caption('Solar Station: press and hold A');
    yield* p.walkTo(384, 1152, { frames: 400 });
    yield* p.hold('a', 4);
    if (player().tetherMode !== 8) return false;
    yield* p.hold('a', 120);
    yield* p.wait(60);
    review();
    p.caption('Back to the wall, then R: the camera looks out');
    yield* p.hold('up+left', 90);
    if (player().tetherMode !== 4) return false;
    yield* p.hold('r', 40);
    if (!player().cameraOffsetActive) return false;
    review();  // R is still held: the offset lasts until it is released
    return true;
  },
};
