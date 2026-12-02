# t77 first difference comes from the implicit EEPROM

Tags: #port #coverage #hardware #tooling

**Handoff to the ledger and movie-import owners.** Give both new-game executors the same digest-identified erased 8 KiB EEPROM before replay. Preserve the original null-save recipe and its failing result as the historical baseline. Rerun the explicit fixture before crediting any later interval.

The strict v3 comparator at `6d02d5d629` reproduced the first difference from independent boots. In scene 1470, both sampled released keys and story 1 at poll 1,631 (port frame 1,641). At poll 1,632 (frame 1,648), keys and scene still agreed. Only story differed. All polls are zero-based. The prefix is 1,649 of the original 732,906 port frames.

| Initial EEPROM on both sides | Port story | ROM story | Strict prefix, 1,633 polls |
|---|---:|---:|---|
| Implicit, recipe save absent | −1 | 0 | First difference at 1,632 |
| Explicit 8 KiB of FF | −1 | −1 | All equal |
| Same FF fixture, bytes at 0x4CA–0x4CB set to 12 34 | 4660 | 4660 | All equal |

**Independent ROM witness.** Between the two pad polls, `Save_ReadBlockWithRetries` (0822F10C) received starting blocks 17 and 146, each with destination `gGameVariables = 0203DA00` and length 1,024. The original EEPROM reader's halfword store at 08248746 wrote to story (`0203DA3C`) eight times from each slot. With implicit storage the first slot wrote FFFF each time, the second 0000 each time. The explicit marker changed only the second slot's story writes to 1234. The original `Save_ReadBlock` fills the destination before validating the checksum and length. The failed reads leave those bytes live at the next poll.

The boundary is visible even in the first slot. The low halfwords read from EEPROM blocks 63 and 64 were FFFF and 0000 with implicit storage, FFFF and FFFF with explicit erased storage. In mGBA `143adf5`, `GBASavedataInitEEPROM` allocates an anonymous 8 KiB mapping for a missing save file and fills its first 512 bytes with FF. On expansion, `_ensureEeprom` returns immediately for that anonymous mapping. The port configures and erases the entire 8 KiB. This explains the earlier stores and the poll result without a game-source change.

## Reproduce

From a ledger checkout with this control, build its local instrumentation and run the shortened prefix. The second command independently samples the port's RAM and runs mGBA with instruction probes and raw tick dumps for all three inputs. Each process boots from scratch at RTC 2025-11-13 12:00 UTC, lux 232. The marker is a diagnostic staged fixture.

```sh
build/venv/bin/python tools/portcov/rebuild.py -j1 --fresh --only '^auto/t77$' --through-tick 1632
node tools/portcov/tests/t77_eeprom.mjs build/port/game/game-blocks.wasm
```

Private captures and generated batteries are under `build/portcov/t77-eeprom/`. To rerun the strict comparator on the two generated fixtures from the same ledger checkout:

```sh
PYTHONPATH=tools/portcov build/venv/bin/python - <<'CHECK'
import json, subprocess
from pathlib import Path
from rebuild import movie_prefix

movie = json.loads(Path('tools/portcov/recipes/t77.json').read_text())
recipe = movie_prefix(dict(id='t77', kind='movie', movie=movie), 1632)
recipe['portcov'] = dict(wasm='build/port/game/game-blocks.wasm',
                         functions='build/portcov/functions.json',
                         trace='build/port/game/trace-blocks.json')
for mode in ('erased', 'marker'):
    folder = Path('build/portcov/t77-eeprom') / mode
    recipe['save'] = str(folder / 'input.sav')
    subprocess.run(['node', 'tools/portcov/run.mjs', 'run', folder / 'strict'],
                   input=json.dumps(recipe), text=True, check=True)
    result = json.loads((folder / 'strict/measurement.json').read_text())['rom']
    assert (result['status'], result['through']) == ('match', 1632), result
CHECK
```

To locate the two ROM routines and verify the cartridge implementation separately:

```sh
arm-none-eabi-objdump -d --start-address=0x0824873c --stop-address=0x08248756 build/boktai3.elf
rg -n 'GBASavedataInitEEPROM|_ensureEeprom|GBA_SIZE_EEPROM512' ~/git/mgba/src/gba/savedata.c
rg -n 'hw_save_configure|0xff' port/hw/cartridge.c port/game/game.c
```

| Input or executable | SHA-256 used |
|---|---|
| baserom.gba | `0b170fc99def2ca5bdebbfd642327e135304adba1e3e0bfd5d66cdd298adb90f` |
| t77.json | `036ef682223c2019c17d1bd8246c13025c55a551a780ca240f189106283e4177` |
| game-blocks.wasm | `7fe00ad925871ed6530ceeba2cca33ad777f006ef6bc56d883be72272aacec98` |
| harness | `9f3d562d2301e96bde0bba6be18414d3e8254f0d942bd010396f2decd3279ec6` |
| libmgba.0.11.dylib | `c32d94b85a9a69f3b6bcbb68646dee03b5bf1b1add407aeb2ba8bab12af88e4c` |
| erased battery | `7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f` |
| marker battery | `0b6441c2a1f18d570c09d29fafed14399e93b141bc4f1fe77e762df7a9d91c5d` |

## Full erased-battery replay

The movie lane's completed v3 run took 20.517 minutes for all 732,906 frames.
The ROM and port projection files match byte-for-byte across 71,650,176 bytes.
They contain 732,878 complete input polls. The last one (732,877) records
scene 3588, story 82, the declared Hresvelgr room outcome. The explicit battery
therefore resolves the original split through the end of this movie.

To check the retained movie-lane evidence from the worker root:

```sh
run=../cx-n-cov3/build/lane3/v3/replay/t77-erased-full-outcome
cmp "$run/rom/portcov-expected.bin" "$run/rom/portcov-v3.bin"
rg '^portcov-v3 complete' "$run/rom/harness.log"
build/venv/bin/python - "$run/rom/portcov-v3.bin" <<'PY'
import struct, sys
from pathlib import Path
samples = Path(sys.argv[1]).read_bytes()
offset = polls = 0
while offset < len(samples):
    assert offset + 24 <= len(samples)
    last = offset
    rooms, actors, bosses = samples[offset + 19:offset + 22]
    assert rooms <= 20 and actors <= 64 and bosses <= 16
    offset += 24 + 48 * (rooms + actors + bosses)
    polls += 1
assert offset == len(samples) == 71650176 and polls == 732878
assert struct.unpack_from('<Ih', samples, last) == (3588, 82)
PY
```
