# Solar Smith forging timing tutorial

Tags: #port #coverage #forging #tutorial #verification

The [controller movie](../tools/portcov/recipes/forging-2129-timing-tutorial.json)
continues checkpoint 0066, selects Solar Smith from the San Miguel map,
and reads the first sign in scene 2126. It selects **Method** to open
the tutorial in scene 2129 and uses A to advance the prompts. The
tutorial generates the demonstration presses internally.

| Input poll | Demonstration | Signed offset from target | Grade | Running score |
| ---: | --- | ---: | --- | ---: |
| 3890 | Late | 312 | Close | 3 |
| 3952 | Early | 1104 | Miss | 3 |
| 4233 | Accurate | 48 | Precise | 8 |
| 4304 | Accurate | 48 | Precise | 13 |
| 4375 | Accurate | 48 | Precise | 18 |

The [observer](../tools/portcov/conformance/forging-tutorial.mjs)
checks the scoring routine's ROM grade and total stores, links each
press to the tutorial step that generated it, and requires the same
tutorial task to show the press marker. It closes after the fifth
marker on both engines.

Omitting A at poll 3826 delays the next demonstration window by 24
polls. Both engines then show the first late grade at 3914 and have
only four markers by the closing poll. The observer rejects the
shifted timing.

Run `node tools/portcov/conformance/verify.mjs '^forging-2129-'`.
