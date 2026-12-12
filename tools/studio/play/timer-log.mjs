// Keep the port's recording format in one place. The worker uses the same
// flat arrays as a headless movie, without a Node dependency in the browser.
import fs from 'node:fs';
import { HARNESS_LINE, parseLog, scheduleFrom } from '../../portcov/solar_log.mjs';

const [file, length] = process.argv.slice(2);
if (!file) console.log(HARNESS_LINE);
else {
  const log = parseLog(fs.readFileSync(file, 'ascii'));
  if (log.end?.polls !== Number(length) || log.end?.syncs !== log.syncs.length ||
      log.end?.nested !== log.nested.length) throw new Error('Incomplete timer log');
  console.log(JSON.stringify(scheduleFrom(log)));
}
