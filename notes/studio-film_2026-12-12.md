# Playing from a picture in a cartridge recording

Tags: Studio, mGBA, Wasm, replay, 08219B24, 6269, 2799, 6165, 0821AD08

In the north route of *The Missing Letter*, pause the recording at
2 minutes 1.65 seconds. The bike is travelling on the lower path. The recording
holds L and R while steering up. Release both shoulder buttons and
steer up by hand. This tests an input change. To change the actual
route, return to the earlier fork described below.

## How to repeat it

Build the [episode](../tools/showcase/letter/README.md) and use the
[command in the Studio guide](../tools/studio/play/README.md#take-over-from-a-movie)
with 1,258 reads of lead-in and a 156-read tail. The first number is
the cut from power-on, not elapsed video frames. For a paired tab use

```json
{"key":"letter-north","seconds":121.65}
```

with `studio_open_project`, then call `studio_play` with

```json
{"action":"step","steps":[{"keys":"up","frames":29}],"fast":true}
```

`studio_compare` should show 8,269 controller reads, zero mismatches
and zero different final pixels. The test also passed using physical
keyboard events in the browser (hold duration can vary). Next try
`{"key":"letter-north","at":1520,"discard":true}` on the same tab.
In Motion, move the letter's destination for the move at tick 197
from (178, 80) to (155, 38). Only 264 game frames need to be replayed.
The letter jumps above the prompt instead of running under it.

## Taking the other gate

In the north movie choose **Choose a gate** and **Take control**. Keep
a frame here. Both routes share the same 4,742 reads through this point,
in scene 2803 at (1408, 2232) with 41 life. The warmed switch from the
movie to this frame took 136 ms in one run.

* Up + Right for 156 reads, then wait 60. At input 4,958 you are in
  6165 at (1280, 1280) with 100 life. Vanargand faces you.
* Restore the saved frame. Down + Left for 126 reads, wait 85, walk up
  for 12, A for four and wait 171. At input 5,140 you are talking to
  Coach in 2201 at (1222, 966) with the original 41 life.

Independent runs from power-on used the identical IPS for both results.
They agreed on all sampled fields at every read and on every final pixel.
The second route was taken directly from the first movie's frame, without
opening the south project. Changing the exit also skips the encounter's
life adjustment.

## Finding the input to replay

The probe sees a call at 08219B24 in the emulator frame that contains it.
Picture zero uses the frame counter at recording start. At the native
262144/4389 Hz, 121.65 seconds falls on zero-based picture 7,265.
Counting only polls *before* this frame consistently put the bike one
picture behind. Count through this frame. The answer is input **8,240**.
Assuming a read on every picture would yield 1,258 + 7,265 + 1 = 8,524.

To calibrate this, compare six consecutive Wasm screens at each of
18 positions against decoded mGBA video from the same inputs.
For each input, compare its 240 × 160 RGB image to the movie picture
and to the three neighbours on each side. Mean absolute error over
all channels fell from 10.85 to 3.30 on a 0–255 scale when the current
read was included. Compression and chroma subsampling remain. Static
frames often tie. The actual pixel test uses the raw games.
A held picture during a room load can have no new input. The movie
links to the most recent input there. A browser may also display
a different number of VBlanks during that load.

## Getting back into the game

On a fresh movie URL the pausing point, script changes, controller
log, text, attribution and audio state are part of the running
project. The port can play ahead while the film is visible and keep
a private frame about every 240 reads. Opening the movie on top of
an edited project instead offers a separate tab. There is no transfer
of an emulator memory dump between runtimes.

The game never reads the host framebuffer. During fast playback it can
skip painting between 12-frame rewind samples, leaving the CPU, sound
driver, input reads and interrupts running. A pause request between
samples waits for one newly painted picture. In four interruptions
during the opening, a fresh seek matched both the paused screen and
the previous rewind sample. At ordinary playback speed every picture
is still drawn. During private preparation the normal rewind store
is left alone. If the separate 32 MiB page budget fills, use the
latest earlier key and run the remaining game ticks.

Local measurements on one machine with other work running, in seconds

| Action | Elapsed |
|---|---:|
| From the ready point to the race, draw every frame (median of three) | 10.95 |
| Same seek, draw rewind samples and the handoff (median of three) | 5.03 |
| Prepare the entire north movie in the background, 40 private frames | 3.25 |
| Click Take control at the race after preparation, including UI refresh | 0.27 |

The first two exclude opening the project. All three test stops at
8,240, 9,900 and 10,795 reads produced identical PNGs across these
runs. The warmed race pickup also had the same digest. Jumping to
4,958 in the boss fight and to 2,485 in the separate sun-bridge
project gave zero differences in the corresponding mGBA controls.
Cancelling during preparation returned to input 1,292 on the first
screen. A timestamp identifies a specific cut and local battery.
Regenerate both index and movie when rebuilding either input.
