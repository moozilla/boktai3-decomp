// Read-only outcome checks for the Lane 9 movies. Run the normal ledger
// replay as well to check the full play projection and original-body entries.
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { setFlagsFromString } from 'node:v8';
import { openSession } from '../../port/agent/session.mjs';
import { holdTicks, runRom } from '../autopilot/lib/rom.mjs';

setFlagsFromString('--wasm-enforce-bounds-checks');

const input = 0x08219b24;
const game = 0x02000710;
const controller = 0x02000484;
const linkSession = 0x020004b4;
const scene = [game, 4, 0x5a4];
const menuFields = [
  scene,
  [game, 2, 0x870], // timeDisplaySelection
  [0x020005dc, 4], // gScreenTextSavedValue
  [controller, 4],
  [controller, 2, 0x38], // operation
  [0x03006a9a, 2], // gRfuSIO32Id.lastId
];
const rtcFields = [[0x03005430, 4], [0x03005434, 4], [0x03005460, 4], [0x03005464, 2], [0x03005466, 1]];
const bikeFields = [scene, [0x020005dc, 4], [linkSession, 4], [linkSession, 1, 0x1c],
  [linkSession, 2, 0x1a], [0x020001d0, 4]];
const bikeWaiting = { sceneId: 6339, selection: 0, session: true, participants: 0, record: false };
const messageFields = [[0x020000dc, 4, 0x1a4], [0x020000dc, 2, 0x180]]; // MessageWindow table and index
const weekdayFields = [scene, [0x02000700, 2, 0x28c], [0x03005438, 1], ...messageFields];
const moonFields = [scene, [0x02000708, 1, 0x171], [0x0300543e, 1], [0x03005446, 1], ...messageFields];
const calibrationFields = [[0x030053f8, 4, 4], [0x03006a48, 4], ...messageFields];
const regionMenu = 0x030052d8; // gTaskLists[11].head
const linkMenuFields = [scene, [game, 2, 0x870], [game, 2, 0x86e], [regionMenu, 4],
  [regionMenu, 4, 0x24], [regionMenu, 4, 0x108], [regionMenu, 4, 0x148],
  [regionMenu, 4, 0x144], [regionMenu, 4, 0x20c], [controller, 4]];
const freshLinkFields = [...linkMenuFields, [0x030053f8, 4, 0x10], [0x030053f8, 1, 8]];
// Read each pair of equipment slots as one word to fit the harness's 32 regions.
const equipmentWords = (offset, count) => Array.from({ length: count }, (_, i) => [game, 4, offset + 4 * i]);
const gunEquipmentFields = [scene, [game, 2, 0x54], ...equipmentWords(0x4c0, 6),
  ...equipmentWords(0x828, 4), ...equipmentWords(0x78, 4), ...equipmentWords(0x90, 4)];
const firstBootFields = [scene, [0x030053f8, 4, 4], [0x030053f8, 4, 0x18],
  [0x03005430, 4], [0x03005434, 2], [regionMenu, 4], [regionMenu, 4, 0x1c],
  [regionMenu, 1, 0x26], [regionMenu, 4, 0x6d8], [regionMenu, 4, 0x6fc], ...messageFields];
const emptySlotFields = [scene, [game, 2, 0x86e], [regionMenu, 4, 0x4dc], [regionMenu, 4, 0x4cc],
  [regionMenu, 4, 0x4e4], [0x02000708, 2, 0x3c]];
const calendarFields = [[0x03005430, 4], [0x03005434, 2], [0x03005462, 1],
  [regionMenu, 4, 0x6d8], [regionMenu, 4, 0x6f4], [regionMenu, 4, 0x1c], [regionMenu, 1, 0x26]];
const calendarTransition = { cursor: 2, beforeDay: 28, beforeBcd: 0x28, time: 12, regionPage: 2, regionChoice: 6 };
const exposureFields = [scene, [game, 4, 0x504], [game, 2, 0x502], [game, 2, 0x874], [game, 2, 0x876],
  [game, 4, 0x4f0], [game, 4, 0x4f4], [game, 4, 0x4f8], [game, 4, 0x4fc],
  [0x03005430, 4], [0x03005434, 4]];
const saveReloadFields = [scene, [0x030053f8, 1, 8], [game, 2, 0x86e], [0x02000708, 2, 0x3c],
  [game, 4, 0x614], [0x02000580, 4]]; // Slot, save flag, story, play time and player
const clearSaveFields = [scene, [game, 2, 0x59e], [0x030053f8, 1, 8], [0x02000708, 2, 0x3c],
  [regionMenu, 4, 8], [regionMenu, 4, 0x24]]; // Clear count, slot, story, task callback and save result
const regionFields = [[0x030053f8, 4, 0x18], [0x0300543a, 2], [0x0300543c, 2],
  [0x03005448, 4], [0x0300544c, 4], [0x03005450, 4], [regionMenu, 4, 0x1c], [regionMenu, 1, 0x26], [regionMenu, 4]];
const regionNavigation = { startPage: 2, startSelection: 6, nextPage: 3, nextSelection: 9, exited: true };
const fixedFebruaryRtc = { date: 0x20080228, time: 0x3b3b17, rtcDate: 0x04280208,
  rtcHourMinute: 0x5923, rtcSecond: 0x59 };

function clockAtEnd(rows) {
  const [date, time, rtcDate, rtcHourMinute, rtcSecond] = rows.at(-1);
  return { date, time: time & 0xffffff, rtcDate, rtcHourMinute, rtcSecond };
}

function bikeAtEnd(rows) {
  const [sceneId, selection, session, state, participants, record] = rows.at(-1);
  return { sceneId, selection, session: Boolean(session), state, participants, record: Boolean(record) };
}

function titleAtEnd(rows) {
  const [sceneId, title, selection, wireless] = rows.at(-1);
  return { sceneId, title, selection, wireless: Boolean(wireless) };
}

function messageId(table, index) {
  const rom = fs.readFileSync('baserom.gba');
  const offset = table - 0x08000000;
  assert(offset >= 0 && offset + 3 <= rom.length, 'Expected a live ROM message table');
  return rom.readUInt16LE(offset + 1) + index;
}

function weekdayDollAtEnd(rows) {
  const [sceneId, scriptWeekday, clockWeekday, table, index] = rows.at(-1);
  return { sceneId, scriptWeekday, clockWeekday, textId: messageId(table, index) };
}

function moonDollAtEnd(rows) {
  const [sceneId, doll, lightPhase, moonPhase, table, index] = rows.at(-1);
  return { sceneId, doll, lightPhase, moonPhase, textId: messageId(table, index) };
}

function calibrationAtEnd(rows) {
  const [previousBaseline, capturedMeasurement] = rows[1864];
  const [baseline, , table, index] = rows.at(-1);
  const resultPoll = rows.findIndex(([, , resultTable, resultIndex], poll) =>
    poll > 1864 && resultTable === table && resultIndex !== 0);
  return { previousBaseline: previousBaseline | 0, capturedMeasurement: capturedMeasurement | 0,
    baseline: baseline | 0, textId: messageId(table, index), resultPoll };
}

function regionAtEnd(rows) {
  const [, , , , , , startPage, startSelection] = rows[1868];
  const [, , , , , , nextPage, nextSelection, menu] = rows[1923];
  const [region, rise, set, latitude, longitude, zone, , , lastTask] = rows.at(-1);
  return { startPage, startSelection, nextPage, nextSelection, exited: Boolean(menu && lastTask !== menu),
    region, sunrise: [rise & 0xff, rise >> 8], sunset: [set & 0xff, set >> 8], latitude, longitude, zone };
}

function firstBootAtEnd(rows) {
  const [, baselineBefore, regionBefore] = rows[100];
  const [table, index] = rows[1113].slice(-2);
  const oldTime = rows[1363][4];
  const [minuteCursor, initialMinute] = rows[1363].slice(8);
  const editedMinute = rows[1413][9];
  const [page, selected] = rows[1528].slice(6);
  const [sceneId, baseline, region, date, time, menu] = rows.at(-1);
  return { baselineBefore, regionBefore, timeoutText: messageId(table, index), oldTime,
    minuteCursor, initialMinute, editedMinute, page, selected, menuClosed: menu === 0,
    sceneId, baseline, region, date, time };
}

function calendarAtEnd(rows) {
  const [beforeDate, , beforeBcd, cursor, beforeDay] = rows[1303];
  const [, , , , editedDay] = rows[1353];
  const [date, time, rtcDay, , , regionPage, regionChoice] = rows.at(-1);
  return { beforeDate, beforeBcd, cursor, beforeDay, editedDay, date, time, rtcDay, regionPage, regionChoice };
}

// The emulator reverses bytes in each 8-byte EEPROM block.
const readCalibrationBattery = battery => ({ batteryBaseline: battery.readInt32BE(0) }); // header +4
const readRegionBattery = battery => ({ batteryRegion: battery.readUInt32BE(28) }); // header +0x18

function regionChecksumValid(battery, base, size) {
  let xor = 0, sum = 0;
  const footer = base + size;
  for (let offset = base; offset < footer; offset += 2) {
    const word = battery.readUInt16BE(offset);
    xor ^= word;
    sum += word;
  }
  return battery.readUInt16BE(footer + 6) === xor && battery.readUInt16BE(footer + 4) === (sum & 0xffff) &&
    battery.readUInt16BE(footer + 2) === size && battery.readUInt16BE(footer) === 0xffff;
}

function readFirstBootBattery(battery) {
  const headerBytes = 0x28;
  return { ...readCalibrationBattery(battery), ...readRegionBattery(battery),
    headerValid: regionChecksumValid(battery, 0, headerBytes),
    dataAreaErased: battery.subarray(headerBytes + 8).every(byte => byte === 0xff) };
}

function readReloadBattery(battery) {
  const mainA = 0x113 * 8, mainB = 0x254 * 8; // Main-state EEPROM blocks
  const mainBytes = 0x778;
  return { batterySlot: battery[15],
    slot0PlayTime: battery.readUInt32BE(mainA + 0x610), // GameState+0x614 on the wire
    slot1PlayTime: battery.readUInt32BE(mainB + 0x610),
    mainChecksumsValid: regionChecksumValid(battery, mainA, mainBytes) &&
      regionChecksumValid(battery, mainB, mainBytes) };
}

function readBatterySlots(battery) {
  const slot0 = [[0x11, 0x400], [0x113, 0x778], [0x395, 0xe0]];
  const slot1 = [[0x92, 0x400], [0x254, 0x778], [0x3b6, 0xe0]];
  const valid = areas => areas.every(([block, size]) => regionChecksumValid(battery, block * 8, size));
  return { batterySlot: battery[15], headerValid: regionChecksumValid(battery, 0, 0x28),
    slot0Valid: valid(slot0), slot1Valid: valid(slot1) };
}

function readFreshLinkBattery(battery) {
  return { ...readBatterySlots(battery), batteryMagic: battery.readUInt32BE(20) };
}

function readClearSaveBattery(battery) {
  const mainA = 0x113 * 8, mainB = 0x254 * 8;
  return { ...readBatterySlots(battery), slot0Clears: battery.readUInt16BE(mainA + 0x598),
    slot1Clears: battery.readUInt16BE(mainB + 0x598), slot1Scene: battery.readUInt32BE(mainB + 0x5a0) };
}

function gunEquipment(row) {
  const signed = value => (value << 16) >> 16;
  const slots = (start, end) => row.slice(start, end).flatMap(word => [word & 0xffff, word >>> 16]);
  const frames = slots(2, 8);
  const lenses = slots(8, 12).map(signed);
  const quickFrames = slots(12, 16).map(signed);
  const quickLenses = slots(16, 20).map(signed);
  return { frames, lenses,
    equippedFrames: quickFrames.filter(slot => slot >= 0).map(slot => frames[slot]),
    equippedLenses: quickLenses.filter(slot => slot >= 0).map(slot => lenses[slot]),
    activeLens: lenses[quickLenses[row[1]]] };
}

function exposureTimestampMatchesClock(stamp, clock) {
  const [, , , , , date, hour, minute, second] = stamp;
  return date === clock[9] && (hour | (minute << 8) | (second << 16)) === (clock[10] & 0xffffff);
}

function exposureAtEnd(rows, [brighten, dim]) {
  const reachedLimit = rows.findIndex((row, tick) => tick >= brighten && row[1] === 30000);
  const firstDark = rows.findIndex((row, tick) => tick >= dim && row[4] === 0);
  assert(reachedLimit > brighten && reachedLimit < dim, 'Bright interval did not reach the exposure limit');
  assert(firstDark >= dim && firstDark < rows.length - 1, 'Dark interval did not reach the closing poll');
  const firstLimit = rows[reachedLimit];
  const previous = rows[reachedLimit - 1];
  const dark = rows[firstDark];
  const last = rows.at(-1);
  return { sceneId: last[0], previousExposure: previous[1], limit: firstLimit[1],
    brightIntensity: firstLimit[3], brightLevel: firstLimit[4],
    timestampMatchesClock: [previous, firstLimit].some(clock => exposureTimestampMatchesClock(firstLimit, clock)),
    startedDarkAtLimit: dark[1], darkLevel: dark[4],
    keptDarkTimestamp: last.slice(5, 9).every((value, i) => value === dark[5 + i]),
    particlesDecayed: last[2] < dark[2],
    finalExposure: last[1], finalIntensity: last[3], finalLevel: last[4] };
}

function exposureClockAge(row) {
  const [, , , , , date, hour, minute, second, clockDate, clockTime] = row;
  assert.equal(date, clockDate, 'Cooldown replay crossed the timestamp date');
  const secondsOfDay = (h, m, s) => (h * 60 + m) * 60 + s;
  return secondsOfDay(clockTime & 0xff, (clockTime >>> 8) & 0xff, (clockTime >>> 16) & 0xff) -
    secondsOfDay(hour, minute, second);
}

const cases = {
  'lane9-eeprom-game-clear': {
    fields: clearSaveFields,
    polls: 8769,
    readSetting: readClearSaveBattery,
    outcome(rows) {
      const before = rows.find(([sceneId]) => sceneId === 6612);
      const resultPrompt = 0x0800f851;
      const pending = rows.findIndex(([, , , , callback, result]) => callback === resultPrompt && result === 0xffffffff);
      const written = rows.findIndex(([, , , , callback, result]) => callback === resultPrompt && result === 1);
      assert(before && pending >= 0 && written > pending, 'Expected the ending and both completion-save states');
      const [, pendingClears, pendingSlot] = rows[pending];
      const [, , writtenSlot] = rows[written];
      const [sceneId, clearCount, slot, story] = rows.at(-1);
      return { beforeClears: before[1], beforeSlot: before[2], pendingClears, pendingSlot, writtenSlot,
        titleReturned: rows.slice(written + 1).some(([, , , , callback]) => callback === 0x081eab65),
        sceneId, clearCount, slot, story };
    },
    expected: { beforeClears: 0, beforeSlot: 0, pendingClears: 1, pendingSlot: 0, writtenSlot: 1,
      titleReturned: true, sceneId: 6551, clearCount: 1, slot: 1, story: 1,
      batterySlot: 1, headerValid: true, slot0Valid: true, slot1Valid: true, slot0Clears: 0, slot1Clears: 1,
      slot1Scene: 6551, batteryChanged: true },
  },
  'lane9-clock-year-bounds': {
    fields: [[0x03005430, 4], [0x03005460, 1], [0x03005462, 1],
      [regionMenu, 4, 0x6d8], [regionMenu, 4, 0x6ec], [regionMenu, 4, 0x6f4]],
    polls: 2449,
    outcome(rows) {
      const [startedDate, , , cursor, startedYear, startedDay] = rows[1303];
      const [, , , , nonLeapYear, clampedDay] = rows[1304];
      const [, , , , maxYear, maxDay] = rows[1780];
      const [, , , , upperAfterHold] = rows[1810];
      const [, , , , minYear, minDay] = rows[2345];
      const [, , , , lowerAfterHold] = rows[2397];
      const [date, rtcYear, rtcDay] = rows.at(-1);
      return { startedDate, cursor, startedYear, startedDay, nonLeapYear, clampedDay, maxYear, maxDay,
        upperAfterHold, minYear, minDay, lowerAfterHold, date, rtcYear, rtcDay };
    },
    expected: { startedDate: 0x20080229, cursor: 0, startedYear: 2008, startedDay: 29, nonLeapYear: 2009,
      clampedDay: 28, maxYear: 2099, maxDay: 28, upperAfterHold: 2099, minYear: 2000, minDay: 28,
      lowerAfterHold: 2000, date: 0x20000228, rtcYear: 0, rtcDay: 0x28 },
  },
  'lane9-link-local': {
    fields: menuFields,
    polls: 2029,
    outcome: titleAtEnd,
    expected: { sceneId: 1486, title: 2, selection: 2, wireless: false },
  },
  'lane9-link-no-save': {
    fields: linkMenuFields,
    polls: 3143,
    outcome(rows) {
      const [, , saveAvailable, menu, choices, waitingState, saveIndex] = rows[3131];
      const [, , , , , cancelState] = rows[3132];
      const [sceneId, title, , lastTask] = rows.at(-1);
      return { sceneId, title, saveAvailable, choices, waitingState, saveIndex: saveIndex | 0,
        cancelState, menuReplaced: Boolean(lastTask && lastTask !== menu),
        wireless: rows.some(row => row[9] !== 0) };
    },
    expected: { sceneId: 1447, title: 2, saveAvailable: 0, choices: 2, waitingState: 3,
      saveIndex: -1, cancelState: 1, menuReplaced: true, wireless: false,
      batteryBaseline: 230, batteryRegion: 6, headerValid: true, dataAreaErased: true, batteryChanged: true },
    readSetting: readFirstBootBattery,
  },
  'lane9-link-unlock-input': {
    fields: linkMenuFields,
    polls: 1872,
    outcome(rows) {
      const [, , , , initialChoices, , , pendingKeys, initialAccepted] = rows[1869];
      const [sceneId, title, saveAvailable, , choices, state, , history, accepted, wireless] = rows.at(-1);
      return { sceneId, title, saveAvailable, initialChoices, pendingKeys, initialAccepted,
        choices, state, history, accepted, wireless: Boolean(wireless) };
    },
    expected: { sceneId: 6595, title: 2, saveAvailable: 1, initialChoices: 3, pendingKeys: 15,
      initialAccepted: 0, choices: 3, state: 0, history: 0, accepted: 1, wireless: false },
  },
  'lane9-link-unlock-fresh-save': {
    fields: freshLinkFields,
    polls: 35691,
    outcome(rows) {
      const firstSavePoll = rows.findIndex(row => row[2] === 1 && row[11] === 1);
      const secondSavePoll = rows.findIndex((row, tick) => tick > firstSavePoll && row[2] === 1 && row[11] === 0);
      const [, , , , initialChoices, , , pendingKeys, initialAccepted, , initialMagic] = rows[33441];
      const [, , , , unlockedChoices, , , unlockHistory, accepted, , unlockMagic] = rows[33442];
      const [sceneId, title, saveAvailable, , choices, state, , history, acceptedAfterReset, , magic, slot] = rows.at(-1);
      return { firstSavePoll, secondSavePoll, initialChoices, pendingKeys, initialAccepted, initialMagic,
        unlockedChoices, unlockHistory, accepted, unlockMagic, sceneId, title, saveAvailable,
        choices, state, history, acceptedAfterReset, wireless: rows.some(row => row[9] !== 0), magic, slot };
    },
    expected: { firstSavePoll: 31984, secondSavePoll: 34423, initialChoices: 2, pendingKeys: 15,
      initialAccepted: 0, initialMagic: 0, unlockedChoices: 3, unlockHistory: 0, accepted: 1,
      unlockMagic: 0x369f, sceneId: 2724, title: 2, saveAvailable: 1, choices: 3, state: 0,
      history: 0, acceptedAfterReset: 0, wireless: false, magic: 0x369f, slot: 0,
      batterySlot: 0, batteryMagic: 0x369f, headerValid: true, slot0Valid: true, slot1Valid: true,
      batteryChanged: true },
    readSetting: readFreshLinkBattery,
  },
  'lane9-record-book-sealed': {
    fields: [scene, [game, 2, 0x59e], ...messageFields],
    polls: 3392,
    outcome(rows) {
      const [sceneId, clears, table, index] = rows.at(-1);
      return { sceneId, clears, textId: messageId(table, index) };
    },
    expected: { sceneId: 2293, clears: 0, textId: 5084 },
  },
  'lane9-gun-equipment-sort': {
    fields: gunEquipmentFields,
    polls: 2124,
    outcome(rows) {
      return { sceneId: rows.at(-1)[0], moved: gunEquipment(rows[2000]),
        sorted: gunEquipment(rows.at(-1)) };
    },
    expected: {
      sceneId: 4025,
      moved: { frames: [1, 0, 5, 8, 10, 12, 3, 0, 0, 0, 0, 0], lenses: [0, 1, 2, 5, 3, -1, -1, -1],
        equippedFrames: [1, 8, 10, 3], equippedLenses: [0, 2, 5, 3], activeLens: 3 },
      sorted: { frames: [1, 3, 5, 8, 10, 12, 0, 0, 0, 0, 0, 0], lenses: [0, 1, 2, 3, 5, -1, -1, -1],
        equippedFrames: [1, 3, 8, 10], equippedLenses: [0, 2, 3, 5], activeLens: 3 },
    },
  },
  'lane9-flame-shutter': {
    fields: [...gunEquipmentFields, [0x02000708, 2, 0x3c]], // story
    polls: 13302,
    outcome(rows) {
      const enteredLesson = rows.find(row => row[0] === 2999);
      const gainedFlame = rows.find(row => row[0] === 2999 && gunEquipment(row).lenses.includes(2));
      const openedShutter = rows.find(row => row[0] === 2984 && row[20] === 38);
      const last = rows.at(-1);
      return { sceneId: last[0], story: last[20], activeLens: gunEquipment(last).activeLens,
        hadFlameOnEntry: gunEquipment(enteredLesson).lenses.includes(2),
        collectedFlameAtStory: gainedFlame?.[20],
        flameActiveAtShutter: openedShutter && gunEquipment(openedShutter).activeLens };
    },
    expected: { sceneId: 3011, story: 38, activeLens: 2, hadFlameOnEntry: false,
      collectedFlameAtStory: 36, flameActiveAtShutter: 2 },
  },
  'lane9-solar-minimum-staged': {
    fields: [scene, [0x02000708, 1, 0x35], [0x02000700, 1, 0xf0], [0x02000700, 1, 0x2ad],
      [game, 2, 0xb4], [game, 2, 0x610], [game, 2, 0x874], [game, 2, 0x876],
      [0x03005436, 1], ...messageFields],
    polls: 32906,
    outcome(rows) {
      const [doorScene, oldGate, firstPlate, secondPlate] = rows[30494];
      const [, openGate, , dispatchedPlate] = rows[30495];
      const [awardScene, , , , emptySlot, , initialIntensity, initialLevel, awardSecond] = rows[31580];
      const [, , , , receivedItem, , , , , table, index] = rows[31581];
      const [sceneId, gate, , , finalSlot, minimum, intensity, level] = rows.at(-1);
      return { doorScene, oldGate: oldGate & 4, firstPlate, secondPlate, openGate: openGate & 4, dispatchedPlate,
        awardScene, emptySlot, initialIntensity, initialLevel, awardParity: awardSecond & 1, receivedItem,
        awardText: messageId(table, index), sceneId, gate: gate & 4, finalSlot, minimum, intensity, level };
    },
    expected: { doorScene: 3043, oldGate: 0, firstPlate: 1, secondPlate: 0, openGate: 4, dispatchedPlate: 1,
      awardScene: 3056, emptySlot: 65535, initialIntensity: 0, initialLevel: 0, awardParity: 0,
      receivedItem: 27, awardText: 181, sceneId: 3056, gate: 4, finalSlot: 65535,
      minimum: 1, intensity: 6, level: 2 },
  },
  'lane9-solar-exposure-timestamp': {
    fields: exposureFields,
    polls: 198541,
    pairedProjection: true,
    outcome: exposureAtEnd,
    expected: { sceneId: 4025, previousExposure: 29990, limit: 30000, brightIntensity: 140, brightLevel: 10,
      timestampMatchesClock: true, startedDarkAtLimit: 30000, darkLevel: 0, keptDarkTimestamp: true,
      particlesDecayed: true, finalExposure: 30000, finalIntensity: 0, finalLevel: 0 },
  },
  'lane9-solar-cooldown-rtc-advance': {
    fields: exposureFields,
    polls: 202281,
    pairedProjection: 'check',
    rtcOverride: { frame: 198560, time: '2025-11-13T12:03:10Z' },
    outcome(rows) {
      const dark = rows.slice(198541);
      const beforeExpiry = dark.find(row => exposureClockAge(row) === 179);
      const expired = dark.find(row => row[1] === 0);
      assert(beforeExpiry && expired, 'The advancing RTC did not bracket cooldown expiry');
      const last = dark.at(-1);
      return { sceneId: last[0], exposureAt179: beforeExpiry[1], expiryAge: exposureClockAge(expired),
        exposureAtExpiry: expired[1], particlesAtExpiry: expired[2], finalExposure: last[1],
        darkLevel: last[4], timestampRetained: last.slice(5, 9).every((v, i) => v === dark[0][5 + i]) };
    },
    expected: { sceneId: 4025, exposureAt179: 30000, expiryAge: 180, exposureAtExpiry: 0,
      particlesAtExpiry: 0, finalExposure: 0, darkLevel: 0, timestampRetained: true },
  },
  'lane9-rfu-no-adapter': {
    fields: menuFields,
    polls: 2541,
    outcome(rows) {
      const [sceneId, title, selection, wireless, operation, adapterId] = rows.at(-1);
      const setup = rows.findIndex(([sceneId, , , wireless, op]) =>
        sceneId === 1652 && wireless && op === 2);
      const reset = rows.findIndex(([, , , wireless, op], tick) =>
        tick > setup && wireless && op === 27);
      return { sceneId, title, selection, wireless: Boolean(wireless), setup, reset, operation, adapterId };
    },
    expected: { sceneId: 1652, title: 2, selection: 2, wireless: true, setup: 2384, reset: 2385,
      operation: 27, adapterId: 0 },
  },
  'lane9-rfu-cancel': {
    fields: menuFields,
    polls: 2570,
    outcome(rows) {
      const [sceneId, , , controller, operation, adapterId] = rows[2540];
      return { beforeScene: sceneId, beforeController: Boolean(controller), operation, adapterId,
        ...titleAtEnd(rows) };
    },
    expected: { beforeScene: 1652, beforeController: true, operation: 27, adapterId: 0,
      sceneId: 1486, title: 2, selection: 2, wireless: false },
  },
  'lane9-bike-local': {
    fields: bikeFields,
    polls: 1736,
    outcome: bikeAtEnd,
    expected: { ...bikeWaiting, state: 2 },
  },
  'lane9-bike-no-peer': {
    fields: [...bikeFields, [0x04000128, 2], [0x03005324, 4]], // SIOCNT, gSerialTransferStatus
    polls: 1737,
    outcome(rows) {
      const [, , , , , , serialControl, status] = rows.at(-1);
      return { ...bikeAtEnd(rows), serialControl, status: status | 0 };
    },
    expected: { ...bikeWaiting, state: 3, serialControl: 0x600f, status: 0 },
  },
  'lane9-data-cancel': {
    fields: [scene, [0x020005dc, 4]],
    polls: 2089,
    outcome(rows) {
      const [sceneId, selection] = rows.at(-1);
      const [waitingScene, waitingSelection] = rows[1876];
      return { waitingScene, waitingSelection, sceneId, selection };
    },
    expected: { waitingScene: 1451, waitingSelection: 1, sceneId: 6595, selection: 1 },
  },
  'lane9-rtc-fixed-date': {
    fields: rtcFields,
    polls: 38,
    outcome: clockAtEnd,
    expected: fixedFebruaryRtc,
  },
  'lane9-clock-doll-sunday': {
    fields: weekdayFields,
    polls: 2215,
    outcome: weekdayDollAtEnd,
    expected: { sceneId: 2537, scriptWeekday: 0, clockWeekday: 0, textId: 4952 },
  },
  'lane9-clock-doll-monday': {
    fields: weekdayFields,
    polls: 2215,
    outcome: weekdayDollAtEnd,
    expected: { sceneId: 2537, scriptWeekday: 1, clockWeekday: 1, textId: 4946 },
  },
  'lane9-clock-doll-full-moon': {
    fields: moonFields,
    polls: 2781,
    outcome: moonDollAtEnd,
    expected: { sceneId: 2537, doll: 2, lightPhase: 5, moonPhase: 4, textId: 4999 },
  },
  'lane9-clock-doll-other-moon': {
    fields: moonFields,
    polls: 2781,
    outcome: moonDollAtEnd,
    expected: { sceneId: 2537, doll: 2, lightPhase: 5, moonPhase: 5, textId: 4996 },
  },
  'lane9-eeprom-save': {
    fields: [scene, [0x030053f8, 1, 8], [game, 2, 0x86e]], // selectedSlot, save result flag
    polls: 2267,
    outcome(rows) {
      const [sceneId, slot, valid] = rows.at(-1);
      const before = rows.slice(0, -1).some(([id, priorSlot]) => id === 4025 && priorSlot === 0);
      return { sceneId, before, slot, valid };
    },
    expected: { sceneId: 4025, before: true, slot: 1, valid: 1 },
    savedSlot: 1,
  },
  'lane9-eeprom-reload': {
    fields: saveReloadFields,
    polls: 3673,
    outcome(rows) {
      const [, oldSlot, , , oldPlayTime] = rows[1309];
      const [, writtenSlot] = rows[2266];
      const [resetScene, , resetValid, , , resetPlayer] = rows[2268];
      const [, loadedSlot, loadedValid, , loadedPlayTime] = rows[3570];
      const [sceneId, slot, valid, story, , player] = rows.at(-1);
      return { oldSlot, oldPlayTime, writtenSlot,
        reset: resetScene === 0 && resetValid === 0 && resetPlayer === 0,
        loadedSlot, loadedValid, loadedPlayTime, sceneId, slot, valid, story, player: Boolean(player) };
    },
    expected: { oldSlot: 0, oldPlayTime: 1345308, writtenSlot: 1, reset: true,
      loadedSlot: 1, loadedValid: 1, loadedPlayTime: 1345311, sceneId: 4025, slot: 1, valid: 1,
      story: 114, player: true, batterySlot: 1, slot0PlayTime: 1345308, slot1PlayTime: 1345311,
      mainChecksumsValid: true, batteryChanged: true },
    readSetting: readReloadBattery,
  },
  'lane9-stop-return': {
    fields: [scene, [0x03005404, 4], [0x04000132, 2], [0x04000000, 2]],
    polls: 2158,
    outcome(rows) {
      const resumed = rows.findIndex(([, pending], poll) => poll > 1994 && pending === 1);
      const [sceneId, pending, keyControl, display] = rows.at(-1);
      return { sceneId, resumed, pending, keyControl, blanked: Boolean(display & 0x80) };
    },
    expected: { sceneId: 4025, resumed: 2115, pending: 0, keyControl: 0, blanked: false },
  },
  'lane9-solar-calibration-timeout': {
    fields: calibrationFields,
    polls: 1934,
    outcome: calibrationAtEnd,
    expected: { previousBaseline: -2, capturedMeasurement: -1, baseline: -2,
      textId: 9742, resultPoll: 1925, batteryBaseline: -2, batteryChanged: false },
    readSetting: readCalibrationBattery,
  },
  'lane9-solar-calibration-offset': {
    fields: calibrationFields,
    polls: 1881,
    outcome: calibrationAtEnd,
    expected: { previousBaseline: -2, capturedMeasurement: 100, baseline: 98,
      textId: 9741, resultPoll: 1866, batteryBaseline: 98, batteryChanged: true },
    readSetting: readCalibrationBattery,
  },
  'lane9-clock-region-confirm': {
    fields: regionFields,
    polls: 1971,
    outcome: regionAtEnd,
    expected: { ...regionNavigation, region: 9, sunrise: [5, 39], sunset: [17, 28],
      latitude: 2460877, longitude: 9110815, zone: 0, batteryRegion: 9, batteryChanged: true },
    readSetting: readRegionBattery,
  },
  'lane9-clock-region-cancel': {
    fields: regionFields,
    polls: 1974,
    outcome: regionAtEnd,
    expected: { ...regionNavigation, region: 6, sunrise: [5, 36], sunset: [17, 25],
      latitude: 2336358, longitude: 9158656, zone: 0, batteryRegion: 6, batteryChanged: false },
    readSetting: readRegionBattery,
  },
  'lane9-clock-february-common': {
    fields: calendarFields,
    polls: 1371,
    outcome: calendarAtEnd,
    expected: { ...calendarTransition, beforeDate: 0x20070228, editedDay: 1, date: 0x20070201, rtcDay: 1 },
  },
  'lane9-clock-february-leap': {
    fields: calendarFields,
    polls: 1371,
    outcome: calendarAtEnd,
    expected: { ...calendarTransition, beforeDate: 0x20080228, editedDay: 29, date: 0x20080229, rtcDay: 0x29 },
  },
  'lane9-first-boot-settings': {
    fields: firstBootFields,
    polls: 1541,
    outcome: firstBootAtEnd,
    expected: { baselineBefore: 230, regionBefore: 0, timeoutText: 9742, oldTime: 12,
      minuteCursor: 4, initialMinute: 0, editedMinute: 1, page: 2, selected: 6, menuClosed: true,
      sceneId: 1470, baseline: 230, region: 6, date: 0x20051118, time: 0x010c,
      batteryBaseline: 230, batteryRegion: 6, headerValid: true, dataAreaErased: true, batteryChanged: true },
    readSetting: readFirstBootBattery,
  },
  'lane9-first-boot-empty-slots': {
    fields: emptySlotFields,
    polls: 3067,
    outcome(rows) {
      const selectionOnUp = rows[3024][3];
      const selectionOnDown = rows[3064][3];
      const [sceneId, saveAvailable, state, selection, saveIndex, story] = rows.at(-1);
      return { sceneId, saveAvailable, state, selection, selectionOnUp, selectionOnDown,
        saveIndex: saveIndex | 0, story: (story << 16) >> 16 };
    },
    expected: { sceneId: 1470, saveAvailable: 0, state: 0, selection: 1, selectionOnUp: 1,
      selectionOnDown: 1, saveIndex: -1, story: -1, batteryBaseline: 230, batteryRegion: 6,
      headerValid: true, dataAreaErased: true, batteryChanged: true },
    readSetting: readFirstBootBattery,
  },
  'lane9-rtc-february-edge': {
    fields: rtcFields,
    polls: 173,
    outcome(rows) {
      // Ignore the subsecond counter in the high byte. The carry must
      // occur after a sampled 23:59:59, and precede another RTC sync.
      const before = rows.findIndex(([date, time]) => date === 0x20080228 && (time & 0xffffff) === 0x3b3b17);
      const carry = rows.findIndex(([date, time], tick) =>
        before >= 0 && tick > before && date === 0x20080301 && (time & 0xffffff) === 0);
      const resync = rows.findIndex(([date], tick) => tick > carry && date === 0x20080228);
      return { carry, resync, ...clockAtEnd(rows) };
    },
    expected: { carry: 51, resync: 52, ...fixedFebruaryRtc },
  },
  'lane9-rtc-write-readback': {
    fields: [scene, [0x03005430, 4], [0x03005434, 2], [0x03005464, 2], [0x030053f8, 4, 0x18]],
    polls: 1643,
    outcome(rows) {
      const [beforeScene, , editedTime, submittedRtcTime] = rows[1641];
      const [sceneId, date, time, rtcTime, region] = rows.at(-1);
      return { beforeScene, editedTime, submittedRtcTime, sceneId, date, time, rtcTime, region };
    },
    expected: { beforeScene: 1470, editedTime: 0x010c, submittedRtcTime: 0x0112,
      sceneId: 0, date: 0x20051118, time: 12, rtcTime: 0x0012, region: 6,
      batteryBaseline: 230, batteryRegion: 6, headerValid: true, dataAreaErased: true, batteryChanged: true },
    readSetting: readFirstBootBattery,
  },
  'lane9-solar-bright-edge': {
    fields: [scene, [0x03006a38, 4], [0x03006a48, 4], [0x030035b0, 4],
      [0x030035b4, 4], [0x030035bc, 4], [0x03006a3c, 4]],
    polls: 1969,
    outcome(rows, changes) {
      const [brightStart, darkStart] = changes;
      const firstBrightPoll = rows.findIndex(([, active, value], poll) =>
        poll >= brightStart && poll < darkStart && active === 1 && value <= 2);
      const [, , , brightPhase, brightInterrupts, shadow, light] = rows[brightStart + 24];
      const [sceneId, active, measurement, phase] = rows.at(-1);
      return { sceneId, active, firstBrightPoll, brightPhase, brightInterrupts,
        brightClock: shadow & 1, brightLightBit: light & 8, measurement, phase };
    },
    expected: { sceneId: 3865, active: 1, firstBrightPoll: 1697, brightPhase: 2, brightInterrupts: 341,
      brightClock: 0, brightLightBit: 8, measurement: 255, phase: 1 },
  },
};

const [file, out, mode] = process.argv.slice(2);
assert(file && out && (!mode || mode === '--rom-only'),
  'Usage: node tools/portcov/lane9_observe.mjs RECIPE OUT [--rom-only]');
const { fields, outcome, expected, polls, savedSlot, readSetting, pairedProjection, rtcOverride } =
  cases[path.basename(file, path.extname(file))];
const recipe = JSON.parse(fs.readFileSync(file));
const commands = recipe.commands ?? [];
// Staged calls need the paired projection. Long hardware recipes can use it to avoid a second ROM replay.
let comparator, projection;
if (commands.length || pairedProjection) {
  assert(mode !== '--rom-only', 'This observer needs the paired play projection');
  const override = process.env.BOKTAI3_PORTCOV_MEASURE;
  const measureUrl = override ? pathToFileURL(path.resolve(override)) : new URL('./measure.mjs', import.meta.url);
  comparator = await import(measureUrl);
  ({ PROJECTION: projection } = await import(new URL('./projection.mjs', measureUrl)));
}
const keys = recipe.keyRuns.flatMap(([key, count]) => Array(count).fill(key));
const skipped = new Set(recipe.skipPollFrames);
const frames = Array.from(keys.keys()).filter(frame => !skipped.has(frame));
const expectedKeys = frames.map(frame => keys[frame]);
assert(recipe.skipPollFrames && frames.at(-1) === keys.length - 1, 'Recipe needs a closing poll');
assert.equal(expectedKeys.length, polls, 'Recipe does not reach the reviewed closing poll');
const changes = (recipe.solar ?? []).map(([frame, value]) => {
  const tick = frames.findIndex(pollFrame => pollFrame >= frame);
  assert(tick >= 0, 'Sensor change is after the closing poll');
  return [tick, value];
});
const projectionMode = pairedProjection === 'check' ? 'check' : 'trace';
const inputChanges = changes.map(([tick, value]) => [tick, `lux ${value}`]);
let rtcSeconds;
if (rtcOverride) {
  const tick = frames.indexOf(rtcOverride.frame);
  assert(tick >= 0, 'RTC override must be at a recorded pad frame');
  rtcSeconds = Date.parse(rtcOverride.time) / 1000;
  inputChanges.push([tick, `rtc ${rtcSeconds}`]);
  inputChanges.sort(([left], [right]) => left - right);
}
fs.mkdirSync(out, { recursive: true });
const blank = recipe.save === null || recipe.save.erased === true;
const save = blank ? path.join(out, 'blank.sav') : path.join('build/saves', recipe.save.checkpoint + '.sav');
const originalBattery = blank ? Buffer.alloc(8192, 0xff) : fs.readFileSync(save);
// Attach a fresh blank backing file so mGBA flushes the first written header for inspection.
if (recipe.save) assert.equal(createHash('sha256').update(originalBattery).digest('hex'), recipe.save.sha256);
if (blank) fs.writeFileSync(save, originalBattery);

function checkBattery(battery) {
  assert.equal(battery.length, 8192, 'Incorrect EEPROM size');
  assert(!battery.equals(originalBattery), 'EEPROM contents did not change');
  // The emulator file reverses each 8-byte block. Header offset 8 is wire byte 15.
  assert.equal(battery[15], savedSlot, 'EEPROM header still selects the original slot');
}

function settingBatteryOutcome(battery) {
  assert.equal(battery.length, 8192, 'Incorrect EEPROM size');
  return { ...readSetting(battery), batteryChanged: !battery.equals(originalBattery) };
}

function get(memory, address, size) {
  if (size === 1) return memory.getUint8(address);
  if (size === 2) return memory.getUint16(address, true);
  return memory.getUint32(address, true);
}

function readPort(memory, [address, size, offset]) {
  if (offset === undefined) return get(memory, address, size);
  const ptr = get(memory, address, 4);
  if (ptr === 0) return 0;
  const end = ptr + offset + size;
  assert((ptr >= 0x02000000 && end <= 0x02040000) ||
    (ptr >= 0x03000000 && end <= 0x03008000), 'Invalid game RAM pointer');
  return get(memory, ptr + offset, size);
}

let port;
let projectionMonitor;
if (mode !== '--rom-only') {
  const samples = [], observedFrames = [], observedKeys = [];
  let fault;
  const session = await openSession({
    save, movie: keys, time: recipe.time, solar: recipe.initialSolar, solarLog: recipe.solar,
    wasm: process.env.BOKTAI3_WASM,
    onFrame: rtcOverride && (frame => {
      if (frame === rtcOverride.frame) session.exports.port_game_set_time(rtcSeconds);
    }),
    print(line) {
      if (line.startsWith('[fatal]') || line.startsWith('[hook ')) fault ??= line;
    },
    onBoot(g, s) {
      if (comparator) projectionMonitor = comparator.monitor(s, [], keys.length, undefined, commands);
      const memory = new DataView(s.memory.buffer);
      g.on(input, () => {
        observedFrames.push(s.frame);
        observedKeys.push(~memory.getUint16(0x04000130, true) & 0x3ff);
        samples.push(fields.map(field => readPort(memory, field)));
      });
    },
  });
  session.run(function* () {});
  assert(!fault, fault);
  assert.equal(session.frame, keys.length, 'Incomplete port movie');
  assert.deepEqual(observedFrames, frames, 'Port poll frames differ from the recipe');
  assert.deepEqual(observedKeys, expectedKeys, 'Port poll keys differ from the recipe');
  port = outcome(samples, changes.map(([tick]) => tick));
  if (savedSlot !== undefined || readSetting) {
    const dirty = Boolean(session.exports.port_game_save_dirty());
    const pointer = session.exports.port_game_save_data();
    const battery = Buffer.from(new Uint8Array(session.memory.buffer, pointer, session.exports.port_game_save_size()));
    if (readSetting) {
      Object.assign(port, settingBatteryOutcome(battery));
      assert.equal(dirty, port.batteryChanged, 'EEPROM dirty flag disagrees with the settings write');
    } else {
      assert(dirty, 'Port did not write EEPROM');
      checkBattery(battery);
    }
    fs.writeFileSync(path.join(out, 'port.sav'), battery);
  }
}

const hex = n => n.toString(16);
const spec = fields.map(([address, size, offset]) =>
  hex(address) + (offset === undefined ? '' : '+' + hex(offset)) + ':' + hex(size));
const script = path.join(out, 'harness.txt');
const lines = ['trace off', `rtc ${Date.parse(recipe.time) / 1000}`,
  `lux ${recipe.initialSolar}`, `fasttick ${hex(input)}`];
if (comparator) {
  const observations = projectionMonitor.observations();
  assert.equal(comparator.validatePort(observations, expectedKeys, commands, true), null,
    'Incomplete port projection');
  fs.writeFileSync(path.join(out, 'portcov-expected.bin'), observations.samples);
  lines.push(`${projection} ${frames.length} ${projectionMode}`,
    ...commands.map(({ afterTick, procedure }) => `covcall ${afterTick} ${procedure}`));
}
lines.push(`tickdump outcome 0:${frames.length + 1} keyinput ${spec.join(' ')}`);
let from = 0;
for (const [tick, command] of inputChanges) {
  lines.push(...holdTicks(expectedKeys.slice(from, tick)), command);
  from = tick;
}
lines.push(...holdTicks(expectedKeys.slice(from)));
fs.writeFileSync(script, lines.join('\n') + '\n');
runRom(script, out, { save, render: false, coverage: comparator && projectionMode === 'trace' ? 'exec' : false,
  timeout: Math.max(90_000, frames.length * 10) });
if (comparator) {
  const log = fs.readFileSync(path.join(out, 'harness.log'), 'utf8');
  assert(log.split('\n').includes(`${projection} complete ${frames.length} ${commands.length}`),
    'ROM projection did not complete');
}

const raw = fs.readFileSync(path.join(out, 'outcome.bin'));
const recordBytes = fields.reduce((size, field) => size + field[1], 2);
assert.equal(raw.length, frames.length * recordBytes, 'Incorrect ROM poll count');
const memory = new DataView(raw.buffer, raw.byteOffset, raw.byteLength);
const samples = frames.map((_, tick) => {
  let at = tick * recordBytes;
  assert.equal(~get(memory, at, 2) & 0x3ff, expectedKeys[tick], `Wrong ROM keys at poll ${tick}`);
  at += 2;
  return fields.map(([, width]) => {
    const value = get(memory, at, width);
    at += width;
    return value;
  });
});
const rom = outcome(samples, changes.map(([tick]) => tick));
if (savedSlot !== undefined || readSetting) {
  // mGBA can append RTC metadata after the 8 KiB EEPROM image.
  const battery = fs.readFileSync(path.join(out, 'battery.sav')).subarray(0, 8192);
  if (readSetting) Object.assign(rom, settingBatteryOutcome(battery));
  else checkBattery(battery);
}
console.log(JSON.stringify({ polls: frames.length, rom, port }, null, 2));
assert.deepEqual(rom, expected, 'Unexpected ROM outcome');
if (port) assert.deepEqual(port, rom, 'Outcome differs between engines');
