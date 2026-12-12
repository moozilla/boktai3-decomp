// Field layouts of the reviewed real-scene observers (`outcome.observer`).
// Shared by the ledger's movie outcome and the standalone verifier.
export const GAME_STATE = 0x02000710;
const SCRIPT_LOCALS = 0x02000700;
const GAME_VARIABLES = 0x02000708;
const FLOOR_SWITCH_MANAGER = 0x020001a8;
const SCRIPTED_ACTOR_CONTROLLER = 0x020003c8;
const SOLAR_ROOT_MANAGER = 0x02000258;
const PILE_DRIVER = 0x020004a4;
// Coffin Bike weapon pools (one singleton pointer per pool, slot stride 0xd8) and the
// scene actor singleton slot 7, which holds the Vanargand Head (VanargandHead_Create).
const BIKE_SHOT_POOL = 0x020004c8; // ProjectileEffect_EnsureManager: regular B shots
const BIKE_MINE_POOL = 0x020004d0; // AbilityScatter_EnsureManager: Mine special
const BIKE_SPREAD_POOL = 0x020004d4; // FollowingSpriteEffect_EnsureManager: Spread special
const BIKE_MARKER_POOL = 0x020004d8; // gCompactSpritePool (PositionLinkedSprite_EnsureManager): charge marker
const SCENE_ACTOR_SLOT0 = 0x020000b8; // gSceneActorRegistry[0], the Count in Crossover
const SCENE_ACTOR_SLOT7 = 0x020000d4;
const DEBRIS_POOL = 0x020004c4; // gDebrisPool: SceneDebris_Create
const PARTICLE_MANAGER = 0x020001dc; // gParticleManager: EffectPool_CreateManager (projectile motes)
const HUD_STATE = 0x02000214;
const PLAYER0 = 0x02000580; // gPlayers[0]
const MESSAGE_WINDOW = 0x020000dc; // as tools/portcov/lane9_observe.mjs reads it
const LINK_SESSION = 0x020004b4;
const SLOT_MONITOR = 0x020004b0;
const LINK_PANEL = 0x020001c4;
const WIRELESS_STATUS_MENU = 0x020000f8;
const BIKE_RIDERS = 0x020004f0; // gParticipantActors[2], pointing to CoffinBike during the race
const WIRELESS_CONTROLLER = 0x02000484;
const WIRELESS_GAME_ITEMS = 0x02000100;
const SCENE_EFFECT_QUEUE = 0x02000218;
const RFU_MANAGER = 0x03005390;
const RFU_LINK_STATUS = 0x03006a80;
const STWI_STATUS = 0x03006a50;
const MODE_MENU = 0x030052d8; // gTaskLists[11].head, as tools/portcov/lane9_observe.mjs reads it
export const INPUT = 0x08219b24;
const TASK_LISTS = 0x03005280; // gTaskLists[n]: head at +8n; a task links next at +4, flags at +0x12

// Observer fields that do not hang off one fixed base pointer. Both engines read them the same
// way (the ROM through the harness's tickdump regions `A+O1+..+On:LEN`, `task:L:D+O:LEN` and
// `taskn:L:D:LEN`), and both write zeros when a link is absent or outside RAM:
//   chain: [address, o1, ..., on]  word at address, then the word at pointer+oi for each but the
//                                  last offset, then the field at pointer+on
//   task: [list, destroy], offset  the first live task in gTaskLists[list] whose destroy
//                                  callback is `destroy`, field at task+offset
//   taskCount: [list, destroy]     how many such tasks are live
//   at: address                    a field at a fixed address (IWRAM globals such as gActiveCamera)
const inRam = (address, bytes) => (address >= 0x02000000 && address + bytes <= 0x02040000) ||
  (address >= 0x03000000 && address + bytes <= 0x03008000);
export function isCustomField(field) {
  return Boolean(field.at !== undefined || field.chain || field.task || field.taskCount);
}
export function customRegion({ at, chain, task, taskCount, offset, bytes }) {
  const hex = v => v.toString(16);
  if (at !== undefined) return `${hex(at)}:${hex(bytes)}`;
  if (chain) return `${chain.map(hex).join('+')}:${hex(bytes)}`;
  if (task) return `task:${hex(task[0])}:${hex(task[1])}+${hex(offset)}:${hex(bytes)}`;
  return `taskn:${hex(taskCount[0])}:${hex(taskCount[1])}:${hex(bytes)}`;
}
function findTasks(memory, list, destroy) {
  const found = [];
  let seen = 0;
  for (let t = memory.getUint32(TASK_LISTS + list * 8, true); t; t = memory.getUint32(t + 4, true)) {
    if (++seen > 1024 || !inRam(t, 0x14)) return [];
    if (memory.getUint16(t + 0x12, true) & 1) continue;
    if (((memory.getUint32(t + 0xc, true) & ~1) >>> 0) === ((destroy & ~1) >>> 0)) found.push(t);
  }
  return found;
}
// The raw unsigned value of a custom field on the port, as the harness writes it.
export function readCustomField(memory, { at, chain, task, taskCount, offset, bytes }) {
  const get = a => bytes === 4 ? memory.getUint32(a, true) : bytes === 2 ? memory.getUint16(a, true) : memory.getUint8(a);
  if (at !== undefined) return get(at);
  if (taskCount) return Math.min(findTasks(memory, ...taskCount).length, 2 ** (bytes * 8) - 1);
  let address;
  if (task) {
    const [t] = findTasks(memory, ...task);
    if (!t) return 0;
    address = t + offset;
  } else {
    let pointer = memory.getUint32(chain[0], true);
    for (const o of chain.slice(1, -1)) {
      const at = pointer + o;
      if (!inRam(pointer, 1) || !inRam(at, 4) || at & 3) return 0;
      pointer = memory.getUint32(at, true);
    }
    if (!inRam(pointer, 1)) return 0;
    address = pointer + chain[chain.length - 1];
  }
  return inRam(address, bytes) ? get(address) : 0;
}
export const ramSizes = new Map([
  [LINK_SESSION, 0x268], [LINK_PANEL, 0xf78], [GAME_STATE, 0x898], [SCRIPT_LOCALS, 0x400],
  [GAME_VARIABLES, 0x400], [FLOOR_SWITCH_MANAGER, 0x49c],
  [SOLAR_ROOT_MANAGER, 0x4c0], [PILE_DRIVER, 0x17e4], [BIKE_SHOT_POOL, 0x1c8], [BIKE_MINE_POOL, 0x1c8],
  [BIKE_SPREAD_POOL, 0x1c8], [SCENE_ACTOR_SLOT7, 0x630], [PLAYER0, 0xcac], [SCRIPTED_ACTOR_CONTROLLER, 0xfa4], [HUD_STATE, 0x48c0], [MESSAGE_WINDOW, 0x1a8], [MODE_MENU, 0x210],
]);
const scene = { name: 'scene', offset: 0x5a4, bytes: 4, read: 'readUInt32LE' };
const cutsceneStep = { name: 'cutsceneStep', base: SCRIPT_LOCALS, offset: 0x119, bytes: 1, read: 'readUInt8' };
const entrance = { name: 'entrance', base: GAME_VARIABLES, offset: 0x70, bytes: 1, read: 'readUInt8' };
const story = { name: 'story', base: GAME_VARIABLES, offset: 0x3c, bytes: 2, read: 'readUInt16LE' };
const endingFlags = { name: 'endingFlags', offset: 0x75e, bytes: 1, read: 'readUInt8', mask: 0x0f };
const rfuAdapterFields = [
  scene,
  { name: 'controllerActive', pointer: WIRELESS_CONTROLLER, bytes: 4, read: 'readUInt32LE' },
  { name: 'controllerOperation', chain: [WIRELESS_CONTROLLER, 0x38], bytes: 2, read: 'readUInt16LE' },
  { name: 'adapterId', at: 0x03006a9a, bytes: 2, read: 'readUInt16LE' },
  { name: 'adapterPower', at: RFU_MANAGER + 8, bytes: 1, read: 'readUInt8' },
  { name: 'managerState', at: RFU_MANAGER + 4, bytes: 1, read: 'readUInt8' },
  { name: 'request', chain: [STWI_STATUS, 6], bytes: 1, read: 'readUInt8' },
  { name: 'acknowledgement', chain: [STWI_STATUS, 9], bytes: 1, read: 'readUInt8' },
  { name: 'serialError', chain: [STWI_STATUS, 0x12], bytes: 2, read: 'readUInt16LE' },
  { name: 'localId', chain: [RFU_LINK_STATUS, 0x94], bytes: 2, read: 'readUInt16LE' },
  { name: 'localSerial', chain: [RFU_LINK_STATUS, 0x98], bytes: 2, read: 'readUInt16LE' },
  { name: 'connectedSlots', chain: [RFU_LINK_STATUS, 2], bytes: 1, read: 'readUInt8' },
  { name: 'candidateParents', chain: [RFU_LINK_STATUS, 8], bytes: 1, read: 'readUInt8' },
];

const rfuCrossoverFields = [
  // A request can be in flight at an input poll. The adapter-only
  // replay checks individual STWI commands. Here check their effects.
  ...rfuAdapterFields.filter(({ name }) => name !== 'request' && name !== 'acknowledgement'),
  { name: 'acceptedSlots', at: RFU_MANAGER, bytes: 1, read: 'readUInt8' },
  { name: 'controllerSlots', chain: [WIRELESS_CONTROLLER, 0x19], bytes: 1, read: 'readUInt8' },
  { name: 'niFlags', chain: [WIRELESS_CONTROLLER, 0x22], bytes: 2, read: 'readUInt16LE' },
  { name: 'getNameSlots', chain: [RFU_LINK_STATUS, 7], bytes: 1, read: 'readUInt8' },
  { name: 'remoteAdapterId', chain: [RFU_LINK_STATUS, 0x14], bytes: 2, read: 'readUInt16LE' },
  { name: 'remoteSerial', chain: [RFU_LINK_STATUS, 0x18], bytes: 2, read: 'readUInt16LE' },
  { name: 'remoteGameName', chain: [RFU_LINK_STATUS, 0x1a], bytes: 4, read: 'readUInt32LE' },
  { name: 'remoteGameId', chain: [RFU_LINK_STATUS, 0x25], bytes: 2, read: 'readUInt16LE' },
  // The outgoing 64-byte Boktai roster begins with pending, sent, slots, and count.
  { name: 'rosterHeader', chain: [WIRELESS_CONTROLLER, 0x134], bytes: 4, read: 'readUInt32LE' },
  { name: 'receivedPacketHeader', chain: [WIRELESS_CONTROLLER, 0xc4], bytes: 2, read: 'readUInt16LE' },
  { name: 'gameExchangeFlags', chain: [0x020000fc, 0x20], bytes: 4, read: 'readUInt32LE' },
  { name: 'gameMenuState', chain: [0x020000fc, 0x28], bytes: 1, read: 'readUInt8' },
];

const rfuCrossoverRoundFields = [
  ...rfuCrossoverFields,
  { name: 'receivedPayload', chain: [WIRELESS_CONTROLLER, 0xc8], bytes: 4, read: 'readUInt32LE' },
  { name: 'roundTimeLeft', chain: [0x020000fc, 0x1c], bytes: 2, read: 'readUInt16LE' },
  { name: 'remoteHealth', chain: [0x020000fc, 0x4c], bytes: 2, read: 'readUInt16LE' },
  { name: 'remoteElapsed', chain: [0x020000fc, 0x50], bytes: 4, read: 'readUInt32LE' },
  { name: 'outcome', chain: [0x020000fc, 0x2f], bytes: 1, read: 'readUInt8' },
  { name: 'saveResult', chain: [0x020000fc, 0x36], bytes: 1, read: 'readUInt8' },
  { name: 'points', chain: [0x030053f8, 0xc], bytes: 4, read: 'readUInt32LE' },
  { name: 'matchAndWinCounters', chain: [0x030053f8, 0x14], bytes: 4, read: 'readUInt32LE' },
];

const rfuLinkRecoveryFields = [
  ...rfuCrossoverRoundFields.filter(({ name }) =>
    ['scene', 'controllerActive', 'controllerOperation', 'adapterPower', 'acceptedSlots',
      'connectedSlots', 'gameMenuState', 'roundTimeLeft', 'points', 'matchAndWinCounters'].includes(name)),
  { name: 'slotStrength', chain: [RFU_LINK_STATUS, 0xa], bytes: 1, read: 'readUInt8' },
  { name: 'missingSlots', chain: [RFU_LINK_STATUS, 3], bytes: 1, read: 'readUInt8' },
  { name: 'missedStrengthChecks', chain: [0x03006a84, 0xa], bytes: 1, read: 'readUInt8' },
  { name: 'recoveringSlots', at: RFU_MANAGER + 0x30, bytes: 1, read: 'readUInt8' },
  { name: 'recoveryTimer', at: RFU_MANAGER + 0x34, bytes: 2, read: 'readUInt16LE' },
  { name: 'controllerStatus', chain: [WIRELESS_CONTROLLER, 0x33], bytes: 1, read: 'readUInt8' },
  { name: 'controllerDisconnectMode', chain: [WIRELESS_CONTROLLER, 0x3f], bytes: 1, read: 'readUInt8' },
  { name: 'lastStatus', at: 0x020000f0, bytes: 4, read: 'readUInt32LE' },
  { name: 'statusMenuActive', pointer: WIRELESS_STATUS_MENU, bytes: 4, read: 'readUInt32LE' },
  { name: 'statusMenuState', chain: [WIRELESS_STATUS_MENU, 0x18], bytes: 1, read: 'readUInt8' },
  { name: 'statusMenuTimer', chain: [WIRELESS_STATUS_MENU, 0x1c], bytes: 4, read: 'readUInt32LE' },
  { name: 'statusWindow', chain: [WIRELESS_STATUS_MENU, 0x20], bytes: 4, read: 'readInt32LE' },
  { name: 'hudControlMode', chain: [HUD_STATE, 0xa5e], bytes: 1, read: 'readUInt8' },
  { name: 'backgroundPaletteColor', at: 0x03004fc2, bytes: 2, read: 'readUInt16LE' },
  { name: 'pauseFlags', at: 0x0300523c, bytes: 4, read: 'readUInt32LE' },
];

export const sceneObservers = {
  'bike-lobby-v1': [
    scene,
    { name: 'state', base: LINK_SESSION, offset: 0x1c, bytes: 1, read: 'readUInt8' },
    { name: 'participants', base: LINK_SESSION, offset: 0x1a, bytes: 2, read: 'readUInt16LE' },
    { name: 'parentWord', base: LINK_SESSION, offset: 0x68, bytes: 2, read: 'readUInt16LE' },
    { name: 'childWord', base: LINK_SESSION, offset: 0x6a, bytes: 2, read: 'readUInt16LE' },
    { name: 'slot2Word', base: LINK_SESSION, offset: 0x6c, bytes: 2, read: 'readUInt16LE' },
    { name: 'slot3Word', base: LINK_SESSION, offset: 0x6e, bytes: 2, read: 'readUInt16LE' },
    { name: 'parentReady', base: LINK_SESSION, offset: 0x70, bytes: 1, read: 'readUInt8' },
    { name: 'childReady', base: LINK_SESSION, offset: 0x71, bytes: 1, read: 'readUInt8' },
    // AnimSprite.glyphKind in the first two entries of LinkPanel.animations.
    { name: 'parentGlyph', base: LINK_PANEL, offset: 0x20, bytes: 2, read: 'readUInt16LE' },
    { name: 'childGlyph', base: LINK_PANEL, offset: 0x80, bytes: 2, read: 'readUInt16LE' },
  ],
  'bike-race-v1': [
    scene,
    { name: 'sessionActive', pointer: LINK_SESSION, bytes: 4, read: 'readUInt32LE' },
    { name: 'state', chain: [LINK_SESSION, 0x1c], bytes: 1, read: 'readUInt8' },
    { name: 'participants', chain: [LINK_SESSION, 0x1a], bytes: 2, read: 'readUInt16LE' },
    { name: 'parentMode', chain: [LINK_SESSION, 0x68], bytes: 2, read: 'readUInt16LE', mask: 0x3c00 },
    { name: 'childMode', chain: [LINK_SESSION, 0x6a], bytes: 2, read: 'readUInt16LE', mask: 0x3c00 },
    { name: 'sentBytes', chain: [LINK_SESSION, 0x7a], bytes: 2, read: 'readUInt16LE' },
    { name: 'parentReceivedBytes', chain: [LINK_SESSION, 0x7c], bytes: 2, read: 'readUInt16LE' },
    { name: 'childReceivedBytes', chain: [LINK_SESSION, 0x7e], bytes: 2, read: 'readUInt16LE' },
    { name: 'selectionPage', chain: [LINK_SESSION, 0x4c], bytes: 1, read: 'readUInt8' },
    { name: 'sendBit', chain: [LINK_SESSION, 0x4e], bytes: 1, read: 'readUInt8' },
    { name: 'playerValueSum', chain: [LINK_SESSION, 0x60], bytes: 2, read: 'readUInt16LE' },
    { name: 'choiceTextWord', chain: [LINK_SESSION, 0x214], bytes: 4, read: 'readUInt32LE' },
    { name: 'parentPoints', chain: [LINK_SESSION, 0x84], bytes: 2, read: 'readInt16LE' },
    { name: 'childPoints', chain: [LINK_SESSION, 0x86], bytes: 2, read: 'readInt16LE' },
    { name: 'parentFinish', chain: [LINK_SESSION, 0x24c], bytes: 4, read: 'readUInt32LE' },
    { name: 'childFinish', chain: [LINK_SESSION, 0x250], bytes: 4, read: 'readUInt32LE' },
    { name: 'raceCount', offset: 0x7b4, bytes: 2, read: 'readInt16LE' },
    { name: 'parentKeys', at: 0x03005274, bytes: 2, read: 'readUInt16LE' },
    { name: 'childKeys', at: 0x03005276, bytes: 2, read: 'readUInt16LE' },
    ...['parent', 'child'].flatMap((rider, i) => [
      { name: `${rider}X`, chain: [BIKE_RIDERS + 4 * i, 0x28], bytes: 4, read: 'readInt32LE' },
      { name: `${rider}Y`, chain: [BIKE_RIDERS + 4 * i, 0x2c], bytes: 4, read: 'readInt32LE' },
      { name: `${rider}Z`, chain: [BIKE_RIDERS + 4 * i, 0x30], bytes: 4, read: 'readInt32LE' },
      { name: `${rider}Weapon`, chain: [BIKE_RIDERS + 4 * i, 0x2cd], bytes: 1, read: 'readUInt8' },
      { name: `${rider}Charge`, chain: [BIKE_RIDERS + 4 * i, 0x2d6], bytes: 2, read: 'readUInt16LE' },
    ]),
    { name: 'shotActive', chain: [BIKE_SHOT_POOL, 0xe7], bytes: 1, read: 'readUInt8' },
  ],
  'data-distribution-v1': [
    scene,
    { name: 'monitorActive', pointer: SLOT_MONITOR, bytes: 4, read: 'readUInt32LE' },
    { name: 'localRole', chain: [SLOT_MONITOR, 0x24], bytes: 4, read: 'readInt32LE' },
    { name: 'matchingPackets', chain: [SLOT_MONITOR, 0x38], bytes: 4, read: 'readInt32LE' },
    { name: 'sendWord', chain: [SLOT_MONITOR, 0x60], bytes: 2, read: 'readUInt16LE' },
    { name: 'parentWord', chain: [SLOT_MONITOR, 0x62], bytes: 2, read: 'readUInt16LE' },
    { name: 'localWord', chain: [SLOT_MONITOR, 0x64], bytes: 2, read: 'readUInt16LE' },
    { name: 'rewardMode', chain: [SLOT_MONITOR, 0x6f], bytes: 1, read: 'readUInt8' },
    // The message task shows the prize notice and drives the normal save.
    { name: 'noticeMode', task: [11, 0x081099e4], offset: 0x34, bytes: 1, read: 'readUInt8' },
    { name: 'noticeResult', task: [11, 0x081099e4], offset: 0x38, bytes: 4, read: 'readUInt32LE' },
    { name: 'astroFlag', offset: 0x820, bytes: 4, read: 'readUInt32LE', mask: 1 << 3 },
    ...Array.from({ length: 8 }, (_, i) =>
      ({ name: `lens${i}`, offset: 0x828 + 2 * i, bytes: 2, read: 'readInt16LE' })),
  ],
  'rfu-adapter-v1': rfuAdapterFields,
  'rfu-crossover-v1': rfuCrossoverFields,
  'rfu-crossover-wrong-serial-v1': rfuCrossoverFields.filter(({ name }) =>
    ['scene', 'controllerActive', 'controllerOperation', 'adapterId', 'adapterPower', 'managerState',
      'connectedSlots', 'acceptedSlots', 'controllerSlots', 'getNameSlots', 'remoteAdapterId',
      'remoteSerial', 'remoteGameName', 'remoteGameId', 'rosterHeader'].includes(name)),
  'rfu-crossover-decline-v1': [
    ...rfuCrossoverFields,
    { name: 'lostSlots', chain: [WIRELESS_CONTROLLER, 0x35], bytes: 1, read: 'readUInt8' },
  ],
  'rfu-crossover-round-v1': rfuCrossoverRoundFields,
  'rfu-crossover-selection-v1': [
    ...rfuCrossoverRoundFields.filter(({ name }) =>
      ['scene', 'controllerActive', 'controllerOperation', 'acceptedSlots', 'receivedPacketHeader',
        'receivedPayload', 'gameExchangeFlags', 'gameMenuState', 'roundTimeLeft', 'remoteHealth',
        'remoteElapsed', 'saveResult', 'points', 'matchAndWinCounters'].includes(name)),
    { name: 'itemSlot', offset: 0x50, bytes: 2, read: 'readInt16LE' },
    { name: 'equipmentSlot', offset: 0x52, bytes: 2, read: 'readInt16LE' },
    { name: 'firstTwoItemChoices', offset: 0x68, bytes: 4, read: 'readUInt32LE' },
    { name: 'firstTwoEquipmentChoices', offset: 0x88, bytes: 4, read: 'readUInt32LE' },
    { name: 'itemModeEnabled', chain: [0x020000fc, 0x32], bytes: 1, read: 'readUInt8' },
    { name: 'itemMode', chain: [0x020000fc, 0x42], bytes: 1, read: 'readUInt8' },
    { name: 'queuedItemCounts', chain: [0x020000fc, 0x38], bytes: 4, read: 'readUInt32LE' },
    { name: 'itemMask', chain: [0x020000fc, 0x70], bytes: 4, read: 'readUInt32LE' },
    { name: 'equipmentMask', chain: [0x020000fc, 0x74], bytes: 4, read: 'readUInt32LE' },
    { name: 'actionVariant', chain: [PLAYER0, 0xac9], bytes: 1, read: 'readUInt8' },
  ],
  'rfu-crossover-timeout-v1': [
    ...rfuCrossoverRoundFields.filter(({ name }) =>
      !['candidateParents', 'localSerial', 'remoteGameName', 'remoteGameId'].includes(name)),
    { name: 'roundCount', chain: [0x020000fc, 0x1e], bytes: 2, read: 'readUInt16LE' },
    { name: 'roundActive', chain: [0x020000fc, 0x37], bytes: 1, read: 'readUInt8' },
    // Three time digits each (minutes, seconds, centiseconds) in the results panel.
    { name: 'localResultTime', chain: [0x02000104, 0x1e], bytes: 4, read: 'readUInt32LE', mask: 0xffffff },
    { name: 'remoteResultTime', chain: [0x02000104, 0x21], bytes: 4, read: 'readUInt32LE', mask: 0xffffff },
  ],
  'rfu-crossover-combat-v1': [
    ...rfuCrossoverRoundFields.filter(({ name }) =>
      ['scene', 'controllerActive', 'acceptedSlots', 'gameExchangeFlags', 'gameMenuState',
        'roundTimeLeft', 'remoteHealth', 'outcome', 'saveResult', 'points',
        'matchAndWinCounters'].includes(name)),
    { name: 'roundCount', chain: [0x020000fc, 0x1e], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
    { name: 'playerHealth', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerEnergy', chain: [PLAYER0, 0x428], bytes: 2, read: 'readUInt16LE' },
    { name: 'countX', chain: [SCENE_ACTOR_SLOT0, 0x260], bytes: 2, read: 'readInt16LE' },
    { name: 'countZ', chain: [SCENE_ACTOR_SLOT0, 0x264], bytes: 2, read: 'readInt16LE' },
    { name: 'countHealth', chain: [SCENE_ACTOR_SLOT0, 0x94], bytes: 2, read: 'readInt16LE' },
    { name: 'localItemCounts', chain: [0x020000fc, 0x3c], bytes: 4, read: 'readUInt32LE' },
    { name: 'matchScore', chain: [0x020000fc, 0xdc], bytes: 4, read: 'readInt32LE' },
    // Fruit type 3 moves through the merge slot (7), then the outgoing slot (3).
    ...[['mergingFruit', 7], ['outgoingFruit', 3]].flatMap(([name, slot]) => {
      const item = 0x5c + 0xb0 * slot;
      return [
        { name: `${name}State`, chain: [WIRELESS_GAME_ITEMS, item], bytes: 1, read: 'readUInt8' },
        { name: `${name}Position`, chain: [WIRELESS_GAME_ITEMS, item + 0x70], bytes: 4, read: 'readUInt32LE' },
      ];
    }),
    { name: 'sentPacketHeader', chain: [WIRELESS_CONTROLLER, 0xb8], bytes: 2, read: 'readUInt16LE' },
    { name: 'sentPayload', chain: [WIRELESS_CONTROLLER, 0xbc], bytes: 4, read: 'readUInt32LE' },
  ],
  'rfu-crossover-form-v1': [
    ...rfuCrossoverRoundFields.filter(({ name }) =>
      ['scene', 'controllerActive', 'acceptedSlots', 'gameExchangeFlags', 'gameMenuState',
        'roundTimeLeft', 'remoteHealth', 'remoteElapsed', 'outcome', 'saveResult', 'points',
        'matchAndWinCounters'].includes(name)),
    { name: 'roundCount', chain: [0x020000fc, 0x1e], bytes: 2, read: 'readUInt16LE' },
    { name: 'form', chain: [0x020000fc, 0xec], bytes: 1, read: 'readUInt8' },
    { name: 'equipmentMask', chain: [0x020000fc, 0x74], bytes: 4, read: 'readUInt32LE' },
    { name: 'equipmentSlot', offset: 0x52, bytes: 2, read: 'readInt16LE' },
    ...Array.from({ length: 4 }, (_, slot) =>
      ({ name: `equipmentChoice${slot}`, offset: 0x88 + 2 * slot, bytes: 2, read: 'readInt16LE' })),
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
    { name: 'playerHealth', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerMode', chain: [PLAYER0, 0x418], bytes: 1, read: 'readUInt8' },
    { name: 'playerSequence', chain: [PLAYER0, 0x457], bytes: 1, read: 'readUInt8' },
  ],
  'rfu-crossover-local-defeat-v1': [
    ...rfuCrossoverRoundFields.filter(({ name }) =>
      ['scene', 'controllerActive', 'acceptedSlots', 'gameExchangeFlags', 'gameMenuState',
        'roundTimeLeft', 'remoteHealth', 'remoteElapsed', 'outcome', 'saveResult', 'points',
        'matchAndWinCounters'].includes(name)),
    { name: 'roundCount', chain: [0x020000fc, 0x1e], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerHealth', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerSequence', chain: [PLAYER0, 0x457], bytes: 1, read: 'readUInt8' },
    { name: 'playerDefeated', chain: [0x020000fc, 0x2d], bytes: 1, read: 'readUInt8' },
    { name: 'localResult', chain: [0x020000fc, 0x43], bytes: 1, read: 'readUInt8' },
    { name: 'localElapsed', chain: [0x020000fc, 0x44], bytes: 4, read: 'readUInt32LE' },
    { name: 'remoteResult', chain: [0x020000fc, 0x4f], bytes: 1, read: 'readUInt8' },
    { name: 'sentPacketHeader', chain: [WIRELESS_CONTROLLER, 0xb8], bytes: 2, read: 'readUInt16LE' },
    { name: 'sentPayload', chain: [WIRELESS_CONTROLLER, 0xbc], bytes: 4, read: 'readUInt32LE' },
    { name: 'localResultTime', chain: [0x02000104, 0x1e], bytes: 4, read: 'readUInt32LE', mask: 0xffffff },
    { name: 'remoteResultTime', chain: [0x02000104, 0x21], bytes: 4, read: 'readUInt32LE', mask: 0xffffff },
  ],
  'rfu-crossover-fruit-v1': [
    ...rfuCrossoverRoundFields.filter(({ name }) =>
      ['scene', 'controllerActive', 'acceptedSlots', 'gameMenuState', 'roundTimeLeft',
        'receivedPayload', 'remoteHealth', 'remoteElapsed', 'saveResult', 'points',
        'matchAndWinCounters'].includes(name)),
    { name: 'playerHealth', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'currentFruitCounts', chain: [WIRELESS_GAME_ITEMS, 0x18], bytes: 4, read: 'readUInt32LE' },
    // Incoming item slots 13 through 15 hold the state, entry flag, pending flag, and count.
    ...[1, 2, 3].map(type => ({
      name: `incomingFruit${type}`, chain: [WIRELESS_GAME_ITEMS, 0x5c + 0xb0 * (12 + type)],
      bytes: 4, read: 'readUInt32LE',
    })),
    { name: 'effectActorsUsed', chain: [SCENE_EFFECT_QUEUE, 0x1c], bytes: 1, read: 'readUInt8' },
    { name: 'effectRingsUsed', chain: [SCENE_EFFECT_QUEUE, 0x1d], bytes: 1, read: 'readUInt8' },
    { name: 'effectWriteIndex', chain: [SCENE_EFFECT_QUEUE, 0x1e], bytes: 1, read: 'readUInt8' },
    { name: 'effectReadIndex', chain: [SCENE_EFFECT_QUEUE, 0x1f], bytes: 1, read: 'readUInt8' },
    // Each request packs its type, side, and remaining spawn count into three bytes.
    { name: 'effectRequest0', chain: [SCENE_EFFECT_QUEUE, 0x2c], bytes: 4, read: 'readUInt32LE', mask: 0xffffff },
    { name: 'effectRequest1', chain: [SCENE_EFFECT_QUEUE, 0x30], bytes: 4, read: 'readUInt32LE', mask: 0xffffff },
    { name: 'effectActorState', chain: [SCENE_EFFECT_QUEUE, 0x18b], bytes: 1, read: 'readUInt8' },
  ],
  'rfu-crossover-signal-loss-v1': rfuLinkRecoveryFields,
  'rfu-crossover-request-error-v1': rfuLinkRecoveryFields,
  'rfu-crossover-oversize-status-v1': [
    ...rfuLinkRecoveryFields.filter(({ name }) =>
      ['scene', 'controllerOperation', 'controllerStatus', 'connectedSlots', 'acceptedSlots',
        'gameMenuState', 'roundTimeLeft', 'slotStrength', 'statusMenuState', 'statusWindow',
        'pauseFlags', 'points', 'matchAndWinCounters'].includes(name)),
    { name: 'niReceiveState', chain: [0x03006a70, 0x34], bytes: 2, read: 'readUInt16LE' },
    { name: 'niReceiveError', chain: [0x03006a70, 0x4c], bytes: 2, read: 'readUInt16LE' },
    { name: 'niDeclaredBytes', chain: [0x03006a70, 0x64], bytes: 4, read: 'readUInt32LE' },
    { name: 'niBufferBytes', chain: [0x03006a70, 0x6c], bytes: 4, read: 'readUInt32LE' },
    ...rfuCrossoverRoundFields.filter(({ name }) => ['receivedPayload', 'remoteHealth'].includes(name)),
  ],
  'rfu-crossover-recovery-v1': [
    ...rfuLinkRecoveryFields,
    ...rfuCrossoverRoundFields.filter(({ name }) =>
      ['receivedPacketHeader', 'receivedPayload', 'remoteHealth', 'remoteElapsed',
        'outcome', 'saveResult'].includes(name)),
  ],
  // The sun level the solar task derives from the light sensor (gGameState->unk876,
  // Solar_UpdateMeasurement): when a sensor change reaches the game (notes/port-differences-6).
  'solar-sensor-v1': [
    scene,
    { name: 'sunLevel', offset: 0x876, bytes: 2, read: 'readUInt16LE' },
  ],
  // Saturated sun exposure (Solar_UpdateSaturatedExposure): the clock time
  // Solar_SaveExposureTimestamp stores while the light is strong, the 0x502 counter that
  // grows in strong light and decays otherwise, and the exposure (0x504) that is cleared once
  // Solar_HasExposureCooldownElapsed sees 180 seconds since the stored time.
  'solar-exposure-v1': [
    scene,
    { name: 'exposureDate', offset: 0x4f0, bytes: 4, read: 'readUInt32LE' },
    { name: 'exposureHour', offset: 0x4f4, bytes: 4, read: 'readInt32LE' },
    { name: 'exposureMinute', offset: 0x4f8, bytes: 4, read: 'readInt32LE' },
    { name: 'exposureSecond', offset: 0x4fc, bytes: 4, read: 'readInt32LE' },
    { name: 'particleRate', offset: 0x502, bytes: 2, read: 'readInt16LE' },
    { name: 'exposure', offset: 0x504, bytes: 4, read: 'readInt32LE' },
  ],
  'solar-bank-v1': [
    scene,
    { name: 'wallet', offset: 0x77c, bytes: 4, read: 'readInt32LE' },
    { name: 'bank', offset: 0x7b0, bytes: 2, read: 'readInt16LE' },
  ],
  // The modifier menu's stat preview column on BG 2 (gBgRecords[2].map, 0x03004CBC; the menu's
  // layer is 16 wide, rows of 32 entries): the first tile of rows 13-16 at column 8, where
  // ModifierMenu_DrawStatComparison writes digits and ModifierMenu_DrawUnavailableStat the blank
  // tile 0x10 for a modifier the player does not own.
  'modifier-stat-tiles-v1': [
    scene,
    ...[13, 14, 15, 16].map((y) => ({ name: `statTile${y}`, chain: [0x03004cbc, 2 * (32 * y + 8)], bytes: 2,
      read: 'readUInt16LE' })),
  ],
  // The first scene-actor registry entry (gSceneActorRegistryNode, EWRAM 0x020004AC; node +4 is
  // the actor) and the player's life: the entry's behavior index (+0x2AA, behavior2AA, indexes
  // behaviorCallbacks), position x and z (body.position, +0x5C and +0x60) and health (+0x9C).
  // In the 3998 Axe room the Axe is the only entry: behavior 0 is the fade-out attack, 1 the
  // wait for its relocation (ActorGroup_ResetActivePhase), 3 the pursuit it resets to.
  'registry-actor-phase-v1': [
    scene,
    { name: 'playerLife', base: PLAYER0, offset: 0x424, bytes: 2, read: 'readUInt16LE' },
    { name: 'actorBehavior', chain: [0x020004ac, 4, 0x2aa], bytes: 1, read: 'readUInt8' },
    { name: 'actorX', chain: [0x020004ac, 4, 0x5c], bytes: 2, read: 'readUInt16LE' },
    { name: 'actorZ', chain: [0x020004ac, 4, 0x60], bytes: 2, read: 'readUInt16LE' },
    { name: 'actorHealth', chain: [0x020004ac, 4, 0x9c], bytes: 2, read: 'readUInt16LE' },
  ],
  // A shop's balance and the first consumable slot (GameState +0x160, itemStorage.consumableIds):
  // when a sale credits the balance and a discard clears the slot, each at the end of the item's
  // 12-frame move to the counter or the bin (SceneInput_BeginPairTransition).
  'shop-bank-consumable-v1': [
    scene,
    { name: 'bank', offset: 0x7b0, bytes: 2, read: 'readInt16LE' },
    { name: 'consumable0', offset: 0x160, bytes: 2, read: 'readInt16LE' },
  ],
  // The Solar Station and the wall look-out (pilot sealed-prison-solar-station): the wallet
  // a station draws from (ResourceStation_TransferStoredResource), the player's energy, and
  // the camera offset Player_BeginDirectionalCameraOffset raises while R is held at a wall.
  'player-station-camera-v1': [
    scene,
    { name: 'wallet', offset: 0x77c, bytes: 4, read: 'readInt32LE' },
    { name: 'energy', base: PLAYER0, offset: 0x428, bytes: 2, read: 'readUInt16LE' },
    { name: 'cameraOffsetActive', base: PLAYER0, offset: 0x4b6, bytes: 2, read: 'readInt16LE' },
  ],
  // The player's position and sequence (pilot white-forest-quick-step: L with action request
  // kind 0 starts sequence 2, Player_UpdateBriefAction, a 15-frame step).
  'player-position-v1': [
    scene,
    { name: 'x', base: PLAYER0, offset: 0x30, bytes: 2, read: 'readInt16LE' },
    { name: 'z', base: PLAYER0, offset: 0x34, bytes: 2, read: 'readInt16LE' },
    { name: 'sequence', base: PLAYER0, offset: 0x457, bytes: 1, read: 'readUInt8' },
  ],
  'dark-loan-v1': [
    scene,
    { name: 'energy', offset: 0x2c, bytes: 2, read: 'readUInt16LE' },
    { name: 'loanBalance', offset: 0x50c, bytes: 4, read: 'readInt32LE' },
    { name: 'loanTotal', offset: 0x51c, bytes: 4, read: 'readInt32LE' },
  ],
  'lifeless-town-switch-v1': [
    scene,
    { name: 'firstPlate', base: SCRIPT_LOCALS, offset: 0xf0, bytes: 1, read: 'readUInt8' },
    { name: 'secondPlate', base: SCRIPT_LOCALS, offset: 0x2ad, bytes: 1, read: 'readUInt8' },
    { name: 'firstPlateId', base: FLOOR_SWITCH_MANAGER, offset: 0x60, bytes: 4, read: 'readUInt32LE' },
    { name: 'secondPlateId', base: FLOOR_SWITCH_MANAGER, offset: 0xf0, bytes: 4, read: 'readUInt32LE' },
    { name: 'firstPlateFlags', base: FLOOR_SWITCH_MANAGER, offset: 0xa0, bytes: 2, read: 'readUInt16LE' },
    { name: 'secondPlateFlags', base: FLOOR_SWITCH_MANAGER, offset: 0x130, bytes: 2, read: 'readUInt16LE' },
  ],
  'coffin-bike-coach-v1': [
    scene,
    { name: 'pendingChoice', base: SCRIPT_LOCALS, offset: 0x1d4, bytes: 2, read: 'readUInt16LE' },
  ],
  // The weather items (pilot bike-exchange-weather-items): the first bag slot and the two
  // forecast flags item action kind 8 sets (PauseMenu_ApplyCharacterSelection): +0x610 holds
  // the sun at level 2 or more, +0x612 caps it at 2 (Solar_ApplyIntensityModifiers), each
  // shown on the HUD with the item's icon (27, 28) until the next day
  // (Solar_ResetDailyExposureIfNewDay).
  'weather-items-v1': [
    scene,
    { name: 'carriedSlot0', offset: 0xa0, bytes: 2, read: 'readInt16LE' },
    { name: 'sunForecast', offset: 0x610, bytes: 2, read: 'readInt16LE' },
    { name: 'rainForecast', offset: 0x612, bytes: 2, read: 'readInt16LE' },
  ],
  'san-miguel-storage-v1': [
    scene,
    { name: 'carriedSlot0', offset: 0xa0, bytes: 2, read: 'readInt16LE' },
    { name: 'storedSlot23', offset: 0xce, bytes: 2, read: 'readInt16LE' },
  ],
  // The bag's first and sixth carried slots (GameState +0xA0 + 2n): their order after a move
  // and after the shop's sort (Inventory_SortConsumables).
  'san-miguel-bag-order-v1': [
    scene,
    { name: 'carriedSlot0', offset: 0xa0, bytes: 2, read: 'readInt16LE' },
    { name: 'carriedSlot5', offset: 0xaa, bytes: 2, read: 'readInt16LE' },
  ],
  'san-miguel-storage-equipment-v1': [
    scene,
    { name: 'carriedSlot0', offset: 0x1c0, bytes: 1, read: 'readUInt8' },
    { name: 'carriedSlot1', offset: 0x1d0, bytes: 1, read: 'readUInt8' },
    { name: 'storedSlot0', offset: 0x2c0, bytes: 1, read: 'readUInt8' },
    { name: 'equippedSlot', offset: 0x68, bytes: 2, read: 'readInt16LE' },
  ],
  'san-miguel-kuro-v1': [
    scene,
    { name: 'houseMode', base: GAME_VARIABLES, offset: 0x178, bytes: 1, read: 'readUInt8' },
    { name: 'hasSpoken', base: SCRIPT_LOCALS, offset: 0xff, bytes: 1, read: 'readUInt8', mask: 0x20 },
  ],
  'san-miguel-kuro-return-v1': [
    scene, cutsceneStep,
    { name: 'valuableSlot2', offset: 0x83c, bytes: 2, read: 'readInt16LE' },
  ],
  'san-miguel-first-house-visit-v1': [scene, entrance, cutsceneStep],
  'options-tutorial-otenko-v1': [
    scene,
    { name: 'demoSource', base: GAME_VARIABLES, offset: 0x29e, bytes: 1, read: 'readUInt8' },
    { name: 'chapter', base: GAME_VARIABLES, offset: 0x29f, bytes: 1, read: 'readUInt8' },
    { name: 'controllerPresent', pointer: SCRIPTED_ACTOR_CONTROLLER, bytes: 4, read: 'readUInt32LE' },
  ],
  'lifeless-town-trinity-v1': [
    scene,
    cutsceneStep,
    { name: 'talkFlag', base: SCRIPT_LOCALS, offset: 0xf0, bytes: 1, read: 'readUInt8' },
  ],
  'white-forest-trinity-wall-v1': [
    scene, entrance, story,
    { name: 'frameSlot4', offset: 0x4c8, bytes: 2, read: 'readUInt16LE' },
  ],
  'hresvelgr-lift-arrival-v1': [scene, entrance, story],
  'hresvelgr-solar-roots-v1': [
    scene,
    // SolarRootManager entries start at 0x5c and use a 0x118-byte stride.
    { name: 'westHits', base: SOLAR_ROOT_MANAGER, offset: 0x26c, bytes: 2, read: 'readUInt16LE' },
    { name: 'westState', base: SOLAR_ROOT_MANAGER, offset: 0x276, bytes: 1, read: 'readUInt8' },
    { name: 'centerHits', base: SOLAR_ROOT_MANAGER, offset: 0x384, bytes: 2, read: 'readUInt16LE' },
    { name: 'centerState', base: SOLAR_ROOT_MANAGER, offset: 0x38e, bytes: 1, read: 'readUInt8' },
  ],
  'hresvelgr-trinity-warning-v1': [
    scene,
    { name: 'trinityHits', base: SCRIPT_LOCALS, offset: 0x89, bytes: 1, read: 'readUInt8' },
    { name: 'warningActive', base: SCRIPT_LOCALS, offset: 0x221, bytes: 1, read: 'readUInt8', mask: 0x40 },
  ],
  'ratatosk-pile-driver-v1': [
    scene, story,
    { name: 'resourceIndex', base: PILE_DRIVER, offset: 0x133a, bytes: 1, read: 'readUInt8' },
    { name: 'phase', base: PILE_DRIVER, offset: 0x4fc, bytes: 2, read: 'readUInt16LE' },
    { name: 'activeGenerators', base: PILE_DRIVER, offset: 0x1f, bytes: 1, read: 'readUInt8' },
    { name: 'darkness', offset: 0x618, bytes: 4, read: 'readInt32LE' },
    { name: 'sunLevel', offset: 0x876, bytes: 2, read: 'readInt16LE' },
  ],
  'lost-paradise-carmilla-v1': [scene, cutsceneStep, story],
  'best-ending-otenko-v1': [scene, entrance, story, endingFlags],
  'credits-new-cycle-v1': [
    scene, entrance, story, endingFlags,
    { name: 'clearCount', offset: 0x59e, bytes: 2, read: 'readUInt16LE' },
  ],
  'san-miguel-weapon-shop-v1': [
    scene,
    { name: 'equipmentSlot0', offset: 0x1c0, bytes: 1, read: 'readUInt8' },
    { name: 'equipmentSlot5', offset: 0x210, bytes: 1, read: 'readUInt8' },
    { name: 'equipmentSlot6', offset: 0x220, bytes: 1, read: 'readUInt8' },
    { name: 'shopBalance', offset: 0x7b0, bytes: 2, read: 'readUInt16LE' },
  ],
  'san-miguel-forge-v1': [
    scene,
    { name: 'forgeCount', offset: 0x664, bytes: 2, read: 'readUInt16LE' },
    { name: 'equipmentCondition', offset: 0x1c2, bytes: 2, read: 'readUInt16LE' },
    { name: 'closePresses', base: GAME_VARIABLES, offset: 0x2b4, bytes: 2, read: 'readUInt16LE' },
    { name: 'missedPresses', base: GAME_VARIABLES, offset: 0x2b6, bytes: 2, read: 'readUInt16LE' },
  ],
  'san-miguel-forge-tutorial-v1': [scene, entrance],
  'san-miguel-monster-book-v1': [scene, entrance],
  // The sun clock after boot read the RTC (Clock_SyncFromRtc): the packed date (gSunClock.stamp),
  // the base hour and minute, and pad9, which the boot fallback date sets when the read fails
  // (recipe "rtcFault", notes/port-differences-6).
  'rtc-fault-v1': [
    scene,
    { name: 'sunClockDate', at: 0x03005430, bytes: 4, read: 'readUInt32LE' },
    { name: 'sunClockHour', at: 0x03005434, bytes: 1, read: 'readUInt8' },
    { name: 'sunClockMinute', at: 0x03005435, bytes: 1, read: 'readUInt8' },
    { name: 'sunClockFallback', at: 0x03005439, bytes: 1, read: 'readUInt8' },
  ],
  // Pause menu Sleep page (SceneHudState): the page, its input callback (an original Thumb
  // code word), the Yes delay that SelectionPanel_WaitThenSleep counts to 120 and the
  // 30-poll input cooldown it sets when it calls Power_EnterSleep.
  'pause-sleep-v1': [
    scene,
    { name: 'hudPage', base: HUD_STATE, offset: 0x1414, bytes: 1, read: 'readUInt8' },
    { name: 'hudPageInput', base: HUD_STATE, offset: 0xa54, bytes: 4, read: 'readUInt32LE' },
    { name: 'sleepDelay', base: HUD_STATE, offset: 0xa4e, bytes: 2, read: 'readUInt16LE' },
    { name: 'pageInputCooldown', base: HUD_STATE, offset: 0x48bc, bytes: 1, read: 'readUInt8' },
  ],
  // pause-sleep-v1 plus gSleepResumePending (IWRAM 0x03005404), which Power_EnterSleep sets after
  // the BIOS Stop returns and SceneLifecycle_UpdateTask clears when it calls SunClock_Refresh.
  'pause-sleep-v2': [
    scene,
    { name: 'hudPage', base: HUD_STATE, offset: 0x1414, bytes: 1, read: 'readUInt8' },
    { name: 'hudPageInput', base: HUD_STATE, offset: 0xa54, bytes: 4, read: 'readUInt32LE' },
    { name: 'sleepDelay', base: HUD_STATE, offset: 0xa4e, bytes: 2, read: 'readUInt16LE' },
    { name: 'pageInputCooldown', base: HUD_STATE, offset: 0x48bc, bytes: 1, read: 'readUInt8' },
    { name: 'sleepResumePending', at: 0x03005404, bytes: 4, read: 'readUInt32LE' },
  ],
  // The weekday Clock_GetWeekdayFromScript writes into the script's local (0x28c) and the
  // message script the doll then shows (MessageWindow +0x1a4, a ROM address on both engines).
  'clock-doll-weekday-v1': [
    scene,
    { name: 'scriptWeekday', base: SCRIPT_LOCALS, offset: 0x28c, bytes: 2, read: 'readUInt16LE' },
    { name: 'messageScript', base: MESSAGE_WINDOW, offset: 0x1a4, bytes: 4, read: 'readUInt32LE' },
  ],
  // clock-doll-weekday-v1 plus gSunClock (IWRAM 0x03005430): the weekday it keeps (+8, which
  // Clock_GetWeekdayFromScript copies into the script local) and its hour, minute, second and
  // frame bytes (+4..+7, one word) that SunClock_TickFrame advances, rolling the weekday at midnight.
  'clock-doll-weekday-v2': [
    scene,
    { name: 'scriptWeekday', base: SCRIPT_LOCALS, offset: 0x28c, bytes: 2, read: 'readUInt16LE' },
    { name: 'messageScript', base: MESSAGE_WINDOW, offset: 0x1a4, bytes: 4, read: 'readUInt32LE' },
    { name: 'messageIndex', base: MESSAGE_WINDOW, offset: 0x180, bytes: 2, read: 'readUInt16LE' },
    { name: 'clockWeekday', at: 0x03005438, bytes: 1, read: 'readUInt8' },
    { name: 'clockHmsf', at: 0x03005434, bytes: 4, read: 'readUInt32LE' },
  ],
  // The doll chosen in the Dolls book (GameVariables 0x171) and the message script the moon
  // phase selects when the doll is inspected.
  'clock-doll-moon-v1': [
    scene,
    { name: 'doll', base: GAME_VARIABLES, offset: 0x171, bytes: 1, read: 'readUInt8' },
    { name: 'messageScript', base: MESSAGE_WINDOW, offset: 0x1a4, bytes: 4, read: 'readUInt32LE' },
  ],
  // Solar Gun frames and lenses (GameState), as tools/portcov/lane9_observe.mjs reads them:
  // frame slots 0-1 and 6-7, quick frame slots, lens slots 2-5 and the active lens slot.
  'gun-equipment-v1': [
    scene,
    { name: 'activeLensSlot', offset: 0x54, bytes: 2, read: 'readUInt16LE' },
    { name: 'frames01', offset: 0x4c0, bytes: 4, read: 'readUInt32LE' },
    { name: 'frames67', offset: 0x4cc, bytes: 4, read: 'readUInt32LE' },
    { name: 'quickFrames01', offset: 0x78, bytes: 4, read: 'readUInt32LE' },
    { name: 'quickFrames23', offset: 0x7c, bytes: 4, read: 'readUInt32LE' },
    { name: 'lenses23', offset: 0x82c, bytes: 4, read: 'readUInt32LE' },
    { name: 'lenses45', offset: 0x830, bytes: 4, read: 'readUInt32LE' },
  ],
  // The sixteen accessory bag slots (GameState 0x160, two 16-bit slots per word).
  'accessory-slots-v1': [
    scene,
    ...Array.from({ length: 8 }, (_, i) => ({ name: `slots${2 * i}${2 * i + 1}`, offset: 0x160 + 4 * i, bytes: 4,
      read: 'readUInt32LE' })),
  ],
  // The LINK mode menu (head of task list 11): its unlock-sequence history index and the
  // accepted flag set when the sixteenth press completes the sequence.
  'link-unlock-v1': [
    scene,
    { name: 'history', base: MODE_MENU, offset: 0x144, bytes: 4, read: 'readUInt32LE' },
    { name: 'accepted', base: MODE_MENU, offset: 0x20c, bytes: 4, read: 'readUInt32LE' },
  ],
  // The sixteen consumable bag slots (GameState +0xA0, s16 item ids, -1 empty) as eight words.
  // The first trigger in gTriggerManager's list (0x02000030; head +0x28) and the bag's last
  // slot: its opener slot (+4, 0xff for none), started (+9), flags (+6) and timer (+0x18).
  // A chest opened with a full bag (pilot full-bag-chest-refused) counts its timer to 32 in
  // Trigger_UpdateLockedPause, restarts it for Trigger_UpdateLockedRecovery, which then
  // releases the opener (actor -1).
  'chest-open-refused-v1': [
    scene,
    { name: 'bagSlot15', offset: 0xbe, bytes: 2, read: 'readInt16LE' },
    { name: 'actor', chain: [0x02000030, 0x28, 4], bytes: 1, read: 'readUInt8' },
    { name: 'flags', chain: [0x02000030, 0x28, 6], bytes: 1, read: 'readUInt8' },
    { name: 'started', chain: [0x02000030, 0x28, 9], bytes: 1, read: 'readUInt8' },
    { name: 'timer', chain: [0x02000030, 0x28, 0x18], bytes: 4, read: 'readUInt32LE' },
  ],
  // The first light fixture (gPooledInteractableManager 0x02000034, slots +0x1c): active +0,
  // state +2 (1 unlit, 2 lit, 3 LightFixture_React, 4 LightFixture_Activate), entered +4,
  // flash +5 and the per-state counter +0xc (pilot white-forest-candle-out).
  'light-fixture-state-v1': [
    scene,
    ...[['active', 0], ['state', 2], ['entered', 4], ['flash', 5]].map(([name, off]) =>
      ({ name, chain: [0x02000034, 0x1c, off], bytes: 1, read: 'readUInt8' })),
    { name: 'counter', chain: [0x02000034, 0x1c, 0xc], bytes: 4, read: 'readUInt32LE' },
  ],
  // The first three terrain modifiers of gTerrainModifierManager (0x02000028; list head +0x18,
  // next +0x20, id +0): the ids TerrainModifiers_DestroyById unlinks (pilot
  // dark-castle-destruction-demo); 0 past the end of the list.
  'terrain-modifiers-v1': [
    scene,
    { name: 'modifier0', chain: [0x02000028, 0x18, 0], bytes: 2, read: 'readUInt16LE' },
    { name: 'modifier1', chain: [0x02000028, 0x18, 0x20, 0], bytes: 2, read: 'readUInt16LE' },
    { name: 'modifier2', chain: [0x02000028, 0x18, 0x20, 0x20, 0], bytes: 2, read: 'readUInt16LE' },
  ],
  // The first two slots of gEffectManager (0x02000040; slots +0x28, stride 0x148): active +0,
  // count +1 and the states of particles 0 and 1 (+8, +0x58; 1 drift, 2
  // EffectParticle_UpdateHomingWide, 3 EffectParticle_UpdateDissipating, 4 arrival, 0 freed)
  // (pilot sealed-prison-crystal-particles).
  'homing-effect-v1': [
    scene,
    ...[0, 1].flatMap(i => [['active', 0], ['count', 1], ['state' + i + '0', 8], ['state' + i + '1', 0x58]]
      .map(([name, off]) => ({ name: name.startsWith('state') ? name : name + i,
        chain: [0x02000040, 0x28 + 0x148 * i + off], bytes: 1, read: 'readUInt8' }))),
  ],
  // The songs last started in music slots 20 and 25 (gMusicSlotSongs 03005470, u16 each;
  // Sound_PlaySong records them): slot 20 holds the wall knock (0xEB/0xEC), slot 25 the
  // locked-door sound 0x184 that Player_UpdateObjectPush plays when the knocked cell is a key
  // door's (SlidingDoors_HasTypeTwoResource) (pilot lifeless-town-knock-key-door).
  'knock-sound-v1': [
    scene,
    { name: 'song20', at: 0x03005470 + 40, bytes: 2, read: 'readUInt16LE' },
    { name: 'song25', at: 0x03005470 + 50, bytes: 2, read: 'readUInt16LE' },
  ],
  // The first falling object of gFallingObjectManager (0x0200046C; head +0x1C): type +2,
  // state +4 (type 1, states 1-3: FallingObject_UpdateShatter), timer +6, parameter +8 (30 once
  // the shatter starts) and remove +0xD; all 0 with no manager or no object; and the story
  // value (pilot paradise-phantom-sabata-rocks).
  'falling-object-v1': [
    scene,
    story,
    ...[['type', 2], ['state', 4], ['remove', 0xd]].map(([name, off]) =>
      ({ name, chain: [0x0200046c, 0x1c, off], bytes: 1, read: 'readUInt8' })),
    ...[['timer', 6], ['parameter', 8]].map(([name, off]) =>
      ({ name, chain: [0x0200046c, 0x1c, off], bytes: 2, read: 'readUInt16LE' })),
  ],
  // The object palette effect SceneCommands_BlendPalette starts (screen.blend_palette):
  // gObjPaletteEffect (0x030051C8, 1 while the blend runs), gObjFadeLevel (0x030051D4) and
  // gObjFadeFlags (0x03005210), with the story value (pilot white-forest-carmilla-blend).
  'obj-palette-blend-v1': [
    scene,
    story,
    { name: 'effect', at: 0x030051c8, bytes: 1, read: 'readUInt8' },
    { name: 'level', at: 0x030051d4, bytes: 4, read: 'readUInt32LE' },
    { name: 'flags', at: 0x03005210, bytes: 2, read: 'readUInt16LE' },
  ],
  // The Count (the task of list 8 whose destroy is Count_Destroy, 08028F48; struct StateActor
  // from the task): health +0x94 and the recovery pipeline SceneActorState_UpdateActionController
  // runs, actionAnimation +0xAA (the phase handlers' SceneActorState_SetAnimation), actionMode
  // +0xAC, actionIndex +0xAD, actionPhase +0xAE, actionTimer +0xC4 and animationSequence +0xB8
  // (the sprite sequence the requested state starts); all 0 with no Count. With
  // the story value and the cutscene step (pilot ancient-tree-count-rematch).
  'count-action-v1': [
    scene,
    story,
    cutsceneStep,
    { name: 'health', task: [8, 0x08028f48], offset: 0x94, bytes: 2, read: 'readUInt16LE' },
    ...[['animation', 0xaa], ['mode', 0xac], ['index', 0xad], ['phase', 0xae]].map(([name, offset]) =>
      ({ name, task: [8, 0x08028f48], offset, bytes: 1, read: 'readUInt8' })),
    { name: 'timer', task: [8, 0x08028f48], offset: 0xc4, bytes: 4, read: 'readUInt32LE' },
    { name: 'sequence', task: [8, 0x08028f48], offset: 0xb8, bytes: 2, read: 'readUInt16LE' },
  ],
  // The Count (list 8, destroy Count_Destroy) and his bat contact pool (ContactActorPool_Create:
  // list 8, destroy ContactActorPool_Destroy 08043C24): health (+0x94), resourceCost
  // (+0x39C, SceneActors_AddResourceCost), healthCost (+0x3A0, SceneActors_AddHealthCost),
  // baseline (+0x3A4, health when the pool started); the pool's state (+0x18, 1 while the
  // bats fly) and clearRequested (+0x1E, ContactActorPool_RequestClear) (pilot
  // lifeless-town-count-bats).
  'count-bats-v1': [
    scene,
    story,
    { name: 'health', task: [8, 0x08028f48], offset: 0x94, bytes: 2, read: 'readUInt16LE' },
    { name: 'poolState', task: [8, 0x08043c24], offset: 0x18, bytes: 4, read: 'readUInt32LE' },
    { name: 'resourceCost', task: [8, 0x08028f48], offset: 0x39c, bytes: 4, read: 'readUInt32LE' },
    { name: 'healthCost', task: [8, 0x08028f48], offset: 0x3a0, bytes: 4, read: 'readUInt32LE' },
    { name: 'baseline', task: [8, 0x08028f48], offset: 0x3a4, bytes: 4, read: 'readUInt32LE' },
    { name: 'clearRequested', task: [8, 0x08043c24], offset: 0x1e, bytes: 1, read: 'readUInt8' },
  ],
  // count-bats-v1 plus the pool's lifetime (+0x24; ContactActorPool_RequestClear sets 600)
  // and each bat's state (struct ContactActor, 0x16C bytes from +0x3C, state +1: 1 roaming,
  // 5 struck (ContactActor_UpdateReaction), 6 retreating) (pilot
  // lifeless-town-count-bats-strike).
  'count-bats-v2': [
    scene,
    story,
    { name: 'health', task: [8, 0x08028f48], offset: 0x94, bytes: 2, read: 'readUInt16LE' },
    { name: 'poolState', task: [8, 0x08043c24], offset: 0x18, bytes: 4, read: 'readUInt32LE' },
    { name: 'healthCost', task: [8, 0x08028f48], offset: 0x3a0, bytes: 4, read: 'readUInt32LE' },
    { name: 'baseline', task: [8, 0x08028f48], offset: 0x3a4, bytes: 4, read: 'readUInt32LE' },
    { name: 'clearRequested', task: [8, 0x08043c24], offset: 0x1e, bytes: 1, read: 'readUInt8' },
    { name: 'lifetime', task: [8, 0x08043c24], offset: 0x24, bytes: 4, read: 'readUInt32LE' },
    ...Array.from({ length: 16 }, (_, i) =>
      ({ name: `bat${i}`, task: [8, 0x08043c24], offset: 0x3c + i * 0x16c + 1, bytes: 1, read: 'readUInt8' })),
  ],
  // The interior Nidhoggr (NidhoggrDuel_Create: list 8, destroy NidhoggrDuel_Destroy
  // 0802BF88): requested (+0xAA), state (+0xAB), action (+0xAE), flags (+0x9C),
  // messageParameter (+0x1A7, scene command 17); gSparkParticlePool (02000168, created by
  // the first SparkParticle_Spawn) and gRandomIndex (03005308) (pilot nidhoggr-duel-body).
  'nidhoggr-body-v1': [
    scene,
    story,
    ...[['requested', 0xaa], ['state', 0xab], ['action', 0xae], ['messageParameter', 0x1a7]].map(([name, offset]) =>
      ({ name, task: [8, 0x0802bf88], offset, bytes: 1, read: 'readUInt8' })),
    { name: 'flags', task: [8, 0x0802bf88], offset: 0x9c, bytes: 4, read: 'readUInt32LE' },
    { name: 'sparkPool', at: 0x02000168, bytes: 4, read: 'readUInt32LE' },
    { name: 'randomIndex', at: 0x03005308, bytes: 2, read: 'readUInt16LE' },
  ],
  // The interior Nidhoggr (list 8, destroy NidhoggrDuel_Destroy 0802BF88): health (+0x94),
  // flags (+0x9C; 4 closes the damage collider, 0x40 lets Dark Fang take hold), requested
  // (+0xAA), state (+0xAB: 5 NidhoggrDuel_UpdateDamageHold, 6 UpdateDamageRecovery), active
  // (+0xAC, the controller: 1 runs the reaction actions) and action (+0xAE); his burst
  // (NidhoggrDuelBurst_Create: list 8, destroy NidhoggrDuelBurst_Destroy 0804822C) enabled
  // (+0x18) and contactTimer (+0x1A, NidhoggrDuelBurst_OnContact sets 18); the minion pool
  // (list 8, destroy NidhoggrDuelMinionPool_Destroy 080465CC) activeCount (+0x2C); the sprite
  // pool (SpritePool_Create: list 10, destroy SpritePool_Destroy 08019A78) slots 0-7 active
  // (0x18 + 0xB0 i + 4, ImpactFragment_Spawn's pieces until ImpactFragment_Update ends them)
  // and gRandomIndex (03005308) (pilot nidhoggr-duel-burst-bite).
  'nidhoggr-burst-v1': [
    scene,
    story,
    { name: 'health', task: [8, 0x0802bf88], offset: 0x94, bytes: 2, read: 'readUInt16LE' },
    { name: 'flags', task: [8, 0x0802bf88], offset: 0x9c, bytes: 4, read: 'readUInt32LE' },
    ...[['requested', 0xaa], ['state', 0xab], ['active', 0xac], ['action', 0xae]].map(([name, offset]) =>
      ({ name, task: [8, 0x0802bf88], offset, bytes: 1, read: 'readUInt8' })),
    { name: 'burst', task: [8, 0x0804822c], offset: 0x18, bytes: 1, read: 'readUInt8' },
    { name: 'contactTimer', task: [8, 0x0804822c], offset: 0x1a, bytes: 1, read: 'readUInt8' },
    { name: 'minions', task: [8, 0x080465cc], offset: 0x2c, bytes: 4, read: 'readUInt32LE' },
    ...Array.from({ length: 8 }, (_, i) =>
      ({ name: `piece${i}`, task: [10, 0x08019a78], offset: 0x18 + 0xb0 * i + 4, bytes: 1, read: 'readUInt8' })),
    { name: 'randomIndex', at: 0x03005308, bytes: 2, read: 'readUInt16LE' },
  ],
  // The coffin (gTetherActor 0x02000488, struct TetherActor) through a floor-trap fall and its
  // return: state (+0x255), stateFrame (+0x256), shakeX (+0x37e), displayOffsetY (+0x380),
  // shakeZ (+0x382), chargeReady (+0x384), charge (+0x386); and gRandomIndex, which the ring of
  // particle bursts TetherActor_EmitRingEffects creates advances (pilot
  // lifeless-town-coffin-trap-bounce).
  'coffin-bounce-v1': [
    scene,
    story,
    { name: 'state', chain: [0x02000488, 0x255], bytes: 1, read: 'readUInt8' },
    ...[['stateFrame', 0x256, 'readUInt16LE'], ['shakeX', 0x37e, 'readInt16LE'],
      ['displayOffsetY', 0x380, 'readUInt16LE'], ['shakeZ', 0x382, 'readInt16LE'],
      ['chargeReady', 0x384, 'readUInt16LE'], ['charge', 0x386, 'readUInt16LE']].map(([name, off, read]) =>
      ({ name, chain: [0x02000488, off], bytes: 2, read })),
    { name: 'randomIndex', at: 0x03005308, bytes: 2, read: 'readUInt16LE' },
  ],
  // The coffin left alone (gTetherActor, struct TetherActor): state (+0x255), position x/z
  // (+0x50/+0x54), heading (+0x260), glowMode (+0x38a), roamFrame (+0x420), turnAfterBlock
  // (+0x422). TetherActor_UpdateWanderingState (state 4) turns it at roamFrame 90 and walks it
  // 3 a frame after that (pilot ancient-tree-coffin-wander).
  'coffin-wander-v1': [
    scene,
    story,
    { name: 'state', chain: [0x02000488, 0x255], bytes: 1, read: 'readUInt8' },
    { name: 'heading', chain: [0x02000488, 0x260], bytes: 1, read: 'readUInt8' },
    ...[['x', 0x50, 'readInt16LE'], ['z', 0x54, 'readInt16LE'], ['glowMode', 0x38a, 'readUInt16LE'],
      ['roamFrame', 0x420, 'readUInt16LE'], ['turnAfterBlock', 0x422, 'readUInt16LE']].map(([name, off, read]) =>
      ({ name, chain: [0x02000488, off], bytes: 2, read })),
  ],
  // A Solar Stand (ResourceStation, task list 8, destroy ResourceStation_Destroy 0804F418):
  // its state (+0x262, 1 while Django uses it) and nearby (+0x264); Django's energy
  // (currentStatB +0x428), statusFlags (+0x20; 0x40 while drawing), tetherMode/tetherPhase
  // (+0x457/+0x458; sequence 8 is the stand) and x/z; the solar bank balance (gGameState
  // +0x77C), which ResourceStation_TransferStoredResource moves into the energy one a frame
  // (pilot solar-stand-withdraw).
  'solar-stand-v1': [
    scene,
    story,
    { name: 'stationState', task: [8, 0x0804f418], offset: 0x262, bytes: 1, read: 'readUInt8' },
    { name: 'stationNearby', task: [8, 0x0804f418], offset: 0x264, bytes: 1, read: 'readUInt8' },
    { name: 'balance', chain: [GAME_STATE, 0x77c], bytes: 4, read: 'readInt32LE' },
    { name: 'energy', chain: [PLAYER0, 0x428], bytes: 2, read: 'readUInt16LE' },
    { name: 'statusFlags', chain: [PLAYER0, 0x20], bytes: 4, read: 'readUInt32LE' },
    { name: 'tetherMode', chain: [PLAYER0, 0x457], bytes: 1, read: 'readUInt8' },
    { name: 'tetherPhase', chain: [PLAYER0, 0x458], bytes: 1, read: 'readUInt8' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // The area-effect manager at night under a full moon (gAreaEffectManager 0x0200010C, struct
  // AreaEffectManager): particle mode (+0x1C, AreaEffect_GetInitialParticleMode: moon phase 4),
  // visible (+0x28, set by AreaEffect_UpdateActionParticles, cleared by AreaEffect_HideSprites),
  // actionFrame (+0x22), resourceFraction (+0x1E), count (+0x26); the first entry's spriteFlags
  // (+0x2C+8, bit 0 hides its sprite) and enabled (+0x2C+0x9A); the clock's hour and moon phase
  // (gSunClock 0x03005430 +4, +0x16); Django's x/z (pilot full-moon-night-patches).
  'moonlit-patch-v1': [
    scene,
    story,
    { name: 'hour', at: 0x03005434, bytes: 1, read: 'readUInt8' },
    { name: 'moonPhase', at: 0x03005446, bytes: 1, read: 'readUInt8' },
    ...[['particleMode', 0x1c, 2], ['resourceFraction', 0x1e, 2], ['actionFrame', 0x22, 2],
      ['count', 0x26, 1], ['visible', 0x28, 1], ['entrySpriteFlags', 0x2c + 8, 4], ['entryEnabled', 0x2c + 0x9a, 1]]
      .map(([name, off, bytes]) => ({ name, chain: [0x0200010c, off], bytes,
        read: bytes === 4 ? 'readUInt32LE' : bytes === 2 ? 'readUInt16LE' : 'readUInt8' })),
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // Enemies burnt in a sunlit patch (SceneActorReaction_ApplyAreaDamage: with the sun level
  // gGameState+0x876 nonzero and the actor inside an enabled area-effect entry,
  // AreaEffect_ScaleGainAtPosition -> AreaEffect_ScaleResourceGain gives defaultHealth * level
  // / 10, written to colliderA.cost (+0x172) and reactionSoundVariant (+0x2E4) and taken from
  // health (+0x9C)). The first two actors of the scene-actor registry
  // (gSceneActorRegistryNode 0x020004AC: node {next, actor}): health, cost, sound variant and
  // x/z (+0x5C/+0x60); Django's x/z; the sun level (pilot lifeless-town-ghosts-in-sunlight).
  'sunlit-actors-v1': [
    scene,
    story,
    { name: 'sunLevel', chain: [GAME_STATE, 0x876], bytes: 2, read: 'readUInt16LE' },
    ...[['a', [4]], ['b', [0, 4]]].flatMap(([who, links]) =>
      [['Health', 0x9c, 'readInt16LE'], ['Cost', 0x172, 'readUInt16LE'],
        ['Variant', 0x2e4, 'readUInt16LE'], ['X', 0x5c, 'readInt16LE'], ['Z', 0x60, 'readInt16LE']]
        .map(([name, off, read]) => ({ name: who + name, chain: [0x020004ac, ...links, off], bytes: 2, read }))),
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // The coffin falling through a floor trap (gTetherActor, struct TetherActor): state (+0x255),
  // stateFrame (+0x256), displayOffsetY (+0x380), position x/z (+0x50/+0x54); Django's x/z
  // (gPlayers[0] +0x30/+0x34); the first floor trap's state (gTileTriggerManager 0x020001b8,
  // tiles[0] at +0x38, struct TileTrigger state +0xbe). FloorTrap_ApplyContactEffects calls
  // TetherActor_BeginDetachedState: state 6 (UpdateDescendingState) with the coffin alone in
  // the trap's box, 7 (UpdateRapidDescendingState) with Django in it too (pilot
  // lifeless-town-coffin-trap-fall, lifeless-town-coffin-trap-fall-together).
  'coffin-trap-fall-v1': [
    scene,
    story,
    { name: 'state', chain: [0x02000488, 0x255], bytes: 1, read: 'readUInt8' },
    ...[['stateFrame', 0x256, 'readUInt16LE'], ['displayOffsetY', 0x380, 'readInt16LE'],
      ['x', 0x50, 'readInt16LE'], ['z', 0x54, 'readInt16LE']].map(([name, off, read]) =>
      ({ name, chain: [0x02000488, off], bytes: 2, read })),
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
    { name: 'trapState', chain: [0x020001b8, 0x38, 0xbe], bytes: 2, read: 'readInt16LE' },
  ],
  // A puddle (gRepeatedEffectManager 0x02000110, struct RepeatedEffectManager; the first entry
  // at +0x1C, struct RepeatedEffect): state (+0xE4), balance (+0xF4), stateFrame (+0xF6) and
  // sprite frame (+0x10); the sun level (gGameState +0x876); Django's x/z. In the dark,
  // RepeatedEffect_TickNeutral counts balance down and at -301 starts TickLowerTransition
  // (frames 3, 4, 5), then TickLowerState; in sunlight TickLowerState counts it up and at 300
  // starts TickLowerRecovery (frames 4, 3, 2) (pilot white-forest-puddle-freeze-thaw).
  'puddle-v1': [
    scene,
    story,
    { name: 'sunLevel', chain: [GAME_STATE, 0x876], bytes: 2, read: 'readUInt16LE' },
    { name: 'state', chain: [0x02000110, 0x1c + 0xe4], bytes: 1, read: 'readUInt8' },
    ...[['balance', 0xf4, 'readInt16LE'], ['stateFrame', 0xf6, 'readUInt16LE'],
      ['spriteFrame', 0x10, 'readUInt16LE']].map(([name, off, read]) =>
      ({ name, chain: [0x02000110, 0x1c + off], bytes: 2, read })),
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // The Ancient Tree Pile Driver's scheduled action (gPileDriver 0x020004A4, struct PileDriver;
  // resourceIndex 1: PileDriver_TickAngleBurst): effectState (+0x4FC), scheduledFrame (+0x134C,
  // counted up to scheduledInterval +0x134E), then scheduledStep (+0x1350, five
  // DirectionBursts) and scheduledAngle (+0x1356, aimed at Django minus 32, then 16 more per
  // burst); Django's x/z (pilot ancient-tree-pile-driver-volley).
  'pile-volley-v1': [
    scene,
    story,
    ...[['pilePhase', 0x4fc], ['scheduledFrame', 0x134c], ['scheduledInterval', 0x134e],
      ['scheduledStep', 0x1350], ['scheduledAngle', 0x1356]].map(([name, off]) =>
      ({ name, chain: [PILE_DRIVER, off], bytes: 2, read: 'readUInt16LE' })),
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // The coffin escaping a stalled Pile Driver (gTetherActor, struct TetherActor): state
  // (+0x255), position x/z (+0x50/+0x54), directedTimer (+0x46a), directedHeading (+0x46c);
  // Django's position x/z (gPlayers[0] +0x30/+0x34) and tetherMode (+0x457); the Pile Driver's
  // effectState (+0x4fc), rig state (+0x12e8) and activeCount (+0x1f). States 16/17
  // (TetherActor_UpdateDirectedState, UpdateReverseDirectedState) move the coffin away from the
  // rig; in 17, Django holding on, TetherActor_LimitPlayerDistance drags him along (pilot
  // ancient-tree-pile-driver-escape).
  'pile-escape-v1': [
    scene,
    story,
    { name: 'state', chain: [0x02000488, 0x255], bytes: 1, read: 'readUInt8' },
    ...[['x', 0x50, 'readInt16LE'], ['z', 0x54, 'readInt16LE'], ['directedTimer', 0x46a, 'readUInt16LE'],
      ['directedHeading', 0x46c, 'readUInt16LE']].map(([name, off, read]) =>
      ({ name, chain: [0x02000488, off], bytes: 2, read })),
    { name: 'playerX', base: PLAYER0, offset: 0x30, bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', base: PLAYER0, offset: 0x34, bytes: 2, read: 'readInt16LE' },
    { name: 'tetherMode', base: PLAYER0, offset: 0x457, bytes: 1, read: 'readUInt8' },
    // chains, not bases: gPileDriver is null until 6211's script creates the rig
    { name: 'pilePhase', chain: [PILE_DRIVER, 0x4fc], bytes: 2, read: 'readUInt16LE' },
    { name: 'rigState', chain: [PILE_DRIVER, 0x12e8], bytes: 2, read: 'readUInt16LE' },
    { name: 'activeGenerators', chain: [PILE_DRIVER, 0x1f], bytes: 1, read: 'readUInt8' },
  ],
  // Vanargand's projectile pool (VanargandProjectilePool_Create: list 9, destroy
  // VanargandProjectilePool_Destroy 081B6FFC): activeMask (+0x18) and, for each of the eight
  // 0x234-byte slots from +0x24, state (+1) and target (+0x54). A sword reflection puts a slot
  // in state 1; on that state's first frame a projectile with no targetSource aims at
  // SceneActors_GetAvailablePosition() (pilot vanargand-reflect).
  'vanargand-projectile-v1': [
    scene,
    story,
    { name: 'activeMask', task: [9, 0x081b6ffc], offset: 0x18, bytes: 1, read: 'readUInt8' },
    ...Array.from({ length: 8 }, (_, i) => [
      { name: `state${i}`, task: [9, 0x081b6ffc], offset: 0x24 + 0x234 * i + 1, bytes: 1, read: 'readUInt8' },
      { name: `target${i}`, task: [9, 0x081b6ffc], offset: 0x24 + 0x234 * i + 0x54, bytes: 4, read: 'readUInt32LE' },
    ]).flat(),
  ],
  // Ratatosk (scene actor slot 4, 0x020000c8): selectedPoint (+0xe4c, his own orb's slot),
  // selectedTarget (+0xe4e, the placement orb's slot, which Ratatosk_GetSelectedTargetIndex
  // returns), transferDelay (+0xe7e), interruptLock (+0xe80) and transferArmed (+0xe82) of
  // Ratatosk_UpdateSunOrbPlayerTransfer (pilot ratatosk-second-orb-transfer).
  'ratatosk-orb-transfer-v1': [
    scene,
    ...[['selectedPoint', 0xe4c], ['selectedTarget', 0xe4e], ['transferDelay', 0xe7e],
      ['interruptLock', 0xe80], ['transferArmed', 0xe82]].map(([name, off]) =>
      ({ name, chain: [0x020000c8, off], bytes: 2, read: 'readInt16LE' })),
  ],
  // Ratatosk as a cutscene actor (cutscene 107 in 5934, pilot ratatosk-trinity-cutscene): the
  // scripted state (actionPhase +0xae, Ratatosk_UpdateScriptedState's index), the reaction it
  // requests (actionAnimation +0xaa, actionState +0xab, actionFinished +0xaf, actionChanged +0xb1),
  // facing, the action timer and counter, the directional animation's first words (+0x32c, written
  // by SceneActors_StartDirectionalAnimation), the sprite scale (+0xe52/+0xe54/+0xe58), the shot
  // target (+0xf10, command 49) and position; then the scene projectile pool
  // (gSceneProjectilePool 020001e8: used mask, the first two slots' age and flags), which the
  // tracking shot and the spread fill (commands 47 and 48).
  'ratatosk-cutscene-v1': [
    scene,
    story,
    entrance,
    // Django: position, tether mode and phase (the cutscene's motion38_to dash, PlayerCue_Motion38To).
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
    { name: 'tetherMode', chain: [PLAYER0, 0x457], bytes: 1, read: 'readUInt8' },
    { name: 'tetherPhase', chain: [PLAYER0, 0x458], bytes: 1, read: 'readUInt8' },
    ...[['phase', 0xae, 1], ['animation', 0xaa, 1], ['actionState', 0xab, 1], ['finished', 0xaf, 1],
      ['changed', 0xb1, 1], ['facing', 0xa8, 1], ['timer', 0xc4, 4], ['counter', 0x17c, 4],
      ['anim0', 0x32c, 4], ['anim1', 0x330, 4], ['scaleX', 0xe52, 2], ['scaleZ', 0xe54, 2],
      ['scaleMode', 0xe58, 2], ['shotX', 0xf10, 2], ['shotZ', 0xf14, 2], ['x', 0x54, 2], ['z', 0x58, 2]]
      .map(([name, off, bytes]) => ({ name, chain: [0x020000c8, off], bytes,
        read: bytes === 4 ? 'readUInt32LE' : bytes === 2 ? 'readInt16LE' : 'readUInt8' })),
    { name: 'shotsUsed', chain: [0x020001e8, 0x18], bytes: 4, read: 'readUInt32LE' },
    ...[0, 1].flatMap(i => [
      { name: `shot${i}Age`, chain: [0x020001e8, 0x20 + 0x1c0 * i], bytes: 4, read: 'readUInt32LE' },
      { name: `shot${i}Flags`, chain: [0x020001e8, 0x24 + 0x1c0 * i], bytes: 4, read: 'readUInt32LE' },
    ]),
  ],
  // Ratatosk's orbit attack (attack phase 5, Ratatosk_UpdatePlayerOrbitAttack) with Django caught
  // (pilot ratatosk-orbit-struggle): Ratatosk's phase (+0xae), sequence (+0x180), health (+0x94),
  // hitTimer (+0xe74), previousAngle (+0xe8a), ended (+0xe8c), waitTimer (+0xede) and orbit center
  // (+0xe64/+0xe68); Django's life, x/z, tether mode and phase (+0x457/+0x458, 0x19 while held,
  // Player_EndState25 begins sequence 0) and facing-change counter (+0x4f4).
  'ratatosk-orbit-struggle-v1': [
    scene,
    story,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
    { name: 'tetherMode', chain: [PLAYER0, 0x457], bytes: 1, read: 'readUInt8' },
    { name: 'tetherPhase', chain: [PLAYER0, 0x458], bytes: 1, read: 'readUInt8' },
    { name: 'facingChanges', chain: [PLAYER0, 0x4f4], bytes: 1, read: 'readUInt8' },
    ...[['phase', 0xae, 1], ['sequence', 0x180, 4], ['health', 0x94, 2], ['hitTimer', 0xe74, 2],
      ['previousAngle', 0xe8a, 2], ['ended', 0xe8c, 2], ['waitTimer', 0xede, 2], ['centerX', 0xe64, 2],
      ['centerZ', 0xe68, 2]]
      .map(([name, off, bytes]) => ({ name, chain: [0x020000c8, off], bytes,
        read: bytes === 4 ? 'readUInt32LE' : bytes === 2 ? 'readInt16LE' : 'readUInt8' })),
  ],
  // Ratatosk's damage reactions under Dark Fang bites (pilot ratatosk-dark-fang-reaction): the
  // behavior mode (+0xac: 1 inactive after a bite, Ratatosk_ApplyDamageReaction), its state index
  // (+0xad) and phase (+0xae: inactive 2 is Ratatosk_UpdateTimedState16), the requested reaction
  // (+0xaa), reaction state (+0xab), finished (+0xaf), action entry (+0xb0), changed (+0xb1),
  // reaction phase and timer (+0xa2, +0xa4), callback frame (+0x90), action timer (+0xc4),
  // health (+0x94) and flags (+0x9c); Django's life, tether mode and phase.
  'ratatosk-reaction-v1': [
    scene,
    story,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'tetherMode', chain: [PLAYER0, 0x457], bytes: 1, read: 'readUInt8' },
    { name: 'tetherPhase', chain: [PLAYER0, 0x458], bytes: 1, read: 'readUInt8' },
    ...[['mode', 0xac, 1], ['index', 0xad, 1], ['phase', 0xae, 1], ['animation', 0xaa, 1],
      ['actionState', 0xab, 1], ['finished', 0xaf, 1], ['enter', 0xb0, 1], ['changed', 0xb1, 1],
      ['reactionPhase', 0xa2, 1], ['reactionTimer', 0xa4, 4], ['callbackFrame', 0x90, 4],
      ['actionTimer', 0xc4, 4], ['health', 0x94, 2], ['flags', 0x9c, 4]]
      .map(([name, off, bytes]) => ({ name, chain: [0x020000c8, off], bytes,
        read: bytes === 4 ? 'readUInt32LE' : bytes === 2 ? 'readInt16LE' : 'readUInt8' })),
  ],
  // The deck Nidhoggr (Nidhoggr_Create: list 8, destroy Nidhoggr_Destroy 0819744C) during the
  // bridge and fly-by (pilot nidhoggr-deck-flyby-parts): mode (+0x7249), state, background mode
  // (+0x724b: 1 while it flies the other way), life (+0x7276) and the two groups' health
  // (+0x728a/+0x728c); for rows 22 and 23 (the two weak points' bodies) the part state
  // (+0x71c2 + i, the gNidhoggrPartStateCallbacks index) and the init and done flags
  // (+0x71dc + i, +0x7210 + i), which the one-shot and part animation handlers set. (The rows'
  // AnimSprite fields made the outcome's tickdump command longer than the harness's 512 bytes.)
  'nidhoggr-deck-parts-v1': [
    scene,
    story,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    ...[['mode', 0x7249, 1], ['state', 0x724a, 1], ['bgMode', 0x724b, 1], ['bossLife', 0x7276, 2],
      ['groupHp0', 0x728a, 2], ['groupHp1', 0x728c, 2]]
      .map(([name, offset, bytes]) => ({ name, task: [8, 0x0819744c], offset, bytes,
        read: bytes === 2 ? 'readInt16LE' : 'readUInt8' })),
    ...[22, 23].flatMap(i => [[`part${i}State`, 0x71c2 + i], [`part${i}Init`, 0x71dc + i], [`part${i}Done`, 0x7210 + i]]
      .map(([name, offset]) => ({ name, task: [8, 0x0819744c], offset, bytes: 1, read: 'readUInt8' }))),
  ],
  // The deck Nidhoggr's weak points hit by the gun with lens 4 (pilot nidhoggr-deck-weak-point-sparks):
  // mode, state, the two groups' health, rows 22/23's part state, the two weak-point colliders'
  // calculated damage and cost flags (colliders +0x66d8, stride 0x54: cost +0x3e, costFlags +0x43;
  // Collision_CalculateDamageResponse sets 4 when the attack's element meets the part's
  // statRewardFlags 16, and only then does a hit call Nidhoggr_EmitSparks), gSparkParticlePool
  // (02000168) and the monster particle random index (03005308) that SparkParticle_Spawn draws from.
  'nidhoggr-deck-sparks-v1': [
    scene,
    story,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    ...[['mode', 0x7249, 1], ['state', 0x724a, 1], ['groupHp0', 0x728a, 2], ['groupHp1', 0x728c, 2],
      ['part22State', 0x71d8, 1], ['part23State', 0x71d9, 1],
      ['cost0', 0x66d8 + 0x3e, 2], ['costFlags0', 0x66d8 + 0x43, 1],
      ['cost1', 0x66d8 + 0x54 + 0x3e, 2], ['costFlags1', 0x66d8 + 0x54 + 0x43, 1]]
      .map(([name, offset, bytes]) => ({ name, task: [8, 0x0819744c], offset, bytes,
        read: bytes === 2 ? 'readInt16LE' : 'readUInt8' })),
    { name: 'sparkPool', at: 0x02000168, bytes: 4, read: 'readUInt32LE' },
    { name: 'randomIndex', at: 0x03005308, bytes: 2, read: 'readUInt16LE' },
  ],
  // Cutscene 85's Nidhoggr (Nidhoggr_CreateCutscene, list 8, destroy Nidhoggr_DestroyCutscene
  // 081975B0) and what its destroy writes when the scene reset kills it: Nidhoggr_DestroyParts
  // unlinks the 26 part rows from the sprite render list (gMainSpriteListHeads[0..1], 030042C8)
  // and the 26 part targets from gMotionTargetRegistry (02000598, first at +0x18); the deck Nidhoggr
  // (destroy Nidhoggr_Destroy 0819744C) that the reset creates next. Plus the collider manager.
  'nidhoggr-cutscene-v1': [
    scene,
    story,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'cutsceneCount', taskCount: [8, 0x081975b0], bytes: 1, read: 'readUInt8' },
    { name: 'cutsceneMode', task: [8, 0x081975b0], offset: 0x7249, bytes: 1, read: 'readUInt8' },
    { name: 'cutsceneState', task: [8, 0x081975b0], offset: 0x724a, bytes: 1, read: 'readUInt8' },
    { name: 'deckMode', task: [8, 0x0819744c], offset: 0x7249, bytes: 1, read: 'readUInt8' },
    { name: 'spriteHead0', at: 0x030042c8, bytes: 4, read: 'readUInt32LE' },
    { name: 'spriteHead1', at: 0x030042cc, bytes: 4, read: 'readUInt32LE' },
    { name: 'linkFirst', chain: [0x02000598, 0x18], bytes: 4, read: 'readUInt32LE' },
    { name: 'colliders', at: 0x03001688, bytes: 4, read: 'readUInt32LE' },
  ],
  // The first live Armor (list 8, destroy Armor_Destroy 0818ADB4; struct SceneCombatActor):
  // behavior (+0xb3c, sArmorBehaviorCallbacks), its phase, the action and action phase, and its
  // three embedded parts (ArmorLaunchGroup +0xb58, stride 0x1e4): each part's update callback
  // (+0x1d0), height (+0x1e) and queued action (+0x11f), which Armor_QueueFallingParts,
  // Armor_InitPartDescent, Armor_UpdatePartDescent and Armor_UpdatePartRebound write.
  'armor-parts-v1': [
    scene,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    ...[['behavior', 0xb3c], ['behaviorPhase', 0xb3d], ['action', 0xb3f], ['actionPhase', 0xb40]]
      .map(([name, offset]) => ({ name, task: [8, 0x0818adb4], offset, bytes: 1, read: 'readUInt8' })),
    ...[0, 1, 2].flatMap(i => [
      { name: `part${i}Update`, task: [8, 0x0818adb4], offset: 0xb58 + 0x1e4 * i + 0x1d0, bytes: 4, read: 'readUInt32LE' },
      { name: `part${i}Y`, task: [8, 0x0818adb4], offset: 0xb58 + 0x1e4 * i + 0x1e, bytes: 2, read: 'readInt16LE' },
      { name: `part${i}Action`, task: [8, 0x0818adb4], offset: 0xb58 + 0x1e4 * i + 0x11f, bytes: 1, read: 'readUInt8' },
    ]),
  ],
  // The first live Armor's palette controller (struct SceneCombatActor +0x650,
  // ArmorPaletteController): its update effect (ActorPalette_FadeWhite after
  // Armor_StartSlowWhiteFade), timer (+0x488), banks (+0x48a/+0x48b) and the first colors of
  // working bank 0 (+0x208), which the fade blends toward white; with the behavior and phase.
  'armor-palette-v1': [
    scene,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    ...[['behavior', 0xb3c, 1], ['behaviorPhase', 0xb3d, 1], ['palUpdate', 0x650, 4], ['palTimer', 0x650 + 0x488, 2],
      ['palBank', 0x650 + 0x48a, 1], ['palOther', 0x650 + 0x48b, 1],
      ['work01', 0x650 + 0x208 + 2, 4], ['work03', 0x650 + 0x208 + 6, 4]]
      .map(([name, offset, bytes]) => ({ name, task: [8, 0x0818adb4], offset, bytes,
        read: bytes === 4 ? 'readUInt32LE' : bytes === 2 ? 'readInt16LE' : 'readUInt8' })),
  ],
  // The sprite-effect pool (gSpriteEffectControllerPool, EWRAM pointer 0x02000178;
  // struct SpriteEffectControllerPool: used mask +0x18, slots +0x1c of 0x7c bytes) that
  // SpriteEffectController_Create fills, as Armor_SpawnScatterEffect does with a random
  // lifetime of 20-83: the pool pointer, the used mask and, for slots 0-7, the word at +0x70
  // (flags, state, index) and the lifetime (+0x74), with the first live Armor's behavior and
  // Django's life.
  'sprite-effect-pool-v1': [
    scene,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'behavior', task: [8, 0x0818adb4], offset: 0xb3c, bytes: 1, read: 'readUInt8' },
    { name: 'pool', at: 0x02000178, bytes: 4, read: 'readUInt32LE' },
    { name: 'used', chain: [0x02000178, 0x18], bytes: 4, read: 'readUInt32LE' },
    ...Array.from({ length: 8 }, (_, i) => [
      { name: `slot${i}`, chain: [0x02000178, 0x1c + 0x7c * i + 0x70], bytes: 4, read: 'readUInt32LE' },
      { name: `life${i}`, chain: [0x02000178, 0x1c + 0x7c * i + 0x74], bytes: 2, read: 'readUInt16LE' },
    ]).flat(),
  ],
  // Hresvelgr's action state (gHresvelgr, EWRAM pointer 0x020005ac; struct HresvelgrTravelActor):
  // health (+0x94), the words at +0xa8 (facings, requested and current animation) and +0xac
  // (action mode, index, phase, finished), the action timer (+0xc4) and callback (+0x100), which
  // the action updates such as ActorAction_WaitThenChangeBehavior write; with Django's life.
  'hresvelgr-action-v1': [
    scene,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'health', chain: [0x020005ac, 0x94], bytes: 2, read: 'readUInt16LE' },
    ...[['animation', 0xa8], ['action', 0xac], ['actionTimer', 0xc4], ['actionCallback', 0x100]]
      .map(([name, offset]) => ({ name, chain: [0x020005ac, offset], bytes: 4, read: 'readUInt32LE' })),
  ],
  // Vanargand's action state (the list-9 task whose destroy callback is SceneComposite_Destroy
  // 081ADD9C, Vanargand_Create; struct VanargandPairAttack): health (+0x94), the action words
  // (+0xac: mode, index, phase, finished; +0xb0: entered, pending) and the action timer (+0xc4),
  // which action updates such as Vanargand_UpdateMode24Transition consume and count; with
  // Django's life.
  'vanargand-action-panel-v1': [
    scene,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'health', task: [9, 0x081add9c], offset: 0x94, bytes: 2, read: 'readUInt16LE' },
    ...[['action', 0xac], ['entered', 0xb0], ['actionTimer', 0xc4]]
      .map(([name, offset]) => ({ name, task: [9, 0x081add9c], offset, bytes: 4, read: 'readUInt32LE' })),
  ],
  'consumable-bag-v1': [
    scene,
    ...Array.from({ length: 8 }, (_, i) => ({ name: `slots${2 * i}${2 * i + 1}`, offset: 0xa0 + 4 * i, bytes: 4,
      read: 'readUInt32LE' })),
  ],
  // What an accepted password writes (Password_ApplyDecoded): GameState values08[0..3]
  // (1, sessionValue, value660, value536) and the first glyphs of the player name (0x780).
  'password-entry-v1': [
    scene,
    { name: 'values08a', offset: 0x08, bytes: 4, read: 'readUInt32LE' },
    { name: 'values08b', offset: 0x0c, bytes: 4, read: 'readUInt32LE' },
    { name: 'name0', offset: 0x780, bytes: 4, read: 'readUInt32LE' },
  ],
  // The three kill statistics Screamer_HandleDefeat increments (GameState 0x87c, 0x538, 0x56a).
  'screamer-defeat-v1': [
    scene,
    { name: 'counter87C', offset: 0x87c, bytes: 2, read: 'readUInt16LE' },
    { name: 'counter538', offset: 0x538, bytes: 2, read: 'readUInt16LE' },
    { name: 'counter56A', offset: 0x56a, bytes: 2, read: 'readUInt16LE' },
  ],
  // screamer-defeat-v1 plus what Screamer_HideAndDisableColliders and
  // EnemyAttackParticle_DestroyPool write. The Screamer (list 8, Screamer_Destroy 0820CCF4): its
  // update callback (+0x1b0), sprite flags (+0x24, bit 0 hidden) and the body and front collider
  // flags (+0xc6, +0x11a; bit 2 disabled). gEnemyParticlePool (EWRAM 0x02000604, zeroed by
  // DestroyPool) and the pool's live-slot mask (+0x18) through it.
  // screamer-defeat-v1 plus what Screamer_HideAndDisableColliders and
  // EnemyAttackParticle_DestroyPool write. The defeated Screamer is not the first live Screamer
  // task (the `task` selector), so the 2nd and 3rd tasks after the head of gTaskLists[8]
  // (0x030052c0) are read by chain: their address, destroy callback (+0xc; Screamer_Destroy is
  // 0820CCF5), update callback (+0x1b0), sprite flags (+0x24, bit 0 hidden) and body and front
  // collider flags (+0xc6, +0x11a; bit 2 disabled). The pool EnemyAttackParticle_CreatePool
  // prepends to list 8 moves the Screamer from node 2 to node 3, hence both depths and the
  // address. gEnemyParticlePool (EWRAM 0x02000604) is zeroed only by DestroyPool.
  'screamer-defeat-v2': [
    scene,
    { name: 'counter87C', offset: 0x87c, bytes: 2, read: 'readUInt16LE' },
    { name: 'counter538', offset: 0x538, bytes: 2, read: 'readUInt16LE' },
    { name: 'counter56A', offset: 0x56a, bytes: 2, read: 'readUInt16LE' },
    ...[2, 3].flatMap(k => [
      ['Task', []], ['Destroy', [0xc]], ['Update', [0x1b0]],
    ].map(([what, last]) => ({ name: `node${k}${what}`, chain: [0x030052c0, ...Array(k).fill(4), ...last], bytes: 4,
      read: 'readUInt32LE' })).concat([
      { name: `node${k}SpriteFlags`, chain: [0x030052c0, ...Array(k).fill(4), 0x24], bytes: 4, read: 'readUInt32LE' },
      { name: `node${k}BodyFlags`, chain: [0x030052c0, ...Array(k).fill(4), 0xc6], bytes: 2, read: 'readUInt16LE' },
      { name: `node${k}FrontFlags`, chain: [0x030052c0, ...Array(k).fill(4), 0x11a], bytes: 2, read: 'readUInt16LE' },
    ])),
    { name: 'particlePool', at: 0x02000604, bytes: 4, read: 'readUInt32LE' },
    { name: 'particleMask', chain: [0x02000604, 0x18], bytes: 4, read: 'readUInt32LE' },
  ],
  // Slot callbacks are original Thumb code words on both engines.
  'coffin-bike-shot-v1': [
    scene,
    { name: 'slot0Callback', base: BIKE_SHOT_POOL, offset: 0x18, bytes: 4, read: 'readUInt32LE' },
    { name: 'slot1Callback', base: BIKE_SHOT_POOL, offset: 0xf0, bytes: 4, read: 'readUInt32LE' },
    { name: 'slot0Lifetime', base: BIKE_SHOT_POOL, offset: 0xe0, bytes: 2, read: 'readUInt16LE' },
  ],
  // The Sidewinder pair (ProjectileEffect pool slots 0 and 1, slot = pool + 0x18 + 0xd8 n),
  // read through the pool pointer so both engines report zeros before the pool exists:
  // angle +0xca and direction +0xd0 that ProjectileEffect_InitDirectionalSprite sets (0x20/-1,
  // 0xe0/+1), and the timer +0xd4, velocity +0xb0/+0xb8 and position z +0xa8 that
  // ProjectileEffect_UpdateRotatingFlight turns along the curve each frame.
  'coffin-bike-sidewinder-v1': [
    scene,
    ...[['slot0', 0x18], ['slot1', 0xf0]].flatMap(([slot, at]) => [
      { name: `${slot}Callback`, chain: [BIKE_SHOT_POOL, at], bytes: 4, read: 'readUInt32LE' },
      { name: `${slot}Angle`, chain: [BIKE_SHOT_POOL, at + 0xca], bytes: 1, read: 'readUInt8' },
      { name: `${slot}Direction`, chain: [BIKE_SHOT_POOL, at + 0xd0], bytes: 4, read: 'readInt32LE' },
      { name: `${slot}VelocityZ`, chain: [BIKE_SHOT_POOL, at + 0xb8], bytes: 4, read: 'readInt32LE' },
      { name: `${slot}PositionZ`, chain: [BIKE_SHOT_POOL, at + 0xa8], bytes: 4, read: 'readInt32LE' },
    ]),
    { name: 'slot0Lifetime', chain: [BIKE_SHOT_POOL, 0x18 + 0xc8], bytes: 2, read: 'readUInt16LE' },
    { name: 'slot0Timer', chain: [BIKE_SHOT_POOL, 0x18 + 0xd4], bytes: 4, read: 'readUInt32LE' },
    { name: 'slot0VelocityX', chain: [BIKE_SHOT_POOL, 0x18 + 0xb0], bytes: 4, read: 'readInt32LE' },
  ],
  'coffin-bike-mine-v1': [
    scene,
    { name: 'slot0Callback', base: BIKE_MINE_POOL, offset: 0x18, bytes: 4, read: 'readUInt32LE' },
    { name: 'slot0Lifetime', base: BIKE_MINE_POOL, offset: 0xe0, bytes: 2, read: 'readUInt16LE' },
  ],
  'coffin-bike-spread-v1': [
    scene,
    { name: 'slot0Callback', base: BIKE_SPREAD_POOL, offset: 0x18, bytes: 4, read: 'readUInt32LE' },
    { name: 'slot0Lifetime', base: BIKE_SPREAD_POOL, offset: 0xe4, bytes: 2, read: 'readUInt16LE' },
  ],
  // The Mine pool (ParticleBurstManager: six BurstEntry at +0x18, stride 0xd8, frame +0x528), read
  // through the pool pointer so both engines report zeros before the pool exists. Entry 0: update
  // +0, collider callback +0x40, sprite flags +0x60, fall velocity +0xb4, y offset +0xc0, duration
  // +0xc8, active/entered +0xca/+0xcb, key +0xcc, blink timer/state +0xce/+0xcf, blink value
  // +0xd0. The scene debris pool (gDebrisPool 020004c4, SceneDebris stride 0x20 at +0x18:
  // active +0x19, timer +0x14) receives the scatter burst. The rider's ActorStats sit at
  // 0200af1c in this save's ride: value +0x58 and ability.remaining +0x314+0x16.
  'coffin-bike-mine-v2': [
    scene,
    ...[['entry0Update', 0x18, 4], ['entry0ColliderCallback', 0x58, 4], ['entry0Flags', 0x78, 4],
      ['entry0FallVelocity', 0xcc, -4], ['entry0YOffset', 0xd8, -4], ['entry0Duration', 0xe0, 2],
      ['entry0Active', 0xe2, 1], ['entry0Entered', 0xe3, 1], ['entry0Id', 0xe4, 2],
      ['entry0Timer', 0xe6, 1], ['entry0State', 0xe7, 1], ['entry0Blink', 0xe8, 4],
      ['entry1Update', 0xf0, 4], ['entry1Id', 0x1bc, 2], ['entry2Flags', 0x228, 4], ['frame', 0x528, 4],
    ].map(([name, at, size]) => ({ name, chain: [BIKE_MINE_POOL, at], bytes: Math.abs(size),
      read: size < 0 ? 'readInt32LE' : { 1: 'readUInt8', 2: 'readUInt16LE', 4: 'readUInt32LE' }[size] })),
    ...[['debris0Active', 0x31, 1], ['debris2Active', 0x71, 1], ['debris3Active', 0x91, 1], ['debris0Timer', 0x2c, 4]]
      .map(([name, at, size]) => ({ name, chain: [DEBRIS_POOL, at], bytes: size,
        read: size === 1 ? 'readUInt8' : 'readUInt32LE' })),
    { name: 'riderValue', at: 0x0200af74, bytes: 2, read: 'readInt16LE' },
    { name: 'abilityRemaining', at: 0x0200b244, bytes: 2, read: 'readUInt16LE' },
  ],
  // The Spread pair pool (FollowingSpriteManager: entries at +0x18, stride 0xdc, frame +0x1d0),
  // read through the pool pointer so both engines report zeros before the pool exists. Entry 0:
  // update +0, collider callback +0x40, sprite flags +0x60, position x +0xa4, duration +0xcc,
  // active/entered +0xce/+0xcf, key +0xd0; through its anchor (+0xa0, the rider's
  // ActorStats.position) the anchor x and ActorStats.value (position + 0x48).
  'coffin-bike-spread-v2': [
    scene,
    { name: 'entry0Update', chain: [BIKE_SPREAD_POOL, 0x18], bytes: 4, read: 'readUInt32LE' },
    { name: 'entry0Flags', chain: [BIKE_SPREAD_POOL, 0x78], bytes: 4, read: 'readUInt32LE' },
    { name: 'entry0Active', chain: [BIKE_SPREAD_POOL, 0xe6], bytes: 1, read: 'readUInt8' },
    { name: 'entry0Entered', chain: [BIKE_SPREAD_POOL, 0xe7], bytes: 1, read: 'readUInt8' },
    { name: 'entry0Duration', chain: [BIKE_SPREAD_POOL, 0xe4], bytes: 2, read: 'readUInt16LE' },
    { name: 'entry0Id', chain: [BIKE_SPREAD_POOL, 0xe8], bytes: 2, read: 'readUInt16LE' },
    { name: 'entry0ColliderCallback', chain: [BIKE_SPREAD_POOL, 0x58], bytes: 4, read: 'readUInt32LE' },
    { name: 'entry0PositionX', chain: [BIKE_SPREAD_POOL, 0xbc], bytes: 4, read: 'readInt32LE' },
    { name: 'entry0AnchorX', chain: [BIKE_SPREAD_POOL, 0xb8, 0], bytes: 4, read: 'readInt32LE' },
    { name: 'riderValue', chain: [BIKE_SPREAD_POOL, 0xb8, 0x48], bytes: 2, read: 'readInt16LE' },
    { name: 'entry1Flags', chain: [BIKE_SPREAD_POOL, 0x154], bytes: 4, read: 'readUInt32LE' },
    { name: 'frame', chain: [BIKE_SPREAD_POOL, 0x1d0], bytes: 4, read: 'readUInt32LE' },
  ],
  // A charged B shot and same-key Mines on the Coffin Bike. The charge marker (gCompactSpritePool,
  // PositionLinkedSprite entry 0 at +0x18: sprite flags +0x1c, bit 0 hidden), which
  // ChargeMarker_TickHold shows after 60 frames of B (ActorMarker_ShowSlot) and hides when B is
  // released and the shot fires (ActorMarker_HideSlot); the shot pool's slot 0 callback; the
  // rider's value (shots and Mines spend it); the Mine pool's frame counter (+0x528) and its
  // first four entries (+0x18 + 0xd8 n: active +0xca, key +0xcc, the pool frame low byte << 8 |
  // the rider's direction). Two Mines dropped 256 frames apart share a key, and
  // SceneProcParticles_TestCapacity counts them as one group (CallbackPool_MarkNextOfKind).
  'coffin-bike-charge-mine-v1': [
    scene,
    { name: 'riderValue', at: 0x0200af74, bytes: 2, read: 'readInt16LE' },
    { name: 'marker0Flags', chain: [BIKE_MARKER_POOL, 0x18 + 0x1c], bytes: 4, read: 'readUInt32LE' },
    { name: 'shot0Callback', chain: [BIKE_SHOT_POOL, 0x18], bytes: 4, read: 'readUInt32LE' },
    { name: 'mineFrame', chain: [BIKE_MINE_POOL, 0x528], bytes: 4, read: 'readUInt32LE' },
    ...[0, 1, 2, 3].flatMap(n => [
      { name: `mine${n}Active`, chain: [BIKE_MINE_POOL, 0x18 + 0xd8 * n + 0xca], bytes: 1, read: 'readUInt8' },
      { name: `mine${n}Key`, chain: [BIKE_MINE_POOL, 0x18 + 0xd8 * n + 0xcc], bytes: 2, read: 'readUInt16LE' },
    ]),
  ],
  // The first scene actor (SceneActorManager 0x02000480 +0x1c): its command state +4, animation
  // nextState +5, done +7, enterCommand +8, enter +9 and flags +0xe (StoryCharacter_StartAnimStep
  // sets 0x1000; MessageActor_WaitForState5D clears enterCommand and requests state 0x5d).
  'scene-character-command-v1': [
    scene,
    ...[['state', 4], ['nextState', 5], ['done', 7], ['enterCommand', 8], ['enter', 9]].map(([name, off]) =>
      ({ name, chain: [0x02000480, 0x1c, off], bytes: 1, read: 'readUInt8' })),
    { name: 'flags', chain: [0x02000480, 0x1c, 0xe], bytes: 2, read: 'readUInt16LE' },
  ],
  // DepartureActor: contactActive 0x18a, contactTimer 0x1ae, slowdownTimer 0x5c2, all set by
  // ScreenPhase_DampenMotion when a bike shot reaches the head.
  'vanargand-head-hit-v1': [
    scene,
    { name: 'contactActive', base: SCENE_ACTOR_SLOT7, offset: 0x18a, bytes: 1, read: 'readUInt8' },
    { name: 'contactTimer', base: SCENE_ACTOR_SLOT7, offset: 0x1ae, bytes: 2, read: 'readUInt16LE' },
    { name: 'slowdownTimer', base: SCENE_ACTOR_SLOT7, offset: 0x5c2, bytes: 2, read: 'readInt16LE' },
  ],
  // Fairy Tail: the head contact fields above, the shot pair in ProjectileEffect pool slots 0 and 1
  // (through the pool pointer: callback +0, collider callback +0x40, x velocity +0xb0, speed +0xc4,
  // lifetime +0xc8, active +0xcf, direction +0xd0, timer +0xd4; slot = pool + 0x18 + 0xd8 n) and
  // the projectile motes (gParticleManager 020001dc, NativeParticle entries at +0x720, stride
  // 0x1c: x +0, state +0x12, index +0x13, timer +0x14, active +0x18).
  'coffin-bike-fairy-tail-v1': [
    scene,
    { name: 'contactActive', base: SCENE_ACTOR_SLOT7, offset: 0x18a, bytes: 1, read: 'readUInt8' },
    { name: 'contactTimer', base: SCENE_ACTOR_SLOT7, offset: 0x1ae, bytes: 2, read: 'readUInt16LE' },
    { name: 'slowdownTimer', base: SCENE_ACTOR_SLOT7, offset: 0x5c2, bytes: 2, read: 'readInt16LE' },
    ...[['slot0', 0x18], ['slot1', 0xf0]].flatMap(([slot, at]) => [
      { name: `${slot}Callback`, chain: [BIKE_SHOT_POOL, at], bytes: 4, read: 'readUInt32LE' },
      { name: `${slot}ColliderCallback`, chain: [BIKE_SHOT_POOL, at + 0x40], bytes: 4, read: 'readUInt32LE' },
      { name: `${slot}VelocityX`, chain: [BIKE_SHOT_POOL, at + 0xb0], bytes: 4, read: 'readInt32LE' },
      { name: `${slot}Speed`, chain: [BIKE_SHOT_POOL, at + 0xc4], bytes: 4, read: 'readInt32LE' },
      { name: `${slot}Lifetime`, chain: [BIKE_SHOT_POOL, at + 0xc8], bytes: 2, read: 'readUInt16LE' },
      { name: `${slot}Active`, chain: [BIKE_SHOT_POOL, at + 0xcf], bytes: 1, read: 'readUInt8' },
      { name: `${slot}Direction`, chain: [BIKE_SHOT_POOL, at + 0xd0], bytes: 4, read: 'readInt32LE' },
      { name: `${slot}Timer`, chain: [BIKE_SHOT_POOL, at + 0xd4], bytes: 4, read: 'readUInt32LE' },
    ]),
    { name: 'mote0X', chain: [PARTICLE_MANAGER, 0x720], bytes: 2, read: 'readInt16LE' },
    { name: 'mote0State', chain: [PARTICLE_MANAGER, 0x732], bytes: 1, read: 'readUInt8' },
    { name: 'mote0Index', chain: [PARTICLE_MANAGER, 0x733], bytes: 1, read: 'readInt8' },
    { name: 'mote0Timer', chain: [PARTICLE_MANAGER, 0x734], bytes: 2, read: 'readUInt16LE' },
    { name: 'mote0Active', chain: [PARTICLE_MANAGER, 0x738], bytes: 4, read: 'readUInt32LE' },
    { name: 'mote7Active', chain: [PARTICLE_MANAGER, 0x720 + 7 * 0x1c + 0x18], bytes: 4, read: 'readUInt32LE' },
  ],
  // ProjectileEffect pool slots 0 and 1 (slot = pool + 0x18 + 0xd8 n): callback +0, active
  // +0xcf, and what the type's sprite init loads: the graphics header word +0x44, its palette
  // bank +0x4a, the sprite's first word +0x60 and the script handle `data` +0x9c.
  'projectile-effect-sprite-v1': [
    scene,
    ...[['slot0', 0x18], ['slot1', 0xf0]].flatMap(([slot, at]) => [
      { name: `${slot}Callback`, chain: [BIKE_SHOT_POOL, at], bytes: 4, read: 'readUInt32LE' },
      { name: `${slot}Active`, chain: [BIKE_SHOT_POOL, at + 0xcf], bytes: 1, read: 'readUInt8' },
      { name: `${slot}Graphics`, chain: [BIKE_SHOT_POOL, at + 0x44], bytes: 4, read: 'readUInt32LE' },
      { name: `${slot}PaletteIndex`, chain: [BIKE_SHOT_POOL, at + 0x4a], bytes: 2, read: 'readUInt16LE' },
      { name: `${slot}Sprite`, chain: [BIKE_SHOT_POOL, at + 0x60], bytes: 4, read: 'readUInt32LE' },
      { name: `${slot}Data`, chain: [BIKE_SHOT_POOL, at + 0x9c], bytes: 4, read: 'readUInt32LE' },
    ]),
  ],
  // Staged-on-both recipes (tools/portcov/stage_recipe.py): each synthesized block stores
  // what its command returned, or what a follow-up query of the changed state returned,
  // in one of eight words at the top of the script locals (r700[0x3e0 + 4n]:t9), which no
  // shipped procedure in the recipes' scenes writes. The stage-omitted control leaves them 0.
  'staged-results-v1': [
    scene,
    ...Array.from({ length: 8 }, (_, n) => (
      { name: `result${n}`, base: SCRIPT_LOCALS, offset: 0x3e0 + 4 * n, bytes: 4, read: 'readInt32LE' })),
  ],
  // The field HUD's map-marker switch (gFieldHud->hideSpecialMarkers, 0x4928) that
  // MapScreen_SuppressSpecialMarkers sets and SceneHud_InitFromScript clears; result0-3 as above.
  'staged-map-markers-v1': [
    scene,
    { name: 'hideSpecialMarkers', base: HUD_STATE, offset: 0x4928, bytes: 4, read: 'readUInt32LE' },
    ...Array.from({ length: 4 }, (_, n) => (
      { name: `result${n}`, base: SCRIPT_LOCALS, offset: 0x3e0 + 4 * n, bytes: 4, read: 'readInt32LE' })),
  ],
  // Script cues on player 0 (src/player/cutscene/player_script_cues.c): the facing a cue's
  // -d sets, the completion flag ScriptActor_EnableCompletionScript sets, the -e parameter a
  // cue forwards, and the two script status words; result0-1 hold staged query results.
  // The scripted Otenko controller (gScriptedActorController, src/ui/title/tutorial_otenko.c)
  // that TutorialOtenko_* script commands create and drive: mode | phase << 4 (the bitfields
  // at 0xF58 bits 16-31), the previous mode, facing, resource and the curve target.
  'staged-otenko-v1': [
    scene,
    { name: 'modePhase', base: SCRIPTED_ACTOR_CONTROLLER, offset: 0xf5a, bytes: 2, read: 'readUInt16LE' },
    { name: 'oldMode', base: SCRIPTED_ACTOR_CONTROLLER, offset: 0xf5c, bytes: 2, read: 'readUInt16LE' },
    { name: 'facing', base: SCRIPTED_ACTOR_CONTROLLER, offset: 0xf68, bytes: 1, read: 'readUInt8' },
    { name: 'resource', base: SCRIPTED_ACTOR_CONTROLLER, offset: 0xf8a, bytes: 2, read: 'readUInt16LE' },
    { name: 'targetX', base: SCRIPTED_ACTOR_CONTROLLER, offset: 0xed0, bytes: 2, read: 'readInt16LE' },
    { name: 'result0', base: SCRIPT_LOCALS, offset: 0x3e0, bytes: 4, read: 'readInt32LE' },
  ],
  // Field HUD script commands (gFieldHud): the saved page Hud_SaveMode keeps, the
  // secondary-input byte, the current page and the script panel index.
  'staged-hud-v1': [
    scene,
    { name: 'previousPage', base: HUD_STATE, offset: 0xa5f, bytes: 1, read: 'readInt8' },
    { name: 'secondaryInput', base: HUD_STATE, offset: 0x13f1, bytes: 1, read: 'readUInt8' },
    { name: 'page', base: HUD_STATE, offset: 0x1414, bytes: 1, read: 'readUInt8' },
    { name: 'panelIndex', base: HUD_STATE, offset: 0x4864, bytes: 1, read: 'readUInt8' },
    { name: 'result0', base: SCRIPT_LOCALS, offset: 0x3e0, bytes: 4, read: 'readInt32LE' },
  ],
  // Scene and story only, for a staged command that leaves the room (a soft reset).
  'staged-scene-v1': [scene, story, entrance],
  // The debug script selector (src/script/script_selector.c, gTaskLists[4], no destroy
  // callback): selected index, value and procedure; result0-2 (staged block results: the
  // script-local flags its procedures clear, read back by a later block).
  'staged-selector-v1': [
    scene,
    { name: 'selectorIndex', task: [4, 0], offset: 0x24, bytes: 4, read: 'readInt32LE' },
    { name: 'selectorValue', task: [4, 0], offset: 0x1c, bytes: 4, read: 'readUInt32LE' },
    { name: 'selectorScript', task: [4, 0], offset: 0x20, bytes: 4, read: 'readUInt32LE' },
    ...Array.from({ length: 3 }, (_, n) => (
      { name: `result${n}`, base: SCRIPT_LOCALS, offset: 0x3e0 + 4 * n, bytes: 4, read: 'readInt32LE' })),
  ],
  // The field message window (gMessageWindow) that MessageWindow_* script setters change.
  'staged-message-window-v1': [
    scene,
    { name: 'x', base: MESSAGE_WINDOW, offset: 0x17c, bytes: 1, read: 'readUInt8' },
    { name: 'y', base: MESSAGE_WINDOW, offset: 0x17d, bytes: 1, read: 'readUInt8' },
    { name: 'width', base: MESSAGE_WINDOW, offset: 0x17e, bytes: 1, read: 'readUInt8' },
    { name: 'height', base: MESSAGE_WINDOW, offset: 0x17f, bytes: 1, read: 'readUInt8' },
    { name: 'pageAdvanceDelay', base: MESSAGE_WINDOW, offset: 0x18c, bytes: 4, read: 'readUInt32LE' },
    { name: 'palette', base: MESSAGE_WINDOW, offset: 0x194, bytes: 2, read: 'readUInt16LE' },
    ...Array.from({ length: 4 }, (_, n) => (
      { name: `result${n}`, base: SCRIPT_LOCALS, offset: 0x3e0 + 4 * n, bytes: 4, read: 'readInt32LE' })),
  ],
  // IWRAM state of the sound, palette, solar and camera script commands: the songs in music
  // slots 10 and 12 (gMusicSlotSongs 03005470), their m4a players (gMPlayTable entries 10 and
  // 12: status and fade counters; track 0's volX), gGrayscaleControl, gSolarControlFlag, and
  // gActiveCamera's target, position mode and timer, bounds mode and x position.
  'staged-sound-camera-v1': [
    scene,
    { name: 'song10', at: 0x03005470 + 20, bytes: 2, read: 'readUInt16LE' },
    { name: 'song12', at: 0x03005470 + 24, bytes: 2, read: 'readUInt16LE' },
    ...[['10', 0x03006860], ['12', 0x03006960]].flatMap(([n, info]) => [
      { name: `status${n}`, at: info + 4, bytes: 4, read: 'readUInt32LE' },
      { name: `fadeOI${n}`, at: info + 0x24, bytes: 2, read: 'readUInt16LE' },
      { name: `fadeOC${n}`, at: info + 0x26, bytes: 2, read: 'readUInt16LE' },
      { name: `fadeOV${n}`, at: info + 0x28, bytes: 2, read: 'readUInt16LE' },
    ]),
    { name: 'volX10', at: 0x03002610 + 0x13, bytes: 1, read: 'readUInt8' },
    { name: 'grayscale', at: 0x030051e4, bytes: 4, read: 'readInt32LE' },
    { name: 'solarControl', at: 0x030054b4, bytes: 2, read: 'readUInt16LE' },
    { name: 'cameraTarget', chain: [0x03005420, 0x7c], bytes: 2, read: 'readUInt16LE' },
    { name: 'cameraMode', chain: [0x03005420, 0x68], bytes: 2, read: 'readUInt16LE' },
    { name: 'cameraTimer', chain: [0x03005420, 0x6a], bytes: 2, read: 'readUInt16LE' },
    { name: 'cameraBounds', chain: [0x03005420, 0x8c], bytes: 2, read: 'readUInt16LE' },
    { name: 'cameraX', chain: [0x03005420, 0x6c], bytes: 2, read: 'readInt16LE' },
  ],
  'staged-player-cue-v1': [
    scene,
    { name: 'facing', base: PLAYER0, offset: 0x3a4, bytes: 1, read: 'readUInt8' },
    { name: 'kindTwoState', base: PLAYER0, offset: 0x59e, bytes: 1, read: 'readUInt8' },
    { name: 'cueParameter', base: PLAYER0, offset: 0x5a4, bytes: 4, read: 'readUInt32LE' },
    { name: 'scriptStatus0', base: PLAYER0, offset: 0x530, bytes: 2, read: 'readUInt16LE' },
    { name: 'scriptStatus1', base: PLAYER0, offset: 0x532, bytes: 2, read: 'readUInt16LE' },
    { name: 'result0', base: SCRIPT_LOCALS, offset: 0x3e0, bytes: 4, read: 'readInt32LE' },
    { name: 'result1', base: SCRIPT_LOCALS, offset: 0x3e4, bytes: 4, read: 'readInt32LE' },
  ],
  // Live task counts of staged objects, found by destroy callback in their task lists, and
  // the interaction and saved-position markers' state frame (0 after each state change).
  'staged-tasks-v1': [
    scene,
    ...[['batFlock', 11, 0x080110e8], ['interactionMarker', 9, 0x08053ac4], ['savedPositionMarker', 9, 0x0805400c],
      ['shipWheel', 11, 0x081c49dc], ['plasmaCannon', 8, 0x0820f824], ['damageController', 8, 0x0800c954],
      ['sword', 8, 0x080f6718], ['paletteFade', 11, 0x081c0604], ['roamingA', 8, 0x08063c88],
      ['roamingB', 8, 0x08064314]].map(([name, list, destroy]) => (
      { name, taskCount: [list, destroy], bytes: 1, read: 'readUInt8' })),
    { name: 'interactionHeight', task: [9, 0x08053ac4], offset: 0x104, bytes: 2, read: 'readUInt16LE' },
    { name: 'savedPositionHeight', task: [9, 0x0805400c], offset: 0xb8, bytes: 2, read: 'readUInt16LE' },
  ],
  // A second set of staged objects (stage_specs.py 'effect-object-destroys').
  'staged-tasks-b-v1': [
    scene,
    ...[['numericOverlay', 9, 0x0800f6ec], ['clockEvents', 8, 0x08019470], ['paletteFrames', 12, 0x0801958c],
      ['effectQueue', 8, 0x08199314], ['messageSprite', 8, 0x081c52fc], ['ooze', 8, 0x0820608c],
      ['poisonHand', 8, 0x0820e718], ['scrollingBackground9', 9, 0x08002658], ['scrollingBackground11', 11, 0x08002658],
      ['shadowRegistry', 9, 0x08013ca8]].map(([name, list, destroy]) => (
      { name, taskCount: [list, destroy], bytes: 1, read: 'readUInt8' })),
  ],
  // The actor pool (gActorPoolManager 020000D8, src/scene/actor/actor_pool/actor_pool.c) and
  // its newest pooled actor (manager->head +0x28), e.g. a controller from Actor_CreateControllerFromScript
  // (2D87): the manager's tick count, and the head actor's health, max health, state and action.
  'staged-actor-pool-v1': [
    scene,
    { name: 'poolTicks', chain: [0x020000d8, 0x2c], bytes: 4, read: 'readUInt32LE' },
    { name: 'health', chain: [0x020000d8, 0x28, 0x4c], bytes: 4, read: 'readInt32LE' },
    { name: 'maxHealth', chain: [0x020000d8, 0x28, 0x148], bytes: 4, read: 'readInt32LE' },
    { name: 'state', chain: [0x020000d8, 0x28, 0x128], bytes: 2, read: 'readUInt16LE' },
    { name: 'action', chain: [0x020000d8, 0x28, 0x12a], bytes: 2, read: 'readUInt16LE' },
    { name: 'x', chain: [0x020000d8, 0x28, 0x0c], bytes: 2, read: 'readInt16LE' },
    { name: 'z', chain: [0x020000d8, 0x28, 0x10], bytes: 2, read: 'readInt16LE' },
    { name: 'result0', base: SCRIPT_LOCALS, offset: 0x3e0, bytes: 4, read: 'readInt32LE' },
  ],
  // The first three scene actor registry nodes (the harness follows at most four offsets) (gSceneActorRegistryNode 020004AC, a list of
  // {next, actor}; src/scene/actor/registry/): each RoomActor's body id, category, health,
  // control kind, behavior and status flags, and position x/z. Staged room monsters
  // (stage_specs.py 'registry-*'), which the projection's room list does not read.
  'staged-room-actors-v1': [
    scene,
    ...[0, 1, 2].flatMap(n => {
      const node = [0x020004ac, ...Array(n).fill(0), 4];
      return [['id', 0x50, 2, 'readUInt16LE'], ['category', 0x98, 1, 'readUInt8'], ['health', 0x9c, 2, 'readInt16LE'],
        ['control', 0x2b5, 1, 'readUInt8'], ['behavior', 0x2cc, 4, 'readUInt32LE'], ['status', 0x2d0, 4, 'readUInt32LE'],
        ['x', 0x5c, 2, 'readInt16LE'], ['z', 0x60, 2, 'readInt16LE']].map(([name, off, bytes, read]) => (
        { name: `a${n}${name[0].toUpperCase()}${name.slice(1)}`, chain: [...node, off], bytes, read }));
    }),
    // The room's route count (gTerrainMap 030052F4 ->routes, a PathResource; scene/terrain/path).
    { name: 'routeCount', chain: [0x030052f4, 0x10, 0], bytes: 2, read: 'readUInt16LE' },
    ...[0, 1, 2, 3].map(n => ({ name: `result${n}`, base: SCRIPT_LOCALS, offset: 0x3e0 + 4 * n, bytes: 4, read: 'readInt32LE' })),
  ],
  // Script-created panels of the callproc recipes (time-result-panel, link-connection-record-panel,
  // link-text-sequence, pirate-island-scheduled-effect-*), found by destroy callback:
  // TimeResult (list 11, TimeResult_Destroy; stateCallback +0x36c, timer +0x370), LinkRecordPanel
  // (list 11, LinkRecordPanel_Destroy; update +0x13e8, timer +0x140e), OptionMenu (list 11,
  // OptionMenu_OnDestroy; selection +0x18, timer +0x1c) and SceneEffectSchedule (list 10,
  // SceneEffectSchedule_Destroy; occupiedMask +0x198).
  // The link panels with a real session (procedure 6339 creates gLinkSession, 020004B4, from its
  // script options; no peer answers): the record panel (list 11, LinkRecordPanel_Destroy), the
  // lobby's record menu (LinkLobbyPanel_OnTaskDestroy; update at +0x14d8), the save menu's score
  // panel (SaveMenu_Destroy; update at +0xfe4) and the session fields the panels write: state
  // (+0x1c), readyPhase (+0x21, LinkSession_SetCancelRequest), menuEvent (+0x23,
  // LinkSession_SetMenuRequest), menuChoice (+0x24, LinkSession_SetSelectionResponse) and
  // acknowledgeActive (+0x29, LinkSession_RequestHandshakeStart). notes/port-differences-6.
  'link-panels-v1': [
    scene,
    { name: 'recordPanel', taskCount: [11, 0x0810d36c], bytes: 1, read: 'readUInt8' },
    { name: 'recordPanelUpdate', task: [11, 0x0810d36c], offset: 0x13e8, bytes: 4, read: 'readUInt32LE' },
    { name: 'lobby', taskCount: [11, 0x0810f63c], bytes: 1, read: 'readUInt8' },
    { name: 'lobbyUpdate', task: [11, 0x0810f63c], offset: 0x14d8, bytes: 4, read: 'readUInt32LE' },
    { name: 'saveMenu', taskCount: [11, 0x0811086c], bytes: 1, read: 'readUInt8' },
    { name: 'saveMenuUpdate', task: [11, 0x0811086c], offset: 0xfe4, bytes: 4, read: 'readUInt32LE' },
    { name: 'sessionState', chain: [0x020004b4, 0x1c], bytes: 1, read: 'readUInt8' },
    { name: 'readyPhase', chain: [0x020004b4, 0x21], bytes: 1, read: 'readUInt8' },
    { name: 'menuEvent', chain: [0x020004b4, 0x23], bytes: 1, read: 'readUInt8' },
    { name: 'menuChoice', chain: [0x020004b4, 0x24], bytes: 1, read: 'readUInt8' },
    { name: 'acknowledgeActive', chain: [0x020004b4, 0x29], bytes: 1, read: 'readUInt8' },
  ],
  'staged-panels-v1': [
    scene,
    { name: 'timeResult', taskCount: [11, 0x081c61f4], bytes: 1, read: 'readUInt8' },
    { name: 'timeResultState', task: [11, 0x081c61f4], offset: 0x36c, bytes: 4, read: 'readUInt32LE' },
    { name: 'timeResultTimer', task: [11, 0x081c61f4], offset: 0x370, bytes: 4, read: 'readInt32LE' },
    { name: 'recordPanel', taskCount: [11, 0x0810d36c], bytes: 1, read: 'readUInt8' },
    { name: 'recordPanelUpdate', task: [11, 0x0810d36c], offset: 0x13e8, bytes: 4, read: 'readUInt32LE' },
    { name: 'recordPanelTimer', task: [11, 0x0810d36c], offset: 0x140e, bytes: 2, read: 'readUInt16LE' },
    { name: 'optionMenu', taskCount: [11, 0x081d7508], bytes: 1, read: 'readUInt8' },
    { name: 'optionMenuTimer', task: [11, 0x081d7508], offset: 0x1c, bytes: 4, read: 'readInt32LE' },
    { name: 'effectSchedule', taskCount: [10, 0x0806f54c], bytes: 1, read: 'readUInt8' },
    { name: 'effectScheduleMask', task: [10, 0x0806f54c], offset: 0x198, bytes: 4, read: 'readUInt32LE' },
    // The scheduled effects' sprite pool (list 10, AnimatedBodyPool_Destroy), which outlives the schedule.
    { name: 'effectPool', taskCount: [10, 0x0812286c], bytes: 1, read: 'readUInt8' },
  ],
  // Menus driven by input in the callproc recipes forging-book-navigation and
  // password-menu-navigation: the Forging Book (list 8, ForgingBook_OnTaskDestroy; category,
  // column, row and selected entry at +0xb60..+0xb68) and the password menu (list 11,
  // PasswordMenu_Destroy; selection +0x34c).
  'staged-menus-v1': [
    scene,
    { name: 'forgingBook', taskCount: [8, 0x08212d64], bytes: 1, read: 'readUInt8' },
    { name: 'forgingCategory', task: [8, 0x08212d64], offset: 0xb60, bytes: 2, read: 'readInt16LE' },
    { name: 'forgingColumn', task: [8, 0x08212d64], offset: 0xb64, bytes: 2, read: 'readInt16LE' },
    { name: 'forgingRow', task: [8, 0x08212d64], offset: 0xb66, bytes: 2, read: 'readInt16LE' },
    { name: 'forgingEntry', task: [8, 0x08212d64], offset: 0xb68, bytes: 2, read: 'readInt16LE' },
    { name: 'passwordMenu', taskCount: [11, 0x081e00e8], bytes: 1, read: 'readUInt8' },
    { name: 'passwordSelection', task: [11, 0x081e00e8], offset: 0x34c, bytes: 4, read: 'readInt32LE' },
  ],
  // The sound-test menu opened by procedure 1452 (sound-test-previous-play): the task (list 11,
  // SoundTest_Destroy), its category cursor, first-category track and the last track played.
  'staged-sound-test-v1': [
    scene,
    { name: 'soundTest', taskCount: [11, 0x081e2300], bytes: 1, read: 'readUInt8' },
    ...[['soundState', 0x5c0], ['soundCategory', 0x5d0], ['firstIndex', 0x5e0], ['lastFirstIndex', 0x5ec]].map(
      ([name, offset]) => ({ name, task: [11, 0x081e2300], offset, bytes: 4, read: 'readInt32LE' })),
  ],
  // Script menus and panels staged with their shipped (or, for the unshipped A67B and 2C8A,
  // synthesized) settings, then a scene restart (stage_specs.py 'menu-destroys'): live task
  // counts by destroy callback (TextSequence registers TextSequence_ReturnZero).
  'staged-menu-destroys-v1': [
    scene,
    ...[['timeResult', 11, 0x081c61f4], ['optionMenu', 11, 0x081d7508], ['resultScreen', 11, 0x081ec1f8],
      ['textSequence', 8, 0x081d72fc], ['darkGenerator', 8, 0x081c22bc], ['passwordDisplay', 11, 0x081e0560],
      ['scriptPrompt', 11, 0x081e0b28]].map(([name, list, destroy]) => (
      { name, taskCount: [list, destroy], bytes: 1, read: 'readUInt8' })),
  ],
  // The revive path (stage_specs.py 'revive'): gPlayers[0] current and maximum life (+0x424,
  // +0x426) and the Health Restore effect task (list 11, HealthRestoreEffect_OnDestroy) that
  // PlayerContact_ApplyTerrainDamage creates when life reaches 0 with item 0x26 held.
  'staged-revive-v1': [
    scene,
    { name: 'life', base: PLAYER0, offset: 0x424, bytes: 2, read: 'readUInt16LE' },
    { name: 'lifeMax', base: PLAYER0, offset: 0x426, bytes: 2, read: 'readUInt16LE' },
    { name: 'healthRestore', taskCount: [11, 0x08234ef4], bytes: 1, read: 'readUInt8' },
  ],
  // Scene NPCs driven by kind-5 scene messages (Packet_QueueFromScript DDD0 selects their
  // states): the last one Otenko_CreateFromScript (BB34) made (gSceneNpc 02000274; struct
  // OtenkoActor, include/npc/otenko/otenko_actor.h) and the newest actor of the scene actor
  // manager (gSceneActorListManager 02000480 ->head +0x1c; Actor_LinkToManager), e.g. a Kuro
  // (D774). For each: the message name (receiver id +0x168), variant, command state (+4; Otenko
  // table 086124D4, Kuro 086125F0), animation state (+6; Otenko table 08612568, Kuro
  // 0861265C), done flag and the animation callback (+0x2cc).
  'staged-scene-npc-v1': [
    scene,
    ...[['npc', [0x02000274]], ['head', [0x02000480, 0x1c]]].flatMap(([prefix, base]) => [
      ['name', 0x168, 2, 'readUInt16LE'], ['variant', 1, 1, 'readUInt8'], ['state', 4, 1, 'readUInt8'],
      ['animState', 6, 1, 'readUInt8'], ['done', 7, 1, 'readUInt8'], ['callback', 0x2cc, 4, 'readUInt32LE'],
    ].map(([name, off, bytes, read]) => (
      { name: `${prefix}${name[0].toUpperCase()}${name.slice(1)}`, chain: [...base, off], bytes, read }))),
    ...[0, 1].map(n => ({ name: `result${n}`, base: SCRIPT_LOCALS, offset: 0x3e0 + 4 * n, bytes: 4, read: 'readInt32LE' })),
  ],
  // A route-following scene character: the scene actor manager's newest actor (head, +0x1c) with
  // its command state (+4), animation state (+6), done flag, animation callback (+0x2cc), body
  // position x/z (+0x5c, +0x60) and phase cooldown (+0x236); the manager's clock (hour +0x22,
  // minute +0x23) and weather (+0x24), which the route states read.
  'staged-route-npc-v1': [
    scene,
    ...[
      ['headName', 0x168, 2, 'readUInt16LE'], ['headState', 4, 1, 'readUInt8'], ['headAnimState', 6, 1, 'readUInt8'],
      ['headDone', 7, 1, 'readUInt8'], ['headCallback', 0x2cc, 4, 'readUInt32LE'], ['headX', 0x68, 2, 'readInt16LE'],
      ['headZ', 0x6c, 2, 'readInt16LE'], ['headCooldown', 0x236, 2, 'readUInt16LE'], ['headTicks', 0x14, 4, 'readUInt32LE'],
    ].map(([name, off, bytes, read]) => ({ name, chain: [0x02000480, 0x1c, off], bytes, read })),
    ...[['managerMinuteChanged', 0x20], ['managerPreviousMinute', 0x21], ['managerHour', 0x22], ['managerMinute', 0x23], ['managerWeather', 0x24]].map(([name, off]) => (
      { name, chain: [0x02000480, off], bytes: 1, read: 'readUInt8' })),
  ],
  // Script combat tasks fought with the sword (stage_specs.py 'defeat-*'): the defeat counters
  // their RecordDefeat/HandleDefeat functions raise when the player's hit killed them (gGameState
  // +0x87C and +0x538; +0x574 and +0x576 by body kind), and each task live by destroy callback
  // (list 8) with its health where the struct names one (staged_outcomes.json task watches).
  'staged-combat-defeats-v1': [
    scene,
    ...[['kills', 0x87c], ['kills538', 0x538], ['kills574', 0x574], ['kills576', 0x576]].map(([name, offset]) => (
      { name, offset, bytes: 2, read: 'readUInt16LE' })),
    ...[['plasmaCannon', 0x0820f824, 0x126], ['dragonPuppy', 0x0820b7d4, 0x126], ['garmrStatue', 0x08208bd8, 0x132],
      ['muspellHead', 0x08202120, 0x17c], ['poisonHand', 0x0820e718, 0x136], ['vulcanCannon', 0x082079f4, null],
      ['statue', 0x08204224, null]].flatMap(([name, destroy, health]) => [
      { name, taskCount: [8, destroy], bytes: 1, read: 'readUInt8' },
      ...(health === null ? [] : [{ name: `${name}Health`, task: [8, destroy], offset: health, bytes: 2, read: 'readInt16LE' }]),
    ]),
  ],
  // More combat objects fought with the sword (stage_specs.py 'fight-*'): the defeat counters
  // (gGameState +0x87C, +0x538), the Screamer (84CF, list 8, Screamer_Destroy; update callback
  // +0x1b0, scream phase +0x1d6), the Ooze (DA0E, list 8, Ooze_Destroy; x/z +0x3c/+0x40) and
  // the loot deposit pool (F1F9, list 10, LootDepositCallbackPool_DestroyEntries; active member
  // mask +0x62c).
  'staged-field-combat-v1': [
    scene,
    ...[['kills', 0x87c], ['kills538', 0x538]].map(([name, offset]) => ({ name, offset, bytes: 2, read: 'readUInt16LE' })),
    { name: 'screamer', taskCount: [8, 0x0820ccf4], bytes: 1, read: 'readUInt8' },
    { name: 'screamerUpdate', task: [8, 0x0820ccf4], offset: 0x1b0, bytes: 4, read: 'readUInt32LE' },
    { name: 'screamerPhase', task: [8, 0x0820ccf4], offset: 0x1d6, bytes: 2, read: 'readInt16LE' },
    { name: 'ooze', taskCount: [8, 0x0820608c], bytes: 1, read: 'readUInt8' },
    { name: 'oozeX', task: [8, 0x0820608c], offset: 0x3c, bytes: 2, read: 'readInt16LE' },
    { name: 'oozeZ', task: [8, 0x0820608c], offset: 0x40, bytes: 2, read: 'readInt16LE' },
    { name: 'lootPool', taskCount: [10, 0x08104de8], bytes: 1, read: 'readUInt8' },
    { name: 'lootMask', task: [10, 0x08104de8], offset: 0x62c, bytes: 4, read: 'readUInt32LE' },
  ],
  // The bat flock (E534, list 11, BatFlock destroy 080110E8; struct GroupObjects): active flag
  // (+0x18), command timer (+0x1c), palette fade (+0xca5), chased body id (+0xca6), origin x/z
  // (+0xccc/+0xcd0), and its first bat (pieces +0x24): state (+0x25) and x/z (+0x34/+0x38).
  'staged-bat-flock-v1': [
    scene,
    { name: 'flock', taskCount: [11, 0x080110e8], bytes: 1, read: 'readUInt8' },
    ...[['flockActive', 0x18, 4, 'readUInt32LE'], ['flockTimer', 0x1c, 4, 'readUInt32LE'],
      ['flockPalette', 0xca5, 1, 'readInt8'], ['flockActorId', 0xca6, 2, 'readUInt16LE'],
      ['originX', 0xccc, 2, 'readInt16LE'], ['originZ', 0xcd0, 2, 'readInt16LE'],
      ['batState', 0x25, 1, 'readUInt8'], ['batX', 0x34, 2, 'readInt16LE'], ['batZ', 0x38, 2, 'readInt16LE']].map(
      ([name, offset, bytes, read]) => ({ name, task: [11, 0x080110e8], offset, bytes, read })),
  ],
  // The pop-in sprite (F3E4, list 8, PopInSprite_OnTaskDestroy; struct ContactImpactEffect):
  // sprite flags (+0x34, bit 0 hidden), scale (+0x3c), update callback (+0xf4) and its timer (+0xf8).
  'staged-pop-in-sprite-v1': [
    scene,
    { name: 'popIn', taskCount: [8, 0x081c3fa4], bytes: 1, read: 'readUInt8' },
    ...[['popInFlags', 0x34, 4, 'readUInt32LE'], ['popInScale', 0x3c, 1, 'readUInt8'],
      ['popInUpdate', 0xf4, 4, 'readUInt32LE'], ['popInTimer', 0xf8, 4, 'readInt32LE']].map(
      ([name, offset, bytes, read]) => ({ name, task: [8, 0x081c3fa4], offset, bytes, read })),
  ],
  // The scene stimulus table (gSceneStimulusState 030025FC, struct SceneStimulusState): the first
  // stimulus slot's x and id (+0x18, +0x20; id -1 is free) and the exclusion box ids 0, 13, 14
  // and 15 (+0x98 + 4n; FindExclusionRegionSlot hands out the last free slot first).
  'staged-scene-stimulus-v1': [
    scene,
    { name: 'stimulusX', chain: [0x030025fc, 0x18], bytes: 2, read: 'readInt16LE' },
    { name: 'stimulusId', chain: [0x030025fc, 0x20], bytes: 2, read: 'readInt16LE' },
    ...[0, 13, 14, 15].map(n => ({ name: `exclusion${n}`, chain: [0x030025fc, 0x98 + 4 * n], bytes: 4, read: 'readInt32LE' })),
  ],
  // The name entry screen (2687, list 11, NameEntry_Destroy): selected key (+0x34c), name
  // length (+0x350) and state (+0x364).
  'staged-name-entry-v1': [
    scene,
    { name: 'nameEntry', taskCount: [11, 0x081de078], bytes: 1, read: 'readUInt8' },
    ...[['selection', 0x34c, 4, 'readInt32LE'], ['position', 0x350, 4, 'readInt32LE'], ['state', 0x364, 2, 'readInt16LE']].map(
      ([name, offset, bytes, read]) => ({ name, task: [11, 0x081de078], offset, bytes, read })),
  ],
  // The wireless peer panel (9284, list 11, destroy 08037B6C): menu state (+0x19) and the
  // state's frame timer (+0x20), which its state handlers count and test (the cancel state asks
  // Wireless_IsSessionActive once the timer passes 15).
  'staged-peer-panel-v1': [
    scene,
    { name: 'peerPanel', taskCount: [11, 0x08037b6c], bytes: 1, read: 'readUInt8' },
    { name: 'peerState', task: [11, 0x08037b6c], offset: 0x19, bytes: 1, read: 'readUInt8' },
    { name: 'peerTimer', task: [11, 0x08037b6c], offset: 0x20, bytes: 4, read: 'readUInt32LE' },
  ],
  // The numeric overlay (95F8, list 9, NumericOverlay_Destroy): its update draws the sun
  // clock's hours and minutes into BG0's map (gBgRecords[0] 03004C30: width +0x18, map +0x2c)
  // at row 15, which its creator leaves alone (it clears rows 0-14): the label tile at column 4
  // and the hour and minute tens digits at columns 16 and 22 (map + x + 2 * width * y).
  'staged-numeric-overlay-v1': [
    scene,
    { name: 'overlay', taskCount: [9, 0x0800f6ec], bytes: 1, read: 'readUInt8' },
    { name: 'bgWidth', at: 0x03004c48, bytes: 2, read: 'readInt16LE' },
    { name: 'bgMap', at: 0x03004c5c, bytes: 4, read: 'readUInt32LE' },
    // Width 16 in the quiet room (bank 0063): row 15 starts 480 entries in.
    ...[['labelTile', 4], ['hourTile', 16], ['minuteTile', 22]].map(([name, x]) => (
      { name, chain: [0x03004c5c, 2 * (x + 480)], bytes: 2, read: 'readUInt16LE' })),
  ],
  // Cell gates and the Redshroom (pilot lifeless-town-redshroom-cell-gates): the first twelve
  // consumable bag slots (gGameState +0xA0, s16 each, read as six words) and funds (+0x7B0);
  // gPlayerPassageState (0x02000534) and gPlayerInteractionMode
  // (0x02000500), the globals PassageBarrier_IsSpecialMode reads, copied every frame from
  // gPlayers[0]'s `active` timer (+0x538) and sceneMode (+0x534; 5 while the Redshroom lasts);
  // Django's life (+0x424) and x/y/z; the cell gates (list 8, PassageBarrier_Destroy): how many
  // are live, and the first one's cell (+0x1E) and registered flag (+0x1D: its floor is there;
  // PassageBarrier_UpdatePassageBarrier clears it under Django when PassageBarrier_TestPassage
  // fails, and he falls).
  'cell-gates-v1': [
    scene,
    story,
    ...[['bag0', 0xa0], ['bag4', 0xa4], ['bag8', 0xa8], ['bag12', 0xac], ['bag16', 0xb0], ['bag20', 0xb4]]
      .map(([name, offset]) => ({ name, chain: [GAME_STATE, offset], bytes: 4, read: 'readUInt32LE' })),
    { name: 'funds', chain: [GAME_STATE, 0x7b0], bytes: 2, read: 'readInt16LE' },
    { name: 'passageState', at: 0x02000534, bytes: 2, read: 'readUInt16LE' },
    { name: 'interactionMode', at: 0x02000500, bytes: 2, read: 'readUInt16LE' },
    { name: 'sceneMode', chain: [PLAYER0, 0x534], bytes: 2, read: 'readUInt16LE' },
    { name: 'active', chain: [PLAYER0, 0x538], bytes: 2, read: 'readUInt16LE' },
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerY', chain: [PLAYER0, 0x32], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
    { name: 'gates', taskCount: [8, 0x080506b8], bytes: 1, read: 'readUInt8' },
    { name: 'gateCell', task: [8, 0x080506b8], offset: 0x1e, bytes: 2, read: 'readUInt16LE' },
    { name: 'gateRegistered', task: [8, 0x080506b8], offset: 0x1d, bytes: 1, read: 'readUInt8' },
  ],
  // The vision spot's dark vignette (gOrbitBackground 0x0200048C, struct OrbitBackground): id
  // (+0x1C, nonzero while it exists), enabled (+0x1F: OrbitBackground_Enable sets it,
  // OrbitBackground_Disable clears it; OrbitBackground_UpdateVisibility shows BG1 only while it
  // is set) and specialMode (+0x37); the sun level (gGameState +0x876) that the skylight trap
  // of procedure 1170 compares with 1; Django's x/z (pilot lifeless-town-skylight-orbit).
  'orbit-background-v1': [
    scene,
    story,
    { name: 'sunLevel', chain: [GAME_STATE, 0x876], bytes: 2, read: 'readUInt16LE' },
    { name: 'orbitId', chain: [0x0200048c, 0x1c], bytes: 2, read: 'readUInt16LE' },
    { name: 'enabled', chain: [0x0200048c, 0x1f], bytes: 1, read: 'readUInt8' },
    { name: 'specialMode', chain: [0x0200048c, 0x37], bytes: 1, read: 'readUInt8' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // The scene's warp circle (gWarpCircle 0x02000118, struct WarpCircle): its update callback
  // (+0x384), lift (+0x368: LowerLift and Disappear lower it by 2), segment height (+0x1C0:
  // ExtendSegments raises it to 7, RetractToIdle lowers it to 0), state frame circleFrame (+0x382),
  // sprite flags/render mode/y (+0x50, +0x57, +0x6E) and shadow flags (+0xA0), and the
  // enabled/life bytes and y of falling particles 0 and 7 (+0x1C8 + 52n: +0x28, +0x29, +0x1A;
  // EmitFallingParticles starts one every four frames); the elevator floor (gGameVariables
  // +0x17B) and Django's x/z (pilot dark-castle-trinity-lift).
  'warp-circle-v1': [
    scene,
    story,
    { name: 'floor', chain: [GAME_VARIABLES, 0x17b], bytes: 1, read: 'readUInt8' },
    { name: 'circleUpdate', chain: [0x02000118, 0x384], bytes: 4, read: 'readUInt32LE' },
    { name: 'lift', chain: [0x02000118, 0x368], bytes: 1, read: 'readUInt8' },
    { name: 'height', chain: [0x02000118, 0x1c0], bytes: 2, read: 'readUInt16LE' },
    { name: 'circleFrame', chain: [0x02000118, 0x382], bytes: 2, read: 'readUInt16LE' },
    { name: 'spriteFlags', chain: [0x02000118, 0x50], bytes: 4, read: 'readUInt32LE' },
    { name: 'renderMode', chain: [0x02000118, 0x57], bytes: 1, read: 'readUInt8' },
    { name: 'spriteY', chain: [0x02000118, 0x6e], bytes: 2, read: 'readInt16LE' },
    { name: 'shadowFlags', chain: [0x02000118, 0xa0], bytes: 4, read: 'readUInt32LE' },
    ...[0, 7].flatMap(n => [
      { name: `particle${n}Enabled`, chain: [0x02000118, 0x1c8 + 52 * n + 0x28], bytes: 1, read: 'readUInt8' },
      { name: `particle${n}Life`, chain: [0x02000118, 0x1c8 + 52 * n + 0x29], bytes: 1, read: 'readUInt8' },
      { name: `particle${n}Y`, chain: [0x02000118, 0x1c8 + 52 * n + 0x1a], bytes: 2, read: 'readInt16LE' },
    ]),
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // The live warp circles (list 9, destroy WarpCircle_Destroy 080531BC: WarpCircle_Disappear
  // kills its circle when it has shrunk away) and gWarpCircle (0x02000118: the last circle
  // built, cleared by WarpCircle_Destroy): its update callback (+0x384), lift (+0x368), state
  // frame (+0x382) and sprite flags (+0x50); Django's x/y/z (pilot
  // dark-castle-circle-return).
  'warp-circle-return-v1': [
    scene,
    story,
    { name: 'circles', taskCount: [9, 0x080531bc], bytes: 1, read: 'readUInt8' },
    { name: 'circleUpdate', chain: [0x02000118, 0x384], bytes: 4, read: 'readUInt32LE' },
    { name: 'lift', chain: [0x02000118, 0x368], bytes: 1, read: 'readUInt8' },
    { name: 'circleFrame', chain: [0x02000118, 0x382], bytes: 2, read: 'readUInt16LE' },
    { name: 'spriteFlags', chain: [0x02000118, 0x50], bytes: 4, read: 'readUInt32LE' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerY', chain: [PLAYER0, 0x32], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // The live warp circles (list 9, destroy WarpCircle_Destroy 080531BC) and the first of them
  // (a new circle goes to the head of the list): its update callback (+0x384), segment height
  // (+0x1c0), state frame (+0x382) and sprite y (+0x6e); gWarpCircle's update; Django's x/y/z
  // (pilot dark-castle-paradise-circle: 5952's circle runs RequestRetraction's RetractToIdle).
  'warp-circle-paradise-v1': [
    scene,
    story,
    { name: 'circles', taskCount: [9, 0x080531bc], bytes: 1, read: 'readUInt8' },
    { name: 'firstUpdate', task: [9, 0x080531bc], offset: 0x384, bytes: 4, read: 'readUInt32LE' },
    { name: 'firstHeight', task: [9, 0x080531bc], offset: 0x1c0, bytes: 2, read: 'readUInt16LE' },
    { name: 'firstFrame', task: [9, 0x080531bc], offset: 0x382, bytes: 2, read: 'readUInt16LE' },
    { name: 'firstSpriteY', task: [9, 0x080531bc], offset: 0x6e, bytes: 2, read: 'readInt16LE' },
    { name: 'circleUpdate', chain: [0x02000118, 0x384], bytes: 4, read: 'readUInt32LE' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerY', chain: [PLAYER0, 0x32], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
  ],
  // Pirate Island from bank 0042 to the Sword (pilot pirate-green-key-sword): 4729's staged block
  // puzzle (r708[0x14b], [0x14c], [0x14d] stages, [0x6b] bit 7 solved), the green key door
  // (r708[0x62] bit 15), the Sword beaten (r708[0x14a] bit 4), and the Sword (DB8D, list 8,
  // Sword_DestroyTask 080F6718): health, update, attackUpdate, tick count, and each of its four
  // components (+0x4bc, stride 0x194): update (+0x164) and component 0's wave, thrust and lunge
  // states (+0x174, +0x178, +0x17c).
  'pirate-green-key-sword-v1': [
    scene,
    story,
    entrance,
    { name: 'blockStage1', base: GAME_VARIABLES, offset: 0x14b, bytes: 1, read: 'readUInt8' },
    { name: 'blockStage2', base: GAME_VARIABLES, offset: 0x14c, bytes: 1, read: 'readUInt8' },
    { name: 'blockStage3', base: GAME_VARIABLES, offset: 0x14d, bytes: 1, read: 'readUInt8' },
    { name: 'puzzleFlags', base: GAME_VARIABLES, offset: 0x6b, bytes: 1, read: 'readUInt8' },
    { name: 'keyDoors', base: GAME_VARIABLES, offset: 0x62, bytes: 4, read: 'readUInt32LE' },
    { name: 'bossFlags', base: GAME_VARIABLES, offset: 0x14a, bytes: 1, read: 'readUInt8' },
    { name: 'sword', taskCount: [8, 0x080f6718], bytes: 1, read: 'readUInt8' },
    { name: 'swordHealth', task: [8, 0x080f6718], offset: 0x7e, bytes: 2, read: 'readInt16LE' },
    { name: 'swordUpdate', task: [8, 0x080f6718], offset: 0xcc8, bytes: 4, read: 'readUInt32LE' },
    { name: 'swordAttackUpdate', task: [8, 0x080f6718], offset: 0xce8, bytes: 4, read: 'readUInt32LE' },
    { name: 'swordTicks', task: [8, 0x080f6718], offset: 0xd80, bytes: 4, read: 'readUInt32LE' },
    ...[0, 1, 2, 3].map(i => ({ name: `part${i}Update`, task: [8, 0x080f6718], offset: 0x4bc + i * 0x194 + 0x164, bytes: 4, read: 'readUInt32LE' })),
    { name: 'part0Wave', task: [8, 0x080f6718], offset: 0x4bc + 0x174, bytes: 4, read: 'readUInt32LE' },
    { name: 'part0Thrust', task: [8, 0x080f6718], offset: 0x4bc + 0x178, bytes: 4, read: 'readUInt32LE' },
    { name: 'part0Lunge', task: [8, 0x080f6718], offset: 0x4bc + 0x17c, bytes: 4, read: 'readUInt32LE' },
  ],
  // 4695's GUARD (category 6) and ARMED (category 7) Skeletons (recipe pilot-pirate-skeletons):
  // the first three scene-actor registry nodes (gSceneActorRegistryNode 020004AC, {next, actor}),
  // each RoomActor's category (+0x98), health (+0x9c), control kind (+0x2b5) and control
  // callback (target, +0x21c), state/phase/behavior (+0x2a8..+0x2aa), the Skeleton's action
  // flags (+0x6dc: 0x20 swing contact, 0x40 originally ARMED); Django's life; and
  // the homing burst's projectile pool (gMovingSpritePool 0200016C, a TimedSpritePool:
  // allocated mask +0x38, sprite 0's age +0x3c+0x98 and state +0x3c+0x9a). 22 chain fields: the
  // harness dumps at most 32 regions.
  'pirate-skeletons-v1': [
    scene,
    story,
    entrance,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    ...[0, 1, 2].flatMap(n => {
      const node = [0x020004ac, ...Array(n).fill(0), 4];
      return [['category', 0x98, 1, 'readUInt8'], ['health', 0x9c, 2, 'readInt16LE'], ['control', 0x2b5, 1, 'readUInt8'],
        ['target', 0x21c, 4, 'readUInt32LE'], ['state', 0x2a8, 4, 'readUInt32LE'], ['actionFlags', 0x6dc, 4, 'readUInt32LE'],
      ].map(([name, off, bytes, read]) => (
        { name: `a${n}${name[0].toUpperCase()}${name.slice(1)}`, chain: [...node, off], bytes, read }));
    }),
    { name: 'shotsAllocated', chain: [0x0200016c, 0x38], bytes: 4, read: 'readUInt32LE' },
    { name: 'shot0Age', chain: [0x0200016c, 0x3c + 0x98], bytes: 2, read: 'readUInt16LE' },
    { name: 'shot0State', chain: [0x0200016c, 0x3c + 0x9a], bytes: 1, read: 'readUInt8' },
  ],
  // The Sword of 4649 (recipe pilot-pirate-sword-exit; list 8, Sword_DestroyTask, a SwordTask that
  // is also the PhaseObject of src/monsters/ivy): live task count (0 once the scene change has run
  // the destroy callback), health, the main update (+0xcc8), the phase transition (+0xcd8:
  // ColorPulse_BeginNearApproach, Ivy_UpdatePositionTransition, ...), attack update (+0xce8),
  // phase action (+0xcf0), action completions (+0xd53), turn frames (+0x4b4), the hilt's
  // position (+0xb84), tick count (+0xd80), the four blades' updates (+0x4bc + i*0x194 + 0x164);
  // Django's life and the Sword-beaten flag r708[0x14a].
  'pirate-sword-exit-v1': [
    scene,
    entrance,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'bossFlags', base: GAME_VARIABLES, offset: 0x14a, bytes: 1, read: 'readUInt8' },
    { name: 'sword', taskCount: [8, 0x080f6718], bytes: 1, read: 'readUInt8' },
    ...[['swordHealth', 0x7e, 2, 'readInt16LE'], ['swordUpdate', 0xcc8, 4, 'readUInt32LE'], ['transition', 0xcd8, 4, 'readUInt32LE'],
      ['attackUpdate', 0xce8, 4, 'readUInt32LE'], ['phaseUpdate', 0xcf0, 4, 'readUInt32LE'], ['actionCompletions', 0xd53, 1, 'readInt8'],
      ['turnFrames', 0x4b4, 2, 'readUInt16LE'], ['hiltX', 0xb84, 2, 'readInt16LE'], ['hiltY', 0xb86, 2, 'readInt16LE'],
      ['hiltZ', 0xb88, 2, 'readInt16LE'], ['swordTicks', 0xd80, 4, 'readUInt32LE'],
      ...[0, 1, 2, 3].map(i => [`part${i}Update`, 0x4bc + i * 0x194 + 0x164, 4, 'readUInt32LE'])]
      .map(([name, offset, bytes, read]) => ({ name, task: [8, 0x080f6718], offset, bytes, read })),
  ],
  // The Sword (DB8D) of the callproc recipe pirate-island-sword (list 8, Sword_DestroyTask):
  // health +0x7e and its update and attack-update callbacks (+0xcc8, +0xce8).
  'staged-sword-v1': [
    scene,
    { name: 'sword', taskCount: [8, 0x080f6718], bytes: 1, read: 'readUInt8' },
    { name: 'swordHealth', task: [8, 0x080f6718], offset: 0x7e, bytes: 2, read: 'readInt16LE' },
    { name: 'swordUpdate', task: [8, 0x080f6718], offset: 0xcc8, bytes: 4, read: 'readUInt32LE' },
    { name: 'swordAttackUpdate', task: [8, 0x080f6718], offset: 0xce8, bytes: 4, read: 'readUInt32LE' },
  ],
  // The Ivy grab of 3377 (recipe pilot-ancient-tree-ivy-grab; src/monsters/ivy/ivy.c): Django's
  // life, position, mode, the struggle counter Ivy_UpdateHold compares (+0x4f4) and his base
  // animation (+0x3a0: the held pose plus Ivy_GetAnimationStatus's frame); the first
  // three registry actors (the room's Ivies): health, control kind (+0x2b5), state word (+0x2a8),
  // control frame counter (+0x2ac), capture flags (struct Ivy +0x62c) and the counter value the
  // hold started from (+0x63c).
  'ancient-tree-ivy-grab-v1': [
    scene,
    story,
    entrance,
    { name: 'life', chain: [PLAYER0, 0x424], bytes: 2, read: 'readUInt16LE' },
    { name: 'playerX', chain: [PLAYER0, 0x30], bytes: 2, read: 'readInt16LE' },
    { name: 'playerZ', chain: [PLAYER0, 0x34], bytes: 2, read: 'readInt16LE' },
    { name: 'playerMode', chain: [PLAYER0, 0x418], bytes: 1, read: 'readUInt8' },
    { name: 'struggle', chain: [PLAYER0, 0x4f4], bytes: 1, read: 'readUInt8' },
    { name: 'animation', chain: [PLAYER0, 0x3a0], bytes: 2, read: 'readUInt16LE' },
    ...[0, 1, 2].flatMap(n => {
      const node = [0x020004ac, ...Array(n).fill(0), 4];
      return [['health', 0x9c, 2, 'readInt16LE'], ['control', 0x2b5, 1, 'readUInt8'], ['state', 0x2a8, 4, 'readUInt32LE'],
        ['counter', 0x2ac, 4, 'readUInt32LE'], ['capture', 0x62c, 1, 'readUInt8'], ['startTick', 0x63c, 1, 'readUInt8'],
      ].map(([name, off, bytes, read]) => (
        { name: `a${n}${name[0].toUpperCase()}${name.slice(1)}`, chain: [...node, off], bytes, read }));
    }),
  ],
};

