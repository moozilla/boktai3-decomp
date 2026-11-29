// Equal-length routes can arrive in different parts of the same room. Rank
// entrances by how close the script places them to the next forward exit.
export function distanceFromEntrance(door, stageOf, distances) {
  const stage = stageOf(door.scene);
  const entrance = stage.entrances.find((entry) => entry.id === door.entrance);
  const hops = distances.get(stage.scene);
  if (entrance?.x === undefined || entrance.z === undefined || !hops) return Infinity;
  let distance = Infinity;
  for (const exit of stage.doors) {
    if (!(distances.get(exit.scene) < hops) || exit.x === undefined || exit.z === undefined) continue;
    distance = Math.min(distance, Math.hypot(exit.x - entrance.x, exit.z - entrance.z));
  }
  return distance;
}

// Some story scenes run the advancing script only from a special entrance.
export function storyEntrances(stage, milestone, conditionsAllow) {
  const threshold = `progress<${milestone}`;
  const matches = stage.entrances.filter((entry) => entry.cond.some((cond) => cond.replace(/[()\s]/g, '') === threshold) &&
    conditionsAllow(entry.cond));
  return matches.length ? new Set(matches.map((entry) => entry.id)) : undefined;
}

// Traverse incoming doors once to measure walking hops to a goal. Ignore
// failed approaches and a locked door being bypassed on a key detour.
// A room can fall apart into parts that do not reach each other (3665: the
// door from 3489 lands on an island apart from the exits to 3670 and 3504).
// A door that failed from one arrival, 'scene@entrance:box', is skipped only
// from that arrival, so the route can come in by another door. The result
// keys both scenes (the nearest arrival) and 'scene@entrance'.
export function routeDistances(stages, goal, failed, locked, entrances, allow) {
  if (goal < 0) return new Map();
  // allow(door): its conditions hold now (a door the story has not opened
  // yet is no route). As doorBranches does, a box whose every variant
  // fails stays: its trap may predate the current conditions.
  const open = (stage, door) => !allow || allow(door) ||
    !stage.doors.some((other) => other.box === door.box && other.hub === door.hub && allow(other));
  // An ordinary arrival can still be on the route to the scripted arrival.
  const terminal = 'goal';
  const state = (scene, entrance) => `${scene}@${entrance ?? '?'}`;
  // Each room's arrivals: the entrances doors lead to, and '?' (unknown).
  const arrivals = new Map();
  for (const stage of stages) for (const door of stage.doors) {
    if (!arrivals.has(door.scene)) arrivals.set(door.scene, new Set(['?']));
    if (door.entrance !== undefined) arrivals.get(door.scene).add(String(door.entrance));
  }
  const into = new Map(), goalArrivals = new Set();
  for (const stage of stages) for (const door of stage.doors) {
    const edge = `${stage.scene}:${door.box}`;
    if (edge === locked || failed.has(edge) || !open(stage, door)) continue;
    // A door seen to lead elsewhere (a learned copy) no longer goes where listed.
    if (!door.learned && stage.doors.some((o) => o.learned && o.box === door.box && o.hub === door.hub)) continue;
    const to = door.scene === goal && (!entrances || entrances.has(door.entrance)) ? terminal : state(door.scene, door.entrance);
    if (to === terminal) goalArrivals.add(state(door.scene, door.entrance));
    if (!into.has(to)) into.set(to, []);
    into.get(to).push({ stage, door });
  }
  const distances = new Map([[terminal, 0]]), pending = [terminal];
  for (const at of pending) {
    const hops = distances.get(at) + 1;
    for (const { stage, door } of into.get(at) ?? []) {
      for (const entrance of arrivals.get(stage.scene) ?? ['?']) {
        const from = state(stage.scene, entrance);
        if (distances.has(from) || failed.has(`${from}:${door.box}`)) continue;
        distances.set(from, hops);
        pending.push(from);
      }
    }
  }
  distances.delete(terminal);
  // The goal itself is 0 hops away when no scripted arrival is wanted.
  for (const [key, hops] of [...distances]) {
    const scene = Number(key.slice(0, key.indexOf('@')));
    if (!(distances.get(scene) <= hops)) distances.set(scene, hops);
  }
  if (!entrances) distances.set(goal, 0);
  for (const key of goalArrivals) distances.set(key, 0);
  distances.perArrival = true;
  return distances;
}
