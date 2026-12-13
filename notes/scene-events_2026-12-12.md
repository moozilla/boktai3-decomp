# Scene starts that do not come from a door

Tags: GCL, Studio, 1001, 2824, 6212, 5279, 6360, 4217, 08E08F01, 08E5595B, 08DDED8C, 08E5820A, 08002234

The room walker lists 512 scenes. Four had no starting point. A second
pass over the script's literal arrival triples, including registered
callbacks, found three more destinations with an entrance number.
Two fill gaps. One goes to a familiar room with no player. The two
remaining starts depend on game state. The editor treats those as
events. None of the five is offered as a new spawn for door edits.

## Cutaways

* At story 28, 2825 installs 2829 as the next script. The immediate
  transition at 08E090D1 takes the player from the Sealed Prison to
  2824 at entrance 52, stage 26. The picture scrolls separately on
  two layers. In 1708 the background starts at horizontal drift 16,
  then moves 0.3 units per tick. 1709 moves the foreground from −234
  toward −396 with a variable step. The late text at 1986 is Sabata's
  farewell. Procedure 1711 fades out to 2830, returning to 2823 at 60.
* In 6213 the cases for story 88 through 91 install 6220. This enters
  6212 at entrance 52 of stage 516. In 1713, text 1990 is Trinity's
  account of the Dark Era. 1714 slides the palettes across 720 frames.
  1716 closes and waits 60 frames, then 6221 returns to 6211 at 62.
* Both use 883. Command 33AA enters the C queue at 08002234, with
  type 6 replacing driftX and driftY in the layer record. Flag 128
  adds them to the camera coordinates. The script coordinates for
  the farewell are in tenths. The step and position bindings are
  limited to their scripts. In particular r700 byte 136 is reused
  by 5959 and 5960 for a different dialogue.
* 5338 installs 5340 in room 5337. 5340 selects 5279 at 59 on stage
  339. Procedure 5280 has paths for 57 and 58 and a default door
  at 92. There is no matching player placement at 59. The HUD appears
  over black. It is useful to inspect this destination. Whether a
  normal playthrough ever calls this particular continuation is open.

## Dark Loan penalty

Starting 1001 as a standalone room produced a black screen in both
engines even after 432 more inputs. The dialogue needs the managers
of its calling scene. The trial now uses the established Dark Loan
room 4217 at 7. It reuses the selected save's balances. With assistance
the trial sets up a loan from 2005-06-03, a balance of 35,000 and
suppresses competing mission and clock events. The picker lists
each adjustment. Only temporary battery bytes change.

4217 calls 872. Its event selector 871 uses 982 to check the clock
and 984 to attempt repayment from the bank and carried Soll. A loan
more than three days late with a nonzero shortfall leaves state 64.
Event four then calls 1001. During a trial from the test save the game
entered 1001 on frame 1414. The current room ID correctly stayed 4217.
With other clock, story, mission, balance or script settings this event
can be skipped. Check the caller indication and the actual dialogue.

## Bike prize

6354 loads 6360 after results. For a direct event the trial keeps
the saved appearance field and last course. Procedure 6363 initializes
eleven prize IDs. Rank zero means S. For index six, category two
tests a tire in the second word of unlockedBikeParts. For every other
supported index, category five tests unlockedBikeColors. The optional
setup sets the last course's rank to zero and clears only its prize
bit. From the test save this produced the Django Red paint message.
With assistance off the test save had already claimed that color,
so the game went straight to its sunlight warning.

## Reproduce

Run the following with a built port and mGBA harness.

```sh
build/venv/bin/python tests/tools/test_studio_rooms.py
build/venv/bin/python tools/studio/play/survey.py --rom --each --scenes 1001 2824 5279 6212 6360
```

Alternatively, open Studio and choose **Room**, then search for
a scene number. Choose **Test save**. Try **Adjust trial copy** on and
off for 1001 and 6360. In a paired tab, use `studio_stage` with
`{"scene":1001,"save":"ShinBok2.sav"}`. Check `invoked` and use
`studio_compare`, then `studio_return`.

Both cutaways, the Dark Castle continuation and the bike result agreed
with an independent run from power-on through all 1,689 input reads.
The loan event agreed through 2,121 reads. Each comparison also checked
all 38,400 final pixels. Returning restored the original boss frame
after every trial.
