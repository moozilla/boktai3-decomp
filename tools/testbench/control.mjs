// Command-omitted control for a staged-on-both scenario: replay the recorded
// controller movie on both engines without the staged blocks. The functions the
// staged run enters and the control does not are the ones the stage causes.
import path from 'node:path';
import { openSession } from '../../port/agent/session.mjs';
import { monitor, verifyStrict } from '../portcov/measure.mjs';

export async function commandOmittedControl(replay, portcov, functions, entries, out, timeout) {
  let observer, fault;
  const session = await openSession({
    wasm: portcov.wasm, save: replay.save, time: replay.time, solar: replay.solar, solarLog: replay.solarLog,
    movie: replay.movie, print: line => { if (line.startsWith('[fatal]')) fault ??= line; },
    onBoot: () => {
      observer = monitor(session, functions, replay.movie.length, undefined, [], undefined, undefined,
        { watch: replay.taskWatch });
    },
  });
  try {
    session.run(function* () {});
  } catch (error) {
    fault = String(error.stack || error);
  }
  if (!observer) return { status: 'error', reason: fault ?? 'The game did not boot' };
  const observations = observer.observations();
  const complete = !fault && session.frame === replay.movie.length;
  // Without the stage the polls can land on other frames; the control keeps its own.
  const rom = verifyStrict(observations, { ...replay, ticks: observations.frames, commands: [], controlOnly: true },
    entries, null, complete, path.join(out, 'without-command'), timeout);
  return { status: rom.status, through: rom.through, reason: rom.reason, fault,
    firstTicks: observer.coverage().firstTicks, task: observations.task, samples: observations.samples };
}
