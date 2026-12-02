# Sabata's sunlit lunge

Tags: #tooling #port #coverage #sabata

Bank 0033 starts in scene 4233 with Sabata at 1,612 HP. The pilot circles
east and returns to the north end of the sunlit lane. Stay until
`Sabata_UpdateLungeApproach` commits, then move west across the lunge.
`Sabata_ApplyPendingDamage` deals the sun level times five when its
exposure and hitstun checks allow it. Sabata loses 50 HP while Django
keeps 280/280 life.

The western trial backed into the north terrain boundary and took two
20-life Dark Spin hits. The kept route steps sideways on open ground.
It uses zero attacks and zero healing items, with zero measured attack
overlap in 576 fight frames. All 576 input polls agree on the original
ROM, including Sabata's health. The fresh port replay enters 1,217
functions. The take covers the lunge and sunlight reaction.

Run the [Sabata recipe](../tools/pilot/segments/sabata-sunlit-lunge.mjs).
Its movie and coverage recipe are generated under
`build/pilot/sabata-sunlit-lunge/`, with a captioned clip under
`build/pilot/video/`.
