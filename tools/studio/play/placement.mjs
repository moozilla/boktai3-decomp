// Promote a position in RAM to the *call that created this instance*. The
// same coordinates may appear more than once in the same procedure.
const $ = id => document.getElementById(id);
const direct = new Set([914, 915, 916, 917, 918]);
const boxes = new Set([909, 910, 911, 912, 913, 919, 920, 921, 922, 924, 925]);
export function traceEntrance(actor) {
  const origin = actor?.origin;
  if (!actor?.player || !actor.position || !origin?.spawn) return;
  const { chain, sites } = origin;
  if (chain.length < 3 || chain.at(-1) !== 904 || chain.at(-2) !== 928) return;
  const helper = chain.at(-3);
  const specialized = !direct.has(helper) && !boxes.has(helper);
  const i = chain.length - (specialized ? 3 : 4);
  if (i < 0 || !Number.isInteger(sites[i])) return;
  return { id: chain[i], address: sites[i], helper: specialized ? null : helper, specialized };
}

export function changedLines(before, after) {
  const a = before.split('\n'), b = after.split('\n');
  let i = 0;
  while (i < a.length && i < b.length && a[i] === b[i]) i++;
  while (a.length > i && b.length > i && a.at(-1) === b.at(-1)) { a.pop(); b.pop(); }
  return { firstLine: i + 1, before: a.slice(i), after: b.slice(i) };
}

export function createPlacement({ session, execute, api, read, sync, apply, dirty, toast }) {
  const dialog = $('placement');
  let current;
  function update(actor) {
    const traced = traceEntrance(actor);
    const spawn = actor?.origin?.spawn;
    const enabled = traced && session.checkpoint && actor.origin.frame <= session.arrivalFrame;
    $('spawn').hidden = !enabled;
    if (!enabled) return;
    $('spawn-info').textContent = 'Entrance ' + spawn.entrance + ' · ' + spawn.x + ', ' + spawn.z;
    $('place-here').disabled = !session.paused || (spawn.x === actor.position.x && spawn.z === actor.position.z);
    $('place-here').title = $('place-here').disabled ? 'Pause and move the player first' : 'Edit the script and replay this entrance';
    $('place-here').onclick = () => preview(actor);
  }

  async function command(cmd) {
    if (!session.paused) await session.command({ action: 'pause' });
    const { actors, scene } = await session.command({ action: 'view' });
    const player = actors.find(a => a.player && a.ref === cmd.ref);
    const link = traceEntrance(player);
    if (!link) throw new Error('Select a player created by a traced entrance script');
    const prior = player.origin.spawn;
    const x = cmd.x === undefined ? player.position.x : cmd.x;
    const z = cmd.z === undefined ? player.position.z : cmd.z;
    if (![x, z].every(n => Number.isInteger(n) && n >= -32768 && n <= 32767))
      throw new Error('Use integer game coordinates from −32768 to 32767');
    if (x === prior.x && z === prior.z) throw new Error('The player already starts here');
    const status = await sync();
    if (!status.canReplay || player.origin.frame > session.arrivalFrame || prior.scene !== scene)
      throw new Error('Return to the original checkpoint entrance before making it permanent');
    if (dirty(link.id)) throw new Error('Apply or discard your draft of script ' + link.id + ' first');
    if (status.edits.some(e => e.id === 904))
      throw new Error('This entrance uses a modified helper. Edit its script directly.');
    const row = await read(link.id, link.address);
    if (!row.statement || row.statement.kind !== 'call' || row.statement.target !== (link.helper ?? 928))
      throw new Error('This call is from an earlier version of the script. Replay the entrance first.');
    let address = link.address;
    if (link.specialized) {
      if (!row.placement || row.placement.entrance !== prior.entrance)
        throw new Error('This entrance has no editable position. Open its script directly.');
      address = row.address + row.placement.offset;
    }
    const plan = await api('placement', { id: link.id, scene, address, x, z, base: row.address,
      source: row.edited ? row.source : undefined, changed: status.edits.map(e => e.id) });
    if (plan.entrance != null && plan.entrance !== prior.entrance)
      throw new Error('The traced script selects a different entrance');
    const diff = changedLines(row.source, plan.source);
    const placement = { offset: plan.offset, entrance: prior.entrance };
    const change = { id: link.id, owners: plan.owners, entrance: prior.entrance, kind: plan.kind, from: prior, to: { x, z }, diff };
    if (cmd.preview) return { ...change, preview: true };
    // An agent may have applied an edit while the preview was visible.
    if (cmd.expected && JSON.stringify(cmd.expected) !== JSON.stringify(diff))
      throw new Error('The script changed. Open a new preview.');
    const latest = await session.command({ action: 'view' });
    if (!latest.actors.some(a => a.player && a.ref === cmd.ref) || latest.revision !== status.revision)
      throw new Error('Game changed while preparing this edit. Try again.');
    const result = await apply({ action: 'apply_script', id: link.id, when: 'entrance', source: plan.source }, placement);
    const played = await session.command({ action: 'view' });
    const spawn = played.actors.find(a => a.player)?.origin?.spawn;
    const verified = spawn?.scene === prior.scene && spawn.entrance === prior.entrance && spawn.x === x && spawn.z === z;
    return { ...result, ...change, spawn, verified };
  }

  async function preview(actor) {
    const cmd = { action: 'place_player', ref: actor.ref, x: actor.position.x, z: actor.position.z };
    const mark = current = cmd;
    $('placement-summary').textContent = 'Entrance ' + actor.origin.spawn.entrance;
    $('placement-notice').textContent = 'Tracing the placement…';
    $('placement-change').replaceChildren();
    $('placement-build').textContent = '';
    $('confirm-placement').disabled = true;
    dialog.showModal();
    try {
      const plan = await execute({ ...cmd, preview: true });
      if (current !== mark) return;
      cmd.expected = plan.diff;
      $('placement-summary').textContent = 'Entrance ' + plan.entrance + ' · Script ' + plan.id + ' · Line ' + plan.diff.firstLine;
      $('placement-notice').textContent = 'Start at X ' + cmd.x + ', Z ' + cmd.z + '.' +
        (['box', 'door'].includes(plan.kind) ? ' The change keeps the door and its animation in this scene.' : '');
      const shared = plan.owners?.filter(id => id !== plan.from.scene);
      if (shared?.length) $('placement-notice').textContent +=
        ' This script is also used by ' + shared.join(', ') + '. The matching entrance changes there too.';
      for (const [lines, sign] of [[plan.diff.before, '−'], [plan.diff.after, '+']]) {
        for (const line of lines) {
          const span = document.createElement('span');
          span.textContent = sign + ' ' + line + '\n';
          span.className = sign === '+' ? 'insert' : 'delete';
          $('placement-change').append(span);
        }
      }
      $('confirm-placement').disabled = false;
    } catch (e) {
      $('placement-notice').textContent = e.message;
    }
  }
  $('confirm-placement').onclick = async () => {
    $('confirm-placement').disabled = true;
    $('placement-build').textContent = 'Replaying the room…';
    try {
      const result = await execute(current);
      dialog.close();
      const note = result.verified ? 'Entrance moved. Export IPS to keep this edit.' :
        'The new position was not observed. Inspect the script or undo.';
      toast(note, !result.verified);
    } catch (e) { $('placement-build').textContent = e.message; }
  };
  return { update, command, reset() { current = null; dialog.close(); } };
}
