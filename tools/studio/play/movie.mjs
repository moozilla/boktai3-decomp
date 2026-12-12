// A movie frame may cover a repeat picture. Never infer input counts from seconds alone.
export function pollAt(movie, frame) {
  const rows = movie.runs;
  frame = Math.max(0, Math.min(movie.frames - 1, Math.floor(frame)));
  let lo = 0, hi = rows.length;
  while (hi - lo > 1) {
    const mid = (hi + lo) >> 1;
    if (rows[mid][0] <= frame) lo = mid;
    else hi = mid;
  }
  return rows[lo][1] + frame - rows[lo][0];
}

export function frameAt(movie, poll) {
  let lo = 0, hi = movie.frames;
  while (lo < hi) {
    const mid = (lo + hi) >> 1;
    if (pollAt(movie, mid) < poll) lo = mid + 1;
    else hi = mid;
  }
  return Math.min(lo, movie.frames - 1);
}

export function movieLink(base, movie, frame) {
  const at = pollAt(movie, frame);
  if (at < movie.ready || at > movie.total) return null;
  const u = new URL('/play', base);
  u.searchParams.set('local', movie.key);
  u.searchParams.set('at', at);
  u.searchParams.set('take', movie.stamp);
  return u.href;
}

export function requestedPoll(params, tape, stamp) {
  if (params.at === undefined) return null;
  if (params.take !== undefined && (!stamp || stamp !== params.take))
    throw new Error('This recording has changed. Open its latest movie instead.');
  const n = params.at;
  if (!tape.steps || !Number.isInteger(n) || n < (tape.ready ?? 0) ||
      n > tape.steps.reduce((sum, step) => sum + step.frames, 0))
    throw new Error('Choose an input within this recording.');
  return n;
}

export function moviePoint(movie, seconds) {
  const frame = Math.floor(seconds * movie.hz[0] / movie.hz[1]);
  if (!Number.isFinite(seconds) || seconds < 0 || frame >= movie.frames)
    throw new Error('Choose a time in seconds inside this movie.');
  const at = pollAt(movie, frame);
  if (at < movie.ready || at > movie.total)
    throw new Error('This picture is outside the playable part of the movie.');
  return { seconds, picture: frame, at };
}

export async function recording(item) {
  if (!item?.movie) throw new Error('Record the local project in mGBA first.');
  const res = await fetch('/play/movie/' + item.key + '.json', { cache: 'no-store' });
  if (!res.ok) throw new Error('Project changed. Record the movie again.');
  const movie = await res.json();
  if (movie.stamp !== item.movie) throw new Error('Reopen the local project first.');
  return movie;
}

export function createMovie({ run, pause }) {
  const $ = id => document.getElementById(id);
  const dialog = $('theater'), video = $('film'), jump = $('film-jump');
  let current, movie, frameRate, presented, pending;
  const chapters = $('film-chapters');

  function update(frame) {
    if (!movie) return;
    const pos = pollAt(movie, frame);
    const url = movieLink(location.href, movie, frame);
    const line = $('film-at');
    line.textContent = url ? 'Input ' + pos.toLocaleString('en-US') :
      pos < movie.ready ? 'Before control' : 'End of inputs';
    if (url) jump.href = url;
    else jump.removeAttribute('href');
    jump.setAttribute('aria-disabled', String(!url));
    for (const btn of chapters.children) {
      btn.setAttribute('aria-current', String(+btn.dataset.at <= pos &&
        (!btn.nextElementSibling || +btn.nextElementSibling.dataset.at > pos)));
    }
  }
  function refresh() {
    if (!movie) return;
    const at = video.currentTime * frameRate;
    update(presented != null && Math.abs(presented - at) < 1.1 ? presented : Math.floor(at + .00001));
  }
  function draw(_, metadata) {
    if (!dialog.open) return;
    presented = Math.round(metadata.mediaTime * frameRate);
    update(presented);
    pending = video.requestVideoFrameCallback(draw);
  }
  function seek(n) {
    video.pause();
    presented = null;
    video.currentTime = (Math.max(0, Math.min(movie.frames - 1, n)) + .25) / frameRate;
    refresh();
  }
  dialog.addEventListener('close', () => {
    video.pause();
    if (pending != null) video.cancelVideoFrameCallback?.(pending);
    video.removeAttribute('src');
    video.load();
    movie = presented = null;
  });
  $('film-close').onclick = () => dialog.close();
  jump.onclick = e => { if (!jump.hasAttribute('href')) e.preventDefault(); else video.pause(); };
  for (const [id, by] of [['film-back', -1], ['film-next', 1]]) {
    $(id).onclick = () => seek(Math.floor(video.currentTime * frameRate) + by);
  }
  for (const hook of ['timeupdate', 'seeked', 'pause']) video.addEventListener(hook, refresh);
  video.onseeking = () => { presented = null; };
  video.onerror = () => { if (dialog.open) $('film-at').textContent = 'Cannot load movie'; };

  async function open() {
    const item = current;
    await pause();
    const index = await recording(item);
    if (item !== current) throw new Error('Reopen the local project first.');
    movie = index;
    frameRate = movie.hz[0] / movie.hz[1];
    $('film-title').textContent = item.title;
    chapters.replaceChildren();
    for (const row of movie.chapters) {
      const f = frameAt(movie, row.at);
      if (pollAt(movie, f) !== row.at) continue;
      const t = Math.floor(f / frameRate), button = document.createElement('button');
      const code = document.createElement('span');
      code.textContent = Math.floor(t / 60) + ':' + String(t % 60).padStart(2, '0');
      button.append(code, row.name);
      button.dataset.at = row.at;
      button.onclick = () => seek(f);
      chapters.append(button);
    }
    video.src = '/play/movie/' + item.key + '.mp4';
    update(0);
    dialog.showModal();
    pending = video.requestVideoFrameCallback?.(draw);
  }
  $('watch-movie').onclick = run(open);
  return {
    set(item) {
      if (dialog.open) dialog.close();
      current = item;
      $('watch-movie').hidden = !item?.movie;
    },
    open,
  };
}
