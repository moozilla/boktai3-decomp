// Hold the two end frames separately. Only compare the screens after the
// input reads have been compared. PPU timing and port video can differ.
import { storyContent } from './scripts.mjs';
const $ = id => document.getElementById(id);
const labels = { keys: 'Buttons', scene: 'Scene', life: 'Saved life', x: 'X', y: 'Height', z: 'Z',
  playerLife: 'Player life', energy: 'Energy', randomIndex: 'Random table index', hudPage: 'HUD page',
  hudUpdate: 'HUD callback 1', hudDraw: 'HUD callback 2',
  previous0: 'Pad state +0', previous1: 'Pad state +2', previous2: 'Pad state +4' };
const format = (key, value) => /^(hudUpdate|hudDraw)$/.test(key) ? '0x' + value.toString(16).padStart(8, '0') : value;
function canvas() {
  const e = document.createElement('canvas');
  e.width = 240;
  e.height = 160;
  return e;
}
async function compareScreens(port, encoded) {
  const native = canvas();
  const img = new Image();
  img.src = 'data:image/png;base64,' + encoded;
  await img.decode();
  if (img.naturalWidth !== 240 || img.naturalHeight !== 160) throw new Error('Unexpected mGBA image size');
  const ctx = native.getContext('2d');
  ctx.drawImage(img, 0, 0);
  const a = port.getContext('2d').getImageData(0, 0, 240, 160).data;
  const b = ctx.getImageData(0, 0, 240, 160);
  let count = 0;
  for (let i = 0; i < a.length; i += 4) {
    if (a[i] === b.data[i] && a[i+1] === b.data[i+1] && a[i+2] === b.data[i+2]) continue;
    b.data.set([255, 28, 114, 255], i);
    count++;
  }
  ctx.putImageData(b, 0, 0);
  return { count, screen: img.src, highlight: native.toDataURL() };
}
function describeSlot(item) {
  const row = document.createElement('a');
  row.href = '/atlas#item:sword/' + item.id.toString(16).toUpperCase().padStart(2, '0');
  row.target = '_blank';
  row.rel = 'noopener';
  const label = document.createElement('span');
  const name = document.createElement('b');
  name.textContent = item.name + (item.modifiers.some(Boolean) ? ' SP' : '');
  const meta = document.createElement('small');
  meta.textContent = (item.grade ? 'Rank +' + item.grade : 'Base') + ' · Durability ' + item.condition + '/1000';
  if (item.id === 255) {
    row.removeAttribute('href');
    meta.textContent = 'Slot ' + (item.slot + 1);
  }
  label.append(name, meta);
  if (item.effects.length) {
    const effect = document.createElement('small');
    effect.textContent = item.effects.join(' ');
    label.append(effect);
  }
  row.append(label);
  if (item.icon) {
    const [hash, frame] = item.icon.split('/');
    spriteThumb('spr', hash, 32, { frame: +frame }).then(canvas => {
      if (canvas) row.prepend(canvas);
    }).catch(() => {});
  }
  return row;
}

function outcome(result) {
  const box = $('gear-outcome');
  box.replaceChildren();
  box.hidden = !result;
  if (!result) return;
  const title = document.createElement('b');
  title.textContent = result.different.length ? 'Equipment differs between the browser and mGBA' :
    'All ' + result.checked + (result.battle ? ' blade' : ' equipment') + ' slots agree with mGBA';
  box.append(title);
  if (result.battle) {
    const { original, edited } = result.battle;
    const note = document.createElement('p');
    note.textContent = (original ? 'Same outfit and inputs, played twice in mGBA. ' : 'Played in mGBA. ') +
      'The game can replace initial power when an attack moves. Only a hit changes the boss’s health.';
    const row = document.createElement('div');
    for (const [label, stats] of [['Original tables', original], ['Trial', edited]]) {
      if (!stats) continue;
      const card = document.createElement('span');
      card.className = 'battle';
      const name = document.createElement('small');
      name.textContent = label;
      const power = document.createElement('b');
      const values = stats.rolls.map(r => r.power);
      power.textContent = values.length ? 'Initial power ' + values.join(' → ') + (stats.count > values.length ? ' …' : '') :
        'No attack measured';
      power.title = stats.rolls.map(r => 'Frame ' + r.frame + ' · ' + r.power).join('\n');
      const life = document.createElement('small');
      life.textContent = 'Final life ' + stats.life + ' · Energy ' + stats.energy;
      const motion = document.createElement('small');
      motion.textContent = stats.contactUpdates ?
        'Moving attack ' + stats.motion.map(v => v.power).join(' → ') + ' · ' + stats.contactUpdates + ' updates' :
        'No moving attack recorded';
      motion.title = stats.motion.map(r => 'From frame ' + r.frame + ' · ' + r.power + ' × ' + r.count).join('\n');
      const actual = document.createElement('b');
      actual.textContent = stats.hitCount ? stats.hits.map(h => 'Vanargand ' + h.before + ' → ' +
        Math.max(h.stored, 0) + ' HP').join(' · ') + (stats.hitCount > stats.hits.length ? ' …' : '') :
        'No hit recorded on Vanargand';
      actual.title = stats.hits.map(h => 'Frame ' + h.frame + ' · ' + h.target + ' · ' + h.damage + ' damage').join('\n');
      card.append(name, power, motion, actual, life);
      row.append(card);
    }
    box.append(note, row);
  } else if (result.control) {
    const note = document.createElement('p');
    note.textContent = result.changes.length ?
      'We replayed the same inputs and trial script in mGBA with the original recipe, then with your edits.' :
      'Using the original equipment tables with the same inputs produced the same items.';
    box.append(note);
  }
  function slot(change) {
    const label = document.createElement('small');
    label.textContent = 'Slot ' + (change.slot + 1) + ' · byte offsets ' + change.offsets.join(', ');
    return label;
  }
  for (const change of result.different) {
    const row = document.createElement('div');
    row.append('Browser', describeSlot(change.port), 'mGBA', describeSlot(change.rom));
    box.append(slot(change), row);
  }
  for (const change of result.changes) {
    const row = document.createElement('div');
    row.append(describeSlot(change.original), '→', describeSlot(change.edited));
    box.append(slot(change), row);
  }
}
function show(data, pixels) {
  outcome(data.equipment);
  const { first, final, patch, differences, polls, different } = data;
  const sample = first || final;
  $('check-title').textContent = different
    ? different.toLocaleString() + ' of ' + polls.toLocaleString() + ' input reads differ'
    : 'The games agree at all ' + polls.toLocaleString() + ' input reads';
  $('wait').hidden = true;
  $('rom-shot').hidden = false;
  $('rom-shot').src = pixels.screen;
  $('pixels').textContent = pixels.count ? pixels.count.toLocaleString() + ' pixels differ in the final image' : 'Final images match pixel for pixel';
  $('see-diff').hidden = !pixels.count;
  $('highlight').checked = false;
  $('highlight').onchange = e => { $('rom-shot').src = e.target.checked ? pixels.highlight : pixels.screen; };
  $('first-diff').textContent = first ? 'Values at the first difference, input read ' + (first.index + 1).toLocaleString()
    : 'Values at the last input read';
  $('game-states').replaceChildren();
  const entries = Object.entries(labels).sort(([a], [b]) => Number(!!differences[b]) - Number(!!differences[a]));
  $('more-states').hidden = !entries.some(([key]) => !differences[key] && /^(hud|previous|life)/.test(key));
  function expand(yes) {
    $('game-states').classList.toggle('compact', !yes);
    $('more-states').textContent = yes ? 'Show fewer fields' : 'Show all ' + entries.length + ' fields';
    $('more-states').setAttribute('aria-expanded', String(yes));
  }
  expand(false);
  $('more-states').onclick = () => expand($('game-states').classList.contains('compact'));
  for (const [key, label] of entries) {
    const row = $('game-states').insertRow();
    for (const value of [label, format(key, sample.port[key]), format(key, sample.rom[key]), differences[key].toLocaleString()]) {
      row.insertCell().textContent = value;
    }
    row.classList.toggle('extra', !differences[key] && /^(hud|previous|life)/.test(key));
    row.classList.toggle('off', sample.port[key] !== sample.rom[key]);
  }
  $('digest').textContent = patch ? 'IPS · SHA-256 ' + patch : 'Original game · no script patch';
  $('check-note').textContent = 'Each game received the recorded buttons and sunlight from boot. Only the fields above and the last image are compared. Actor edits and JavaScript mods stay in the browser.';
  $('check-results').hidden = false;
}
export function createComparison({ session, execute, api }) {
  let pending = false;
  let generation = 0;
  const dialog = $('comparison');
  function reset() {
    generation++;
    pending = false;
    $('compare').disabled = false;
    $('review').hidden = true;
    dialog.close();
  }
  async function command({ display = false }) {
    if (pending) throw new Error('mGBA is already replaying this take');
    const stamp = ++generation;
    pending = true;
    $('compare').disabled = true;
    const content = storyContent(session.publication);
    const save = session.checkpoint, setup = session.setup, courses = session.courses, gear = session.project?.gear;
    try {
      if (!session.paused) await session.command({ action: 'pause' });
      const { tape, edits, frame, equipmentSample } = await session.command({ action: 'comparison' });
      const port = canvas();
      port.getContext('2d').drawImage($('screen'), 0, 0);
      $('browser-shot').src = port.toDataURL();
      $('rom-shot').hidden = true;
      $('wait').hidden = false;
      $('wait').textContent = 'Running the game…';
      $('check-place').textContent = (save || 'New game') + (setup?.story ? ' / Story project' : setup?.gear ? ' / Equipment trial' : setup ? ' / Trial ' + setup.scene + ' via ' + setup.entrance : '') + '  /  Frame ' + frame;
      $('rom-label').textContent = edits.length || courses || gear || content ? 'mGBA · patched game' : 'mGBA · original game';
      $('check-results').hidden = true;
      $('check-title').textContent = 'Replaying in mGBA…';
      $('check-note').textContent = 'Studio is running a fresh copy with the same save and inputs. You can close this window and keep playing.';
      $('review').textContent = 'Checking frame ' + frame + ' in mGBA…';
      $('review').hidden = false;
      if (display && !dialog.open) dialog.showModal();
      const result = await api('compare', { save, tape, edits, setup, courses, gear, equipmentSample, content });
      const pixels = await compareScreens(port, result.image);
      if (stamp !== generation) throw new Error('Checkpoint changed during replay');
      show(result, pixels);
      const ok = !pixels.count && !result.different && !result.equipment?.different.length;
      $('review').textContent = 'mGBA · Frame ' + frame + (ok ? ' matched' : ' differed') + ' →';
      return { ...result, frame, save, pixelsDifferent: pixels.count };
    } catch (e) {
      if (stamp === generation) {
        $('wait').textContent = 'Stopped';
        $('check-title').textContent = 'Could not replay this take';
        $('check-note').textContent = e.message;
        $('review').hidden = true;
      }
      throw e;
    } finally {
      if (stamp === generation) {
        pending = false;
        $('compare').disabled = false;
      }
    }
  }
  $('review').onclick = () => dialog.showModal();
  $('compare').onclick = () => execute({ action: 'compare', display: true });
  return { command, reset };
}
