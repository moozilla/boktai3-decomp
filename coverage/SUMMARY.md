# Source port coverage

Tags: #port #coverage #tooling

- **Entered on the port:** 75.50% (8,608 / 11,401) of the function symbol inventory.
- **Entered with ROM agreement:** 74.83% (8,531 / 11,401) of the function symbol inventory.

The C progress inventory is 74.14% (8,756 / 11,810) entered and 73.47% (8,677 / 11,810) entered with agreement. The ledger includes all 11,835 unique addresses from the two inventories.

52 shim or replacement trace IDs ran. Their evidence is listed in [trace.tsv](trace.tsv).

Strict agreement requires a completed `portcov-v3` interval, equality at every input poll, a reviewed closing observation that both engines satisfy at the final poll (a movie `outcome`, a bank `expectedOutcome`, a `stageWitness` with its command-omitted control, or a targeted `*V1` observer), a battery both engines load from the same bytes, and entry of the original body on each executor before the closing observation. The ledger retains the shortest passing witness per function, measured in input polls, preferring ordinary play.

## Evidence by kind

C progress inventory. The first three rows partition the entered functions. A staged witness later reached by ordinary play moves to the first row.

| Evidence | Unique addresses | Change vs the previous committed ledger |
|---|---:|---:|
| Strict agreement in ordinary play | 63.18% (7,461 / 11,810) | +0.77 pp |
| Additional strict agreement, staged on both engines | 10.30% (1,216 / 11,810) | +1.33 pp |
| Entered on the port only, no strict agreement | 0.67% (79 / 11,810) | -0.02 pp |
| **Entered on the port, all kinds** | 74.14% (8,756 / 11,810) | +2.08 pp |

Equality alone, the rule before reviewed outcomes were required, would credit 73.56% (8,688 / 11,810). The difference comes from strict intervals without a reviewed closing observation or with an implicit battery; see "Uncredited strict intervals".

## Distance to done

The C progress inventory is a fixed total of 11,810 functions. Each is in exactly one row. Done means every function agreed; 3,133 (26.53%) are not agreed yet, 3,054 of them never entered on the port. Frontier classes are from [FRONTIER.md](FRONTIER.md).

| Status | Functions | Share |
|---|---:|---:|
| Agreed in ordinary play | 7,461 | 63.18% |
| Agreed, staged on both engines only | 1,216 | 10.30% |
| Entered on the port, no agreement yet | 79 | 0.67% |
| Not entered: needs real play | 1,377 | 11.66% |
| Not entered: never called | 750 | 6.35% |
| Not entered: near a save | 474 | 4.01% |
| Not entered: needs a peer or hardware | 352 | 2.98% |
| Not entered: stageable | 101 | 0.86% |
| **Total** | 11,810 | 100.00% |

| Inventory | Baseline entered | Strict entered | Baseline with agreement | Strict with agreement |
|---|---:|---:|---:|---:|
| Function symbols | 59.35% (6,756 / 11,384) | 75.50% (8,608 / 11,401) | 41.33% (4,705 / 11,384) | 74.83% (8,531 / 11,401) |
| C progress | 57.98% (6,847 / 11,810) | 74.14% (8,756 / 11,810) | 40.25% (4,753 / 11,810) | 73.47% (8,677 / 11,810) |

**Under half their blocks run:** 271 entered functions. This counts pre-optimization LLVM IR blocks across the whole port run union.

| Category | Functions | Entered | With ROM agreement |
|---|---:|---:|---:|
| Intentional assembly | 25 | 0.00% (0 / 25) | 0.00% (0 / 25) |
| Engine core | 968 | 79.24% (767 / 968) | 79.13% (766 / 968) |
| Effects and presentation | 1,558 | 73.30% (1,142 / 1,558) | 72.79% (1,134 / 1,558) |
| Field objects and hazards | 1,046 | 80.21% (839 / 1,046) | 79.92% (836 / 1,046) |
| Menus, HUD and dialogue | 2,016 | 83.48% (1,683 / 2,016) | 82.89% (1,671 / 2,016) |
| Minigames | 122 | 93.44% (114 / 122) | 93.44% (114 / 122) |
| Scene actors and NPCs | 1,982 | 76.99% (1,526 / 1,982) | 76.29% (1,512 / 1,982) |
| Link and wireless | 622 | 35.53% (221 / 622) | 33.44% (208 / 622) |
| Monsters | 1,501 | 80.48% (1,208 / 1,501) | 78.81% (1,183 / 1,501) |
| Player | 736 | 58.02% (427 / 736) | 58.02% (427 / 736) |
| Bosses | 717 | 74.76% (536 / 717) | 74.76% (536 / 717) |
| Hardware, time and save | 244 | 81.56% (199 / 244) | 80.74% (197 / 244) |
| Libraries | 298 | 31.54% (94 / 298) | 31.21% (93 / 298) |

## Coverage by recipe set

Counts are cumulative on the C progress inventory.

| Recipe set | Entered | Gain | With ROM agreement | Gain |
|---|---:|---:|---:|---:|
| Testbench | 39.51% (4,666 / 11,810) | +39.51 pp | 0.00% (0 / 11,810) | +0.00 pp |
| Also checkpoint and bank movies | 43.34% (5,118 / 11,810) | +3.83 pp | 0.00% (0 / 11,810) | +0.00 pp |
| Also archived Autopilot | 73.99% (8,738 / 11,810) | +30.65 pp | 72.79% (8,597 / 11,810) | +72.79 pp |

969 replays. ROM evidence: 1 different, 759 match, 193 port-only, 16 unavailable.

- `auto/t77-implicit-intro-control` first differs at tick 1632, port frame 1648, in story (port `-1`, expected `0`).

## Uncredited strict intervals

590 strict intervals earn credit. Others that agree at every poll earn none: 13 control: outcome also holds in the load-only control (no input after the load), 155 no reviewed outcome, 1 outcome read as not about the credited play: On main the port does not reach the recorded poll count (32,123 of 35,691), so no strict interval; the outcome (reload after reset) also does not check the unlock..

| Recipe | Evidence | Port result | Trace IDs | ROM result | Agrees through tick | Credit |
|---|---|---|---:|---|---:|---|
| `actor/01A2` | port-only | pass | 1119 | port-only | — | — |
| `actor/0314` | port-only | pass | 1098 | port-only | — | — |
| `actor/056E` | port-only | pass | 1092 | port-only | — | — |
| `actor/05A5` | port-only | pass | 1342 | port-only | — | — |
| `actor/0866` | port-only | pass | 1087 | port-only | — | — |
| `actor/0AC7` | port-only | pass | 1246 | port-only | — | — |
| `actor/0B50` | port-only | pass | 1120 | port-only | — | — |
| `actor/0BFE` | port-only | hang | 0 | unavailable | — | — |
| `actor/0E37` | port-only | pass | 1087 | port-only | — | — |
| `actor/0F87` | port-only | pass | 1108 | port-only | — | — |
| `actor/12C4` | port-only | pass | 1092 | port-only | — | — |
| `actor/1488` | port-only | pass | 1146 | port-only | — | — |
| `actor/15DE` | port-only | pass | 1087 | port-only | — | — |
| `actor/162E` | port-only | pass | 1116 | port-only | — | — |
| `actor/1744` | port-only | pass | 1202 | port-only | — | — |
| `actor/1745` | port-only | pass | 1211 | port-only | — | — |
| `actor/1909` | port-only | pass | 1093 | port-only | — | — |
| `actor/1C82` | port-only | pass | 1090 | port-only | — | — |
| `actor/1E93` | port-only | pass | 1311 | port-only | — | — |
| `actor/2388` | port-only | pass | 1114 | port-only | — | — |
| `actor/2687` | port-only | pass | 1097 | port-only | — | — |
| `actor/2734` | port-only | pass | 1087 | port-only | — | — |
| `actor/286F` | port-only | pass | 1093 | port-only | — | — |
| `actor/287D` | port-only | pass | 1126 | port-only | — | — |
| `actor/28CB` | port-only | pass | 1110 | port-only | — | — |
| `actor/2B8C` | port-only | pass | 1240 | port-only | — | — |
| `actor/2C8A` | port-only | pass | 1108 | port-only | — | — |
| `actor/2D30` | port-only | pass | 1298 | port-only | — | — |
| `actor/2FA5` | port-only | pass | 1092 | port-only | — | — |
| `actor/30AC` | port-only | pass | 1142 | port-only | — | — |
| `actor/33FF` | port-only | pass | 1150 | port-only | — | — |
| `actor/34EA` | port-only | pass | 1138 | port-only | — | — |
| `actor/377D` | port-only | pass | 1097 | port-only | — | — |
| `actor/382F` | port-only | pass | 1090 | port-only | — | — |
| `actor/3960` | port-only | pass | 1147 | port-only | — | — |
| `actor/3A31` | port-only | hang | 0 | unavailable | — | — |
| `actor/3C9F` | port-only | pass | 1244 | port-only | — | — |
| `actor/3D38` | port-only | pass | 1138 | port-only | — | — |
| `actor/3D64` | port-only | pass | 1095 | port-only | — | — |
| `actor/3D91` | port-only | pass | 1090 | port-only | — | — |
| `actor/3DB0` | port-only | pass | 1093 | port-only | — | — |
| `actor/3DF7` | port-only | pass | 1119 | port-only | — | — |
| `actor/3F74` | port-only | pass | 1115 | port-only | — | — |
| `actor/3F99` | port-only | pass | 1254 | port-only | — | — |
| `actor/4063` | port-only | pass | 1168 | port-only | — | — |
| `actor/4383` | port-only | pass | 1094 | port-only | — | — |
| `actor/44BC` | port-only | pass | 1203 | port-only | — | — |
| `actor/472E` | port-only | pass | 1087 | port-only | — | — |
| `actor/4759` | port-only | pass | 1093 | port-only | — | — |
| `actor/4963` | port-only | pass | 1091 | port-only | — | — |
| `actor/4CD8` | port-only | pass | 1164 | port-only | — | — |
| `actor/4D4D` | port-only | pass | 1098 | port-only | — | — |
| `actor/4DDF` | port-only | pass | 1105 | port-only | — | — |
| `actor/4E69` | port-only | pass | 1087 | port-only | — | — |
| `actor/5153` | port-only | pass | 1160 | port-only | — | — |
| `actor/52BF` | port-only | pass | 1133 | port-only | — | — |
| `actor/55C2` | port-only | pass | 1090 | port-only | — | — |
| `actor/55E9` | port-only | pass | 1090 | port-only | — | — |
| `actor/5734` | port-only | pass | 1097 | port-only | — | — |
| `actor/5856` | port-only | pass | 1131 | port-only | — | — |
| `actor/5941` | port-only | pass | 1087 | port-only | — | — |
| `actor/5CBB` | port-only | hang | 0 | unavailable | — | — |
| `actor/6273` | port-only | pass | 1087 | port-only | — | — |
| `actor/62C5` | port-only | pass | 1097 | port-only | — | — |
| `actor/648F` | port-only | hang | 0 | unavailable | — | — |
| `actor/680E` | port-only | pass | 1232 | port-only | — | — |
| `actor/6913` | port-only | pass | 1235 | port-only | — | — |
| `actor/6A37` | port-only | pass | 1140 | port-only | — | — |
| `actor/70B6` | port-only | pass | 1177 | port-only | — | — |
| `actor/71BA` | port-only | pass | 1088 | port-only | — | — |
| `actor/723E` | port-only | pass | 1096 | port-only | — | — |
| `actor/7314` | port-only | pass | 1098 | port-only | — | — |
| `actor/73FE` | port-only | pass | 1095 | port-only | — | — |
| `actor/778B` | port-only | pass | 1094 | port-only | — | — |
| `actor/794C` | port-only | pass | 1087 | port-only | — | — |
| `actor/7BBC` | port-only | pass | 1091 | port-only | — | — |
| `actor/7C56` | port-only | pass | 1305 | port-only | — | — |
| `actor/7C62` | port-only | pass | 1093 | port-only | — | — |
| `actor/7CA2` | port-only | pass | 1151 | port-only | — | — |
| `actor/7F5E` | play | pass | 741 | match | 2296 | no reviewed outcome |
| `actor/80E2` | port-only | pass | 1133 | port-only | — | — |
| `actor/8192` | port-only | pass | 1093 | port-only | — | — |
| `actor/82B7` | port-only | pass | 1091 | port-only | — | — |
| `actor/8337` | port-only | pass | 1154 | port-only | — | — |
| `actor/84CF` | port-only | pass | 1131 | port-only | — | — |
| `actor/87E4` | port-only | pass | 1241 | port-only | — | — |
| `actor/8EA3` | port-only | pass | 1137 | port-only | — | — |
| `actor/8ECD` | port-only | pass | 1105 | port-only | — | — |
| `actor/8FCC` | port-only | pass | 1090 | port-only | — | — |
| `actor/9053` | port-only | pass | 1094 | port-only | — | — |
| `actor/9066` | port-only | pass | 1095 | port-only | — | — |
| `actor/917F` | port-only | pass | 1140 | port-only | — | — |
| `actor/9284` | port-only | pass | 1133 | port-only | — | — |
| `actor/92BE` | port-only | pass | 1092 | port-only | — | — |
| `actor/9519` | port-only | pass | 1123 | port-only | — | — |
| `actor/9531` | port-only | pass | 1091 | port-only | — | — |
| `actor/95A8` | port-only | pass | 1092 | port-only | — | — |
| `actor/95F8` | port-only | pass | 1093 | port-only | — | — |
| `actor/96CD` | port-only | hang | 0 | unavailable | — | — |
| `actor/975E` | port-only | pass | 1100 | port-only | — | — |
| `actor/98CB` | port-only | pass | 1103 | port-only | — | — |
| `actor/98EC` | port-only | pass | 1347 | port-only | — | — |
| `actor/99CA` | port-only | pass | 1096 | port-only | — | — |
| `actor/9C24` | port-only | pass | 1097 | port-only | — | — |
| `actor/9CC2` | port-only | pass | 1091 | port-only | — | — |
| `actor/9E8D` | port-only | pass | 1221 | port-only | — | — |
| `actor/A046` | port-only | pass | 1134 | port-only | — | — |
| `actor/A2DB` | port-only | pass | 1133 | port-only | — | — |
| `actor/A4FC` | port-only | pass | 1126 | port-only | — | — |
| `actor/A628` | port-only | pass | 1095 | port-only | — | — |
| `actor/A67B` | port-only | hang | 0 | unavailable | — | — |
| `actor/A8CB` | port-only | pass | 1137 | port-only | — | — |
| `actor/A8F1` | port-only | pass | 1095 | port-only | — | — |
| `actor/AB8E` | play | pass | 1091 | match | 2296 | no reviewed outcome |
| `actor/ACE3` | port-only | pass | 1091 | port-only | — | — |
| `actor/AD03` | port-only | pass | 1284 | port-only | — | — |
| `actor/AEB2` | port-only | pass | 1091 | port-only | — | — |
| `actor/AF33` | port-only | pass | 1097 | port-only | — | — |
| `actor/B06E` | port-only | pass | 1124 | port-only | — | — |
| `actor/B0BC` | port-only | hang | 0 | unavailable | — | — |
| `actor/B164` | port-only | pass | 1087 | port-only | — | — |
| `actor/B3D1` | port-only | pass | 1102 | port-only | — | — |
| `actor/B426` | port-only | pass | 1204 | port-only | — | — |
| `actor/B4B4` | port-only | pass | 1087 | port-only | — | — |
| `actor/B639` | port-only | pass | 1087 | port-only | — | — |
| `actor/B87B` | port-only | pass | 1117 | port-only | — | — |
| `actor/BB34` | port-only | pass | 1136 | port-only | — | — |
| `actor/BCD2` | port-only | pass | 1091 | port-only | — | — |
| `actor/BD3D` | port-only | pass | 1130 | port-only | — | — |
| `actor/BEF5` | port-only | pass | 1243 | port-only | — | — |
| `actor/C077` | port-only | pass | 1314 | port-only | — | — |
| `actor/C0B0` | port-only | pass | 1087 | port-only | — | — |
| `actor/C281` | port-only | pass | 1213 | port-only | — | — |
| `actor/C3BC` | port-only | pass | 1223 | port-only | — | — |
| `actor/C419` | port-only | pass | 1090 | port-only | — | — |
| `actor/C438` | port-only | pass | 1091 | port-only | — | — |
| `actor/C52A` | port-only | pass | 1099 | port-only | — | — |
| `actor/C60F` | port-only | pass | 1090 | port-only | — | — |
| `actor/C946` | port-only | pass | 1098 | port-only | — | — |
| `actor/CBB0` | port-only | pass | 1119 | port-only | — | — |
| `actor/CC28` | port-only | pass | 1087 | port-only | — | — |
| `actor/CCD3` | port-only | pass | 1221 | port-only | — | — |
| `actor/CF58` | port-only | pass | 1098 | port-only | — | — |
| `actor/CFD2` | port-only | pass | 1098 | port-only | — | — |
| `actor/D017` | port-only | pass | 1217 | port-only | — | — |
| `actor/D3A9` | port-only | pass | 1087 | port-only | — | — |
| `actor/D459` | port-only | pass | 1120 | port-only | — | — |
| `actor/D53D` | port-only | pass | 1094 | port-only | — | — |
| `actor/D854` | port-only | pass | 1087 | port-only | — | — |
| `actor/D972` | port-only | pass | 1219 | port-only | — | — |
| `actor/D9D3` | port-only | pass | 1092 | port-only | — | — |
| `actor/DA0B` | port-only | pass | 1170 | port-only | — | — |
| `actor/DA0E` | port-only | pass | 1129 | port-only | — | — |
| `actor/DB8D` | port-only | pass | 1174 | port-only | — | — |
| `actor/DC21` | port-only | pass | 1098 | port-only | — | — |
| `actor/DFC6` | port-only | pass | 1087 | port-only | — | — |
| `actor/DFDC` | port-only | pass | 1293 | port-only | — | — |
| `actor/E00D` | port-only | pass | 1100 | port-only | — | — |
| `actor/E02A` | port-only | pass | 1117 | port-only | — | — |
| `actor/E02E` | port-only | pass | 1153 | port-only | — | — |
| `actor/E043` | port-only | pass | 1133 | port-only | — | — |
| `actor/E131` | port-only | pass | 1280 | port-only | — | — |
| `actor/E28B` | port-only | pass | 1087 | port-only | — | — |
| `actor/E435` | port-only | pass | 1093 | port-only | — | — |
| `actor/E7BC` | port-only | pass | 1100 | port-only | — | — |
| `actor/E881` | port-only | pass | 1206 | port-only | — | — |
| `actor/E9D3` | port-only | pass | 1114 | port-only | — | — |
| `actor/EC71` | port-only | pass | 1172 | port-only | — | — |
| `actor/EF66` | port-only | pass | 1090 | port-only | — | — |
| `actor/F04B` | port-only | pass | 1105 | port-only | — | — |
| `actor/F083` | port-only | pass | 1136 | port-only | — | — |
| `actor/F156` | port-only | pass | 1097 | port-only | — | — |
| `actor/F1F9` | port-only | pass | 1137 | port-only | — | — |
| `actor/F246` | port-only | pass | 1121 | port-only | — | — |
| `actor/F3E4` | port-only | pass | 1093 | port-only | — | — |
| `actor/F41A` | port-only | pass | 1133 | port-only | — | — |
| `actor/F426` | port-only | pass | 1158 | port-only | — | — |
| `actor/F5EB` | port-only | pass | 1089 | port-only | — | — |
| `actor/F639` | port-only | pass | 1156 | port-only | — | — |
| `actor/F6D3` | port-only | pass | 1091 | port-only | — | — |
| `actor/F836` | port-only | pass | 1352 | port-only | — | — |
| `actor/F86E` | port-only | hang | 0 | unavailable | — | — |
| `actor/F8BE` | port-only | pass | 1195 | port-only | — | — |
| `actor/FB8C` | port-only | pass | 1087 | port-only | — | — |
| `actor/FE92` | port-only | pass | 1130 | port-only | — | — |
| `actor/FEBB` | port-only | pass | 1093 | port-only | — | — |
| `actor/native:scene-particle` | port-only | pass | 1097 | port-only | — | — |
| `actor/native:scene-projectile` | port-only | pass | 1103 | port-only | — | — |
| `auto/ancient-tree-inventory-glyph-outcome` | play | pass | 1157 | match | 1750 | yes: outcome:Open the Ancient Tree inventory page |
| `auto/ancient-tree-outcome` | play | pass | 1144 | match | 1841 | yes: outcome:Continue into Ancient Tree |
| `auto/ancient-tree-trinity-arrival` | staged-on-both | pass | 1088 | match | 1436 | yes: stageWitness |
| `auto/armor-3466-straight-approach` | play | pass | 1220 | match | 2245 | yes: conformance:armor-approach |
| `auto/armor-5524-fast-locomotion` | play | pass | 1224 | match | 2292 | yes: conformance:armor-locomotion |
| `auto/armor-5524-left-approach` | play | pass | 1231 | match | 2292 | yes: conformance:armor-locomotion |
| `auto/axe-3998-sword-and-orbit` | play | pass | 2753 | match | 34039 | yes: conformance:axe-encounter |
| `auto/axe-landing-placement` | staged-on-both | pass | 1653 | match | 5295 | yes: stageWitness |
| `auto/axe-room-intro-transition` | staged-on-both | pass | 1292 | match | 1647 | yes: expectedOutcome |
| `auto/axe-room-white-forest` | staged-on-both | pass | 1154 | match | 1836 | yes: expectedOutcome |
| `auto/b26` | staged-on-both | pass | 2463 | match | 38406 | yes: expectedOutcome |
| `auto/b29` | play | pass | 2836 | match | 95704 | yes: expectedOutcome |
| `auto/b29s` | staged-on-both | pass | 2915 | match | 132486 | yes: expectedOutcome |
| `auto/b35` | staged-on-both | pass | 2905 | match | 136673 | yes: expectedOutcome |
| `auto/b36` | staged-on-both | pass | 2905 | match | 136673 | yes: expectedOutcome |
| `auto/b37` | staged-on-both | pass | 2962 | match | 135899 | yes: expectedOutcome |
| `auto/b38` | staged-on-both | pass | 2976 | match | 138932 | yes: expectedOutcome |
| `auto/b40` | staged-on-both | pass | 3234 | match | 205651 | yes: outcome:Advance from story 97 to 99 and return to scene 3938 |
| `auto/b40-dark-trance-sunlight-outcome` | staged-on-both | pass | 1337 | match | 5907 | yes: outcome:Enter Dark Trance in White Forest sunlight |
| `auto/b40-frost-axe-outcome` | staged-on-both | pass | 3375 | match | 86597 | yes: outcome:Open the White Forest route with Frost and fight the Axe |
| `auto/b40-storage-equipment-outcome` | staged-on-both | pass | 1678 | match | 9050 | yes: outcome:Browse Storage equipment, cancel sorting, and return to town |
| `auto/b44` | staged-on-both | pass | 3249 | match | 212210 | yes: outcome:Pass from White Forest scene 3949 through the sliding door to scene 3955 |
| `auto/bank0000-continue` | play | pass | 1137 | match | 1841 | yes: expectedOutcome |
| `auto/bank0000-intro-npc` | play | pass | 1336 | match | 3807 | yes: expectedOutcome |
| `auto/bank0000-modifier-exit` | play | pass | 1417 | match | 5024 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0000-otenko-tutorial-return` | play | pass | 1212 | match | 9480 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0001-dream-transition` | play | pass | 1430 | match | 8866 | yes: expectedOutcome |
| `auto/bank0002-first-bok-exit` | play | pass | 1603 | match | 15227 | yes: expectedOutcome |
| `auto/bank0002-otenko-lesson` | play | pass | 1210 | match | 6480 | yes: expectedOutcome |
| `auto/bank0002-prison-crate` | play | pass | 1705 | match | 22902 | yes: expectedOutcome |
| `auto/bank0002-skeleton-encounter` | play | pass | 1805 | match | 35376 | yes: expectedOutcome |
| `auto/bank0002-skeleton-finish` | play | pass | 1924 | match | 37636 | yes: expectedOutcome |
| `auto/bank0002-skylight-shade` | play | pass | 1605 | match | 16520 | yes: expectedOutcome |
| `auto/bank0004-armor-contact` | play | pass | 1394 | match | 4151 | yes: expectedOutcome |
| `auto/bank0004-armor-dialog` | play | pass | 1293 | match | 2586 | yes: expectedOutcome |
| `auto/bank0004-bronze-victory` | play | pass | 1503 | match | 4945 | yes: expectedOutcome |
| `auto/bank0004-seal-release` | play | pass | 1666 | match | 14361 | yes: expectedOutcome |
| `auto/bank0007-accessory-purchase` | play | pass | 1428 | match | 3992 | yes: expectedOutcome |
| `auto/bank0007-weapon-transactions` | play | pass | 1458 | match | 5127 | yes: expectedOutcome |
| `auto/bank0010-iron-fight` | play | pass | 1354 | match | 4008 | yes: expectedOutcome |
| `auto/bank0015-continue` | play | pass | 1202 | match | 1841 | yes: expectedOutcome |
| `auto/bank0016-continue` | play | pass | 1177 | match | 1841 | yes: expectedOutcome |
| `auto/bank0022-continue` | play | pass | 1203 | match | 1841 | yes: expectedOutcome |
| `auto/bank0023-continue` | play | pass | 1231 | match | 1841 | yes: expectedOutcome |
| `auto/bank0023-hresvelgr-contact` | play | pass | 1250 | match | 2003 | yes: expectedOutcome |
| `auto/bank0024-continue` | play | pass | 1200 | match | 1841 | yes: expectedOutcome |
| `auto/bank0025-continue` | play | pass | 1192 | match | 1841 | yes: expectedOutcome |
| `auto/bank0029-axe-contact` | play | pass | 2766 | match | 41780 | yes: expectedOutcome |
| `auto/bank0029-open-trinity-wall` | play | pass | 2119 | match | 17352 | yes: expectedOutcome |
| `auto/bank0030-axe-door` | play | pass | 1401 | match | 3124 | yes: expectedOutcome |
| `auto/bank0032-continue` | play | pass | 1148 | match | 1841 | yes: expectedOutcome |
| `auto/bank0033-continue` | play | pass | 1226 | match | 1960 | yes: expectedOutcome |
| `auto/bank0034-continue` | play | pass | 1199 | match | 1841 | yes: expectedOutcome |
| `auto/bank0039-flame-victory` | play | pass | 1717 | match | 7703 | yes: expectedOutcome |
| `auto/bank0042-cloud-finish` | play | pass | 1620 | match | 6564 | yes: expectedOutcome |
| `auto/bank0042-continue` | play | pass | 1141 | match | 1841 | yes: expectedOutcome |
| `auto/bank0042-rope-transit` | play | pass | 1183 | match | 3384 | yes: expectedOutcome |
| `auto/bank0044-continue` | play | pass | 1265 | match | 1841 | yes: expectedOutcome |
| `auto/bank0044-nidhoggr-deck` | play | pass | 1757 | match | 10755 | yes: expectedOutcome |
| `auto/bank0044-octopus-hold` | play | pass | 1356 | match | 5193 | yes: expectedOutcome |
| `auto/bank0044-third-ship-passage` | play | pass | 1483 | match | 4493 | yes: expectedOutcome |
| `auto/bank0045-cannon-hit` | play | pass | 1158 | match | 1936 | yes: expectedOutcome |
| `auto/bank0045-continue` | play | pass | 1192 | match | 1841 | yes: expectedOutcome |
| `auto/bank0045-nidhoggr-challenge` | play | pass | 1166 | match | 2184 | yes: expectedOutcome |
| `auto/bank0045-nidhoggr-contact` | play | pass | 1118 | match | 1994 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0045-nidhoggr-phase-two-hit` | play | pass | 1219 | match | 3558 | yes: expectedOutcome |
| `auto/bank0046-continue` | play | pass | 1316 | match | 1841 | yes: expectedOutcome |
| `auto/bank0046-duel-strike` | play | pass | 1249 | match | 2074 | yes: expectedOutcome |
| `auto/bank0046-nidhoggr-duel` | play | pass | 1223 | match | 2211 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0047-continue` | play | pass | 1260 | match | 1841 | yes: expectedOutcome |
| `auto/bank0048-continue` | play | pass | 1177 | match | 1841 | yes: expectedOutcome |
| `auto/bank0051-continue` | play | pass | 1179 | match | 1841 | yes: expectedOutcome |
| `auto/bank0055-continue` | play | pass | 1141 | match | 1841 | yes: expectedOutcome |
| `auto/bank0059-continue` | play | pass | 1141 | match | 1841 | yes: expectedOutcome |
| `auto/bank0062-continue` | play | pass | 1142 | match | 1841 | yes: expectedOutcome |
| `auto/bank0064-continue` | play | pass | 1133 | match | 1841 | yes: expectedOutcome |
| `auto/bank0064-ratatosk-door` | play | pass | 1275 | match | 2488 | yes: expectedOutcome |
| `auto/bank0064-ratatosk-live` | play | pass | 1542 | match | 7068 | yes: expectedOutcome |
| `auto/bank0064-ratatosk-strike` | play | pass | 1539 | match | 5524 | yes: expectedOutcome |
| `auto/bank0065-continue` | play | pass | 1280 | match | 1841 | yes: expectedOutcome |
| `auto/bank0069-vanargand-arrival` | play | pass | 1586 | match | 12390 | yes: expectedOutcome |
| `auto/bank0070-continue` | play | pass | 1241 | match | 1841 | yes: expectedOutcome |
| `auto/bank0070-vanargand-advance` | play | pass | 1188 | match | 2009 | yes: expectedOutcome |
| `auto/bank0070-vanargand-contact` | play | pass | 1179 | match | 2267 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bank0070-vanargand-drain` | play | pass | 1306 | match | 3154 | yes: expectedOutcome |
| `auto/bank0071-vanargand-departure` | play | pass | 1115 | match | 11115 | yes: expectedOutcome |
| `auto/bank0071-vanargand-head` | play | pass | 1034 | match | 8246 | yes: expectedOutcome |
| `auto/bank0072-ending-transition` | play | pass | 1544 | match | 6427 | yes: expectedOutcome |
| `auto/bank0074-continue` | play | pass | 1241 | match | 1841 | yes: expectedOutcome |
| `auto/bank0085-dream-strike` | play | pass | 1661 | match | 16933 | yes: expectedOutcome |
| `auto/bank0085-dream-timeout` | play | pass | 1768 | match | 18094 | yes: expectedOutcome |
| `auto/bank0085-results-confirm` | play | pass | 1328 | match | 7803 | yes: expectedOutcome |
| `auto/bank0086-credits-watch` | play | pass | 1146 | match | 8987 | yes: expectedOutcome |
| `auto/best-ending-coffin-bike-otenko` | staged-on-both | pass | 1013 | match | 2456 | yes: stageWitness |
| `auto/best-ending-otenko-departure` | play | pass | 1289 | match | 4087 | yes: outcome:best-ending-otenko-v1 |
| `auto/bestiary-2294-chain-and-wobble` | play | pass | 1273 | match | 2204 | yes: conformance:bestiary-motion |
| `auto/bike-shop-custom-rename-race` | play | pass | 1624 | match | 5316 | yes: expectedOutcome |
| `auto/bike-shop-solar-city-loop` | play | pass | 1571 | match | 10290 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/bronze-armor-contact` | play | pass | 1402 | match | 4705 | yes: outcome:portcov-v3 |
| `auto/bronze-armor-exchange-outcome` | play | pass | 1426 | match | 3770 | yes: outcome:Enter the Bronze Armor arena and trade hits |
| `auto/bronze-armor-placement` | staged-on-both | pass | 1041 | match | 1412 | yes: stageWitness |
| `auto/cannon-battery-configuration` | staged-on-both | pass | 848 | match | 1731 | yes: stageWitness |
| `auto/catalog-collection-menu` | staged-on-both | pass | 837 | match | 1729 | yes: stageWitness |
| `auto/cloud-armor-defeat` | play | pass | 1324 | match | 4102 | yes: outcome:portcov-v3 |
| `auto/cloud-armor-placement` | staged-on-both | pass | 1048 | match | 1412 | yes: stageWitness |
| `auto/coffin-bike-coach-custom` | play | pass | 1361 | match | 2313 | yes: outcome:coffin-bike-coach-v1 |
| `auto/collection-book-navigation` | staged-on-both | pass | 829 | match | 1458 | yes: stageWitness |
| `auto/count-3247-bat-curtains` | play | pass | 1758 | match | 8378 | yes: conformance:count-curtains |
| `auto/count-purification-completion` | staged-on-both | pass | 1194 | match | 2818 | yes: stageWitness |
| `auto/count-purification-fade` | staged-on-both | pass | 1176 | match | 2510 | yes: stageWitness |
| `auto/course-selection-panel` | staged-on-both | pass | 878 | match | 1746 | yes: stageWitness |
| `auto/credits-new-cycle` | play | pass | 1399 | match | 15153 | yes: outcome:credits-new-cycle-v1 |
| `auto/credits-outcome` | play | pass | 782 | match | 1841 | yes: outcome:Continue into the credits scene |
| `auto/dark-castle-armor-combat-palette` | staged-on-both | pass | 1243 | match | 1676 | yes: stageWitness |
| `auto/dark-castle-outcome` | play | pass | 1120 | match | 1841 | yes: outcome:Continue into Dark Castle |
| `auto/dark-generator-control-panel` | staged-on-both | pass | 1182 | match | 1838 | yes: stageWitness |
| `auto/dark-loan-2391-overdue-balance` | play | pass | 1488 | match | 4596 | yes: conformance:dark-loan |
| `auto/dark-loan-borrow` | play | pass | 1277 | match | 2981 | yes: outcome:dark-loan-v1 |
| `auto/dark-loan-confirmation` | staged-on-both | pass | 795 | match | 1712 | no reviewed outcome |
| `auto/dark-loans-generator-arrival` | staged-on-both | pass | 1045 | match | 1820 | yes: stageWitness |
| `auto/dark-loans-generator-result` | staged-on-both | pass | 1153 | match | 3998 | yes: stageWitness |
| `auto/dream-otenko-placement` | staged-on-both | pass | 1155 | match | 1484 | yes: stageWitness |
| `auto/dual-armor-charge-exchange` | play | pass | 1355 | match | 4171 | yes: outcome:portcov-v3 |
| `auto/dual-armor-placement` | staged-on-both | pass | 1042 | match | 1412 | yes: stageWitness |
| `auto/earth-armor-first-exchange` | play | pass | 1263 | match | 2344 | yes: outcome:portcov-v3 |
| `auto/earth-armor-placement` | staged-on-both | pass | 1044 | match | 1412 | yes: stageWitness |
| `auto/earth-armor-release` | staged-on-both | pass | 1209 | match | 2280 | yes: stageWitness |
| `auto/encoded-record-message-menu` | staged-on-both | pass | 842 | match | 1739 | yes: stageWitness |
| `auto/first-ship-octopus-placement` | staged-on-both | pass | 1119 | match | 1412 | yes: stageWitness |
| `auto/five-slot-spark-burst` | staged-on-both | pass | 794 | match | 1445 | no reviewed outcome |
| `auto/flame-armor-placement` | staged-on-both | pass | 1040 | match | 1412 | yes: stageWitness |
| `auto/forging-2129-timing-tutorial` | play | pass | 1288 | match | 4376 | yes: conformance:forging-tutorial |
| `auto/forging-book-navigation` | staged-on-both | pass | 773 | match | 1414 | no reviewed outcome |
| `auto/forging-book-navigation-open` | staged-on-both | pass | 761 | match | 1399 | yes: outcome:staged-menus-v1 |
| `auto/frost-armor-placement` | staged-on-both | pass | 1049 | match | 1412 | yes: stageWitness |
| `auto/hresvelgr-3588-shot-contact` | play | pass | 1251 | match | 3201 | yes: conformance:hresvelgr-shot |
| `auto/hresvelgr-ancient-tree-placement` | staged-on-both | pass | 1117 | match | 1412 | yes: stageWitness |
| `auto/hresvelgr-arena-exit` | staged-on-both | pass | 1320 | match | 1748 | yes: stageWitness |
| `auto/hresvelgr-event-input-lock` | staged-on-both | pass | 1136 | match | 1741 | yes: stageWitness |
| `auto/hresvelgr-first-exchange` | play | pass | 1239 | match | 1852 | yes: outcome:portcov-v3 |
| `auto/hresvelgr-lift-arrival` | play | pass | 1545 | match | 4510 | yes: outcome:hresvelgr-lift-arrival-v1 |
| `auto/hresvelgr-lift-opening-outcome` | play | pass | 1618 | match | 4167 | yes: outcome:Ride the Ancient Tree lift and take Hresvelgr's opening hit |
| `auto/hresvelgr-solar-roots` | play | pass | 1625 | match | 4979 | yes: outcome:hresvelgr-solar-roots-v1 |
| `auto/hresvelgr-trinity-warning` | play | pass | 1290 | match | 4208 | yes: outcome:hresvelgr-trinity-warning-v1 |
| `auto/iron-armor-placement` | staged-on-both | pass | 1024 | match | 1412 | yes: stageWitness |
| `auto/kuro-2293-library-departure` | play | pass | 1259 | match | 2984 | yes: conformance:kuro-library |
| `auto/lane9-bike-local` | play | pass | 683 | match | 1735 | yes: expectedOutcome |
| `auto/lane9-clock-doll-full-moon` | play | pass | 1328 | match | 2780 | yes: expectedOutcome, outcome:clock-doll-moon-v1 |
| `auto/lane9-clock-doll-monday` | play | pass | 1240 | match | 2214 | yes: expectedOutcome, outcome:clock-doll-weekday-v1 |
| `auto/lane9-clock-doll-other-moon` | play | pass | 1326 | match | 2780 | yes: expectedOutcome, outcome:clock-doll-moon-v1 |
| `auto/lane9-clock-doll-sunday` | play | pass | 1240 | match | 2214 | yes: expectedOutcome, outcome:clock-doll-weekday-v1 |
| `auto/lane9-clock-february-common` | play | pass | 594 | match | 1370 | no reviewed outcome |
| `auto/lane9-clock-february-leap` | play | pass | 594 | match | 1370 | no reviewed outcome |
| `auto/lane9-clock-region-cancel` | play | pass | 564 | match | 1973 | no reviewed outcome |
| `auto/lane9-clock-region-confirm` | play | pass | 574 | match | 1970 | no reviewed outcome |
| `auto/lane9-clock-year-bounds` | play | pass | 594 | match | 2448 | no reviewed outcome |
| `auto/lane9-data-cancel` | play | pass | 646 | match | 2062 | yes: expectedOutcome |
| `auto/lane9-eeprom-game-clear` | play | pass | 1306 | match | 8768 | yes: expectedOutcome |
| `auto/lane9-eeprom-reload` | play | pass | 1233 | match | 3672 | yes: expectedOutcome |
| `auto/lane9-eeprom-save` | play | pass | 1217 | match | 2266 | yes: outcome:Open the pause menu Save page, confirm the save and reach the success result |
| `auto/lane9-first-boot-empty-slots` | play | pass | 674 | match | 3066 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/lane9-first-boot-settings` | play | pass | 618 | match | 1540 | yes: expectedOutcome |
| `auto/lane9-flame-shutter` | play | pass | 1917 | match | 13301 | yes: expectedOutcome |
| `auto/lane9-gun-equipment-sort` | play | pass | 1216 | match | 2123 | yes: outcome:gun-equipment-v1 |
| `auto/lane9-link-local` | play | pass | 634 | match | 2028 | yes: expectedOutcome |
| `auto/lane9-link-no-save` | play | pass | 670 | match | 3142 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/lane9-link-unlock-fresh-save` | play | pass | 2162 | match | 35690 | outcome read as not about the credited play: On main the port does not reach the recorded poll count (32,123 of 35,691), so no strict interval; the outcome (reload after reset) also does not check the unlock. |
| `auto/lane9-link-unlock-input` | play | pass | 598 | match | 1871 | yes: expectedOutcome, outcome:link-unlock-v1 |
| `auto/lane9-record-book-sealed` | play | pass | 1229 | match | 3391 | yes: expectedOutcome |
| `auto/lane9-rfu-cancel` | play | pass | 808 | match | 2569 | yes: expectedOutcome |
| `auto/lane9-rfu-no-adapter` | play | pass | 781 | match | 2540 | yes: expectedOutcome |
| `auto/lane9-rtc-fixed-date` | play | pass | 463 | match | 37 | no reviewed outcome |
| `auto/lane9-solar-calibration-timeout` | play | pass | 581 | match | 1933 | no reviewed outcome |
| `auto/lane9-solar-exposure-timestamp` | play | pass | 1130 | match | 198540 | no reviewed outcome |
| `auto/lane9-solar-minimum-staged` | staged-on-both | pass | 2197 | match | 32905 | yes: expectedOutcome |
| `auto/lane9-stop-return` | play | pass | 1205 | match | 2130 | yes: outcome:pause-sleep-v1 |
| `auto/lifeless-town-after-armor-outcome` | play | pass | 1240 | match | 2201 | yes: outcome:After-Armor equipment selection and return to the field HUD |
| `auto/lifeless-town-floor-switches` | play | pass | 1148 | match | 2377 | yes: outcome:lifeless-town-switch-v1 |
| `auto/lifeless-town-piledriver-otenko` | staged-on-both | pass | 1103 | match | 1430 | yes: stageWitness |
| `auto/lifeless-town-piledriver-sprite` | staged-on-both | pass | 1082 | match | 1430 | yes: stageWitness |
| `auto/lifeless-town-reset-outcome` | play | pass | 1048 | match | 3373 | yes: outcome:Soft reset and continue back to the same Lifeless Town state |
| `auto/lifeless-town-skeleton-contact` | play | pass | 1663 | match | 5394 | yes: outcome:portcov-v3 |
| `auto/lifeless-town-swords-outcome` | play | pass | 1183 | match | 2049 | yes: outcome:Lifeless Town equipment selection and return to the field HUD |
| `auto/lifeless-town-trinity-after-count` | play | pass | 1221 | match | 4018 | yes: outcome:lifeless-town-trinity-v1 |
| `auto/lifeless-town-warp-circle` | staged-on-both | pass | 1117 | match | 1414 | yes: stageWitness |
| `auto/link-connection-panel-disconnected` | staged-on-both | pass | 788 | match | 1404 | yes: stageWitness |
| `auto/link-connection-record-panel` | staged-on-both | pass | 854 | match | 1462 | yes: outcome:staged-panels-v1 |
| `auto/link-lobby-screen` | staged-on-both | pass | 770 | match | 1403 | no reviewed outcome |
| `auto/link-record-panel-no-session` | staged-on-both | pass | 764 | match | 1403 | no reviewed outcome |
| `auto/link-score-panel` | staged-on-both | pass | 778 | match | 1404 | yes: stageWitness |
| `auto/link-session-record-menu` | staged-on-both | pass | 909 | match | 1716 | yes: expectedOutcome |
| `auto/link-text-sequence` | staged-on-both | pass | 764 | match | 1403 | yes: outcome:staged-panels-v1 |
| `auto/lost-paradise-carmilla-meeting` | play | pass | 1189 | match | 4751 | yes: outcome:lost-paradise-carmilla-v1 |
| `auto/lost-paradise-move-sequence` | staged-on-both | pass | 1307 | match | 1806 | yes: stageWitness |
| `auto/lost-paradise-outcome` | play | pass | 1205 | match | 1841 | yes: outcome:Continue into Lost Paradise |
| `auto/lost-paradise-story-dialogue-outcome` | play | pass | 1287 | match | 3508 | yes: outcome:Finish the Lost Paradise story dialogue and reach story 185 |
| `auto/monster-book-bestiary` | staged-on-both | pass | 839 | match | 1713 | yes: stageWitness |
| `auto/native-projectile-effect` | staged-on-both | pass | 919 | match | 1805 | no reviewed outcome |
| `auto/nidhoggr-4906-middle-cannon` | play | pass | 1149 | match | 1778 | yes: conformance:nidhoggr-cannon |
| `auto/nidhoggr-4915-deep-grid` | play | pass | 1154 | match | 1580 | yes: conformance:nidhoggr-duel |
| `auto/nidhoggr-4915-shallow-grid` | play | pass | 1165 | match | 1580 | yes: conformance:nidhoggr-duel |
| `auto/nidhoggr-approach-outcome` | play | pass | 1218 | match | 1863 | yes: outcome:Take damage after approaching Nidhoggr in scene 4906 |
| `auto/nidhoggr-body-part-defeat` | play | pass | 1366 | match | 10087 | yes: outcome:portcov-v3 |
| `auto/nidhoggr-contact` | play | pass | 1151 | match | 2408 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/nidhoggr-deck-exit` | staged-on-both | pass | 1221 | match | 1445 | yes: stageWitness |
| `auto/nidhoggr-duel-approach` | play | pass | 1253 | match | 1998 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/nidhoggr-duel-exchange-outcome` | play | pass | 1370 | match | 2398 | yes: outcome:Trade hits in the live Nidhoggr duel |
| `auto/nidhoggr-duel-opening-shots` | play | pass | 1240 | match | 1601 | yes: outcome:portcov-v3 |
| `auto/nidhoggr-form-two-effects` | staged-on-both | pass | 1092 | match | 1656 | no reviewed outcome |
| `auto/nidhoggr-form-two-movement-effects` | staged-on-both | pass | 1177 | match | 1902 | yes: stageWitness |
| `auto/nidhoggr-gun-selection-outcome` | play | pass | 1326 | match | 2443 | yes: outcome:Switch to the gun and fire from the Nidhoggr arena edge |
| `auto/nidhoggr-interior-arrival` | staged-on-both | pass | 1100 | match | 1426 | yes: stageWitness |
| `auto/nidhoggr-rematch-deck-exit` | staged-on-both | pass | 1247 | match | 1692 | yes: stageWitness |
| `auto/nidhoggr-ship-arrival` | staged-on-both | pass | 1046 | match | 1412 | yes: stageWitness |
| `auto/nidhoggr-solar-gun-tail-hit` | play | pass | 1211 | match | 2123 | yes: outcome:portcov-v3 |
| `auto/octopus-4855-capture-throw` | play | pass | 1229 | match | 1877 | yes: conformance:octopus-capture |
| `auto/octopus-4855-missed-grab` | play | pass | 1189 | match | 1695 | yes: conformance:octopus-capture |
| `auto/octopus-grab-release` | play | pass | 1233 | match | 2186 | yes: outcome:portcov-v3 |
| `auto/options-menu-navigation` | staged-on-both | pass | 790 | match | 1722 | no reviewed outcome |
| `auto/options-tutorial-otenko` | play | pass | 681 | match | 2546 | yes: outcome:options-tutorial-otenko-v1 |
| `auto/options-tutorial-otenko-placement` | staged-on-both | pass | 670 | match | 1800 | yes: stageWitness |
| `auto/otenko-best-ending-outcome` | play | pass | 1277 | match | 4470 | yes: outcome:Finish Otenko’s best-ending dialogue and advance to story 193 |
| `auto/password-menu-cursor-down` | staged-on-both | pass | 791 | match | 1714 | yes: outcome:staged-menus-v1 |
| `auto/password-menu-navigation` | staged-on-both | pass | 807 | match | 1713 | no reviewed outcome |
| `auto/password-menu-navigation-open` | staged-on-both | pass | 791 | match | 1714 | yes: outcome:staged-menus-v1 |
| `auto/password-rejected-new-game` | play | pass | 788 | match | 3408 | yes: expectedOutcome |
| `auto/pile-trap-4572-solar-pile` | play | pass | 1158 | match | 2118 | yes: conformance:pile-trap |
| `auto/pilot-ancient-tree-coffin` | staged-on-both | pass | 1511 | match | 4855 | yes: expectedOutcome |
| `auto/pilot-ancient-tree-earth-armor` | play | pass | 1341 | match | 3980 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-dark-castle-cloud-armor` | staged-on-both | pass | 1356 | match | 3362 | yes: outcome:Cloud Armor approach and wind counters at full player life |
| `auto/pilot-dark-castle-dual-armor` | staged-on-both | pass | 1349 | match | 3359 | yes: outcome:Dual Armor counters preserve banked player life |
| `auto/pilot-hresvelgr-boundary-pass` | staged-on-both | pass | 1333 | match | 4812 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-central-root` | staged-on-both | pass | 1401 | match | 3717 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-defeat` | staged-on-both | pass | 1387 | match | 12430 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-first-gust` | staged-on-both | pass | 1271 | match | 2732 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-full-battle` | staged-on-both | pass | 1387 | match | 12430 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-north-gust` | staged-on-both | pass | 1351 | match | 8704 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-skylight` | staged-on-both | pass | 1309 | match | 3656 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-slam-loop` | staged-on-both | pass | 1347 | match | 5923 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-hresvelgr-south-rim` | staged-on-both | pass | 1347 | match | 7431 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-lifeless-town-count` | staged-on-both | pass | 1738 | match | 9359 | yes: expectedOutcome |
| `auto/pilot-lifeless-town-iron-armor` | staged-on-both | pass | 1620 | match | 6443 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-lost-paradise-approach` | staged-on-both | pass | 1475 | match | 5287 | yes: outcome:Lost Paradise descent reaches Vanargand at full player life |
| `auto/pilot-lost-paradise-ooze` | play | pass | 1179 | match | 2353 | yes: expectedOutcome |
| `auto/pilot-nidhoggr-deck-cannons` | staged-on-both | pass | 1250 | match | 2468 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-deck-defeat` | staged-on-both | pass | 1494 | match | 5878 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-deck-flyby` | play | pass | 1454 | match | 9261 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-deck-second-phase` | staged-on-both | pass | 1265 | match | 4220 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-nidhoggr-duel` | staged-on-both | pass | 1443 | match | 2174 | yes: expectedOutcome |
| `auto/pilot-nidhoggr-full-battle` | staged-on-both | pass | 1713 | match | 8896 | yes: expectedOutcome |
| `auto/pilot-pirate-flame-armor` | staged-on-both | pass | 1455 | match | 3288 | yes: outcome:Flame Armor charge and burst counters at full player life |
| `auto/pilot-pirate-island-coffin` | staged-on-both | pass | 1474 | match | 2337 | yes: outcome:Pirate Island coffin reaches 4579 at full player life |
| `auto/pilot-pirate-pile-driver-generators` | staged-on-both | pass | 1444 | match | 2843 | yes: outcome:Pirate Island Pile Driver advances from the approach to its armed room |
| `auto/pilot-pirate-pile-driver-shadow` | staged-on-both | pass | 1555 | match | 4113 | yes: outcome:Purification shadow returned at full player life |
| `auto/pilot-ratatosk-clone-counter` | staged-on-both | pass | 1367 | match | 3192 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-dark-fang` | play | pass | 1745 | match | 4230 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-first-volley` | staged-on-both | pass | 1334 | match | 2287 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-full-battle` | staged-on-both | pass | 1759 | match | 6093 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-orbit-counter` | staged-on-both | pass | 1349 | match | 2729 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-ratatosk-sun-orb` | staged-on-both | pass | 1394 | match | 3633 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-dark-fang` | play | pass | 1271 | match | 1751 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-defeat` | staged-on-both | pass | 1685 | match | 7311 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-ice-lanes` | staged-on-both | pass | 1474 | match | 5951 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-orb-volleys` | staged-on-both | pass | 1551 | match | 7183 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-return-to-sun` | staged-on-both | pass | 1276 | match | 4362 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-solar-flare` | staged-on-both | pass | 1361 | match | 4775 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sabata-sunlit-lunge` | staged-on-both | pass | 1258 | match | 2338 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-sealed-prison-bronze-armor` | staged-on-both | pass | 1521 | match | 5085 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-vanargand-first-break` | staged-on-both | pass | 1226 | match | 1995 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-vanargand-head-chase` | play | pass | 1083 | match | 11042 | yes: expectedOutcome |
| `auto/pilot-vanargand-head-chase-quit` | play | pass | 1076 | match | 8781 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-vanargand-head-chase-retry` | play | pass | 1130 | match | 18145 | yes: expectedOutcome |
| `auto/pilot-vanargand-left-claw` | staged-on-both | pass | 1254 | match | 2308 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-white-forest-bomber` | staged-on-both | pass | 1842 | match | 8043 | yes: expectedOutcome |
| `auto/pilot-white-forest-fireball` | staged-on-both | pass | 2563 | match | 20741 | yes: expectedOutcome |
| `auto/pilot-white-forest-frost-armor` | staged-on-both | pass | 1711 | match | 6173 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-white-forest-frost-lens` | staged-on-both | pass | 2479 | match | 16289 | yes: expectedOutcome |
| `auto/pilot-white-forest-ghoul` | staged-on-both | pass | 1722 | match | 6315 | yes: expectedOutcome, outcome:portcov-v3 |
| `auto/pilot-white-forest-ice-plate` | staged-on-both | pass | 2298 | match | 14654 | yes: expectedOutcome |
| `auto/pilot-white-forest-side-door` | staged-on-both | pass | 1235 | match | 2017 | yes: expectedOutcome |
| `auto/pilot-white-forest-trinity-wall` | staged-on-both | pass | 2217 | match | 12272 | yes: expectedOutcome |
| `auto/pilot-worst-ending-finale` | play | pass | 1558 | match | 6863 | yes: expectedOutcome |
| `auto/pirate-helm-skeleton` | staged-on-both | pass | 1199 | match | 1426 | yes: stageWitness |
| `auto/pirate-island-actor-sequence` | staged-on-both | pass | 1123 | match | 1718 | no reviewed outcome |
| `auto/pirate-island-cannon-departure` | staged-on-both | pass | 1061 | match | 1695 | yes: stageWitness |
| `auto/pirate-island-eastern-decks-outcome` | play | pass | 1589 | match | 4596 | yes: outcome:Cross both ropes and reach the east deck in scene 4704 |
| `auto/pirate-island-guarded-skeleton-outcome` | play | pass | 1597 | match | 4375 | yes: outcome:Trade hits with the guarded Skeleton on the Pirate Island east deck |
| `auto/pirate-island-octopus-despawn` | staged-on-both | pass | 881 | match | 1819 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/pirate-island-octopus-encounter` | staged-on-both | pass | 1249 | match | 1723 | no reviewed outcome |
| `auto/pirate-island-outcome` | play | pass | 1235 | match | 1841 | yes: outcome:Continue into Pirate Island |
| `auto/pirate-island-poison-hand-setup` | staged-on-both | pass | 1105 | match | 1403 | yes: expectedOutcome |
| `auto/pirate-island-scene-message` | staged-on-both | pass | 1077 | match | 1403 | yes: stageWitness |
| `auto/pirate-island-scheduled-effect-setup` | staged-on-both | pass | 1026 | match | 1403 | yes: outcome:staged-panels-v1 |
| `auto/pirate-island-scheduled-effect-teardown` | staged-on-both | pass | 823 | match | 1819 | no reviewed outcome |
| `auto/pirate-island-screamer-setup` | staged-on-both | pass | 999 | match | 1403 | no reviewed outcome |
| `auto/pirate-island-ship-wheel` | staged-on-both | pass | 1024 | match | 1403 | yes: stageWitness |
| `auto/pirate-island-sword` | staged-on-both | pass | 1096 | match | 1734 | yes: outcome:staged-sword-v1 |
| `auto/play-statistics-results` | staged-on-both | pass | 794 | match | 1709 | no reviewed outcome |
| `auto/ratatosk-5965-sword-contact` | play | pass | 1216 | match | 1704 | yes: conformance:ratatosk-damage |
| `auto/ratatosk-arena-movement` | staged-on-both | pass | 1185 | match | 1718 | no reviewed outcome |
| `auto/ratatosk-arena-opening-outcome` | play | pass | 1580 | match | 5348 | yes: outcome:Enter the Ratatosk battle and take its opening hit |
| `auto/ratatosk-dark-castle-exit` | staged-on-both | pass | 1279 | match | 1494 | yes: stageWitness |
| `auto/ratatosk-defeat` | play | pass | 1868 | match | 10815 | yes: outcome:portcov-v3 |
| `auto/ratatosk-dream-arrival` | staged-on-both | pass | 1108 | match | 1464 | yes: stageWitness |
| `auto/ratatosk-first-hit` | play | pass | 1237 | match | 1779 | yes: outcome:portcov-v3 |
| `auto/ratatosk-moving-exchange` | play | pass | 1314 | match | 3499 | yes: outcome:portcov-v3 |
| `auto/ratatosk-pile-driver` | play | pass | 2034 | match | 21551 | yes: outcome:ratatosk-pile-driver-v1 |
| `auto/ratatosk-rematch-stage-icon` | staged-on-both | pass | 1098 | match | 1428 | yes: stageWitness |
| `auto/reachability-accessory-shop-move` | play | pass | 1364 | match | 2399 | yes: expectedOutcome |
| `auto/reachability-accessory-shop-transactions` | play | pass | 1395 | match | 3237 | yes: outcome:solar-bank-v1 |
| `auto/reachability-bronze-armor-facing-action` | play | pass | 1448 | match | 4608 | yes: outcome:portcov-v3 |
| `auto/reachability-carmilla-paradise-scene` | play | pass | 1182 | match | 4804 | yes: expectedOutcome |
| `auto/reachability-coffin-bike-fairy-tail` | play | pass | 1061 | match | 7336 | yes: outcome:vanargand-head-hit-v1 |
| `auto/reachability-coffin-bike-mine` | play | pass | 1736 | match | 5545 | yes: expectedOutcome, outcome:coffin-bike-mine-v1 |
| `auto/reachability-coffin-bike-sidewinder` | play | pass | 1723 | match | 4930 | yes: expectedOutcome, outcome:coffin-bike-shot-v1 |
| `auto/reachability-coffin-bike-spread` | play | pass | 1722 | match | 5545 | yes: expectedOutcome, outcome:coffin-bike-spread-v1 |
| `auto/reachability-coffin-trap-bounce` | play | pass | 1803 | match | 9595 | yes: expectedOutcome |
| `auto/reachability-count-threshold-transition` | play | pass | 1436 | match | 9208 | yes: expectedOutcome |
| `auto/reachability-dark-castle-purification-orb` | play | pass | 1974 | match | 12871 | yes: expectedOutcome |
| `auto/reachability-flame-armor-contact` | play | pass | 1413 | match | 2700 | yes: outcome:portcov-v3 |
| `auto/reachability-hresvelgr-collider-contact` | play | pass | 1541 | match | 6313 | yes: outcome:portcov-v3 |
| `auto/reachability-item-shop-transactions` | play | pass | 1378 | match | 2823 | yes: outcome:solar-bank-v1 |
| `auto/reachability-monster-book-chain-wobble-blink` | play | pass | 1280 | match | 3122 | yes: expectedOutcome |
| `auto/reachability-monster-book-palette` | play | pass | 1289 | match | 2687 | yes: expectedOutcome |
| `auto/reachability-nidhoggr-cannon-contact` | play | pass | 1157 | match | 1795 | yes: outcome:portcov-v3 |
| `auto/reachability-nidhoggr-duel-contact` | play | pass | 1395 | match | 4781 | yes: outcome:portcov-v3 |
| `auto/reachability-nidhoggr-phase-two` | play | pass | 1212 | match | 3773 | yes: outcome:portcov-v3 |
| `auto/reachability-octopus-capture` | play | pass | 1234 | match | 2717 | yes: outcome:portcov-v3 |
| `auto/reachability-octopus-evade` | play | pass | 1193 | match | 2404 | no reviewed outcome |
| `auto/reachability-otenko-epilogue` | play | pass | 1289 | match | 5292 | yes: expectedOutcome |
| `auto/reachability-otenko-sensor-time` | play | pass | 685 | match | 3913 | yes: expectedOutcome |
| `auto/reachability-pause-accessory-transactions` | play | pass | 1335 | match | 3244 | yes: outcome:accessory-slots-v1 |
| `auto/reachability-player-resource-dash-bright` | play | pass | 1152 | match | 2492 | yes: expectedOutcome |
| `auto/reachability-player-resource-dash-rejected` | play | pass | 1090 | match | 1713 | no reviewed outcome |
| `auto/reachability-ratatosk-first-threshold` | play | pass | 1570 | match | 8397 | yes: outcome:portcov-v3 |
| `auto/reachability-ratatosk-sun-orb` | play | pass | 1644 | match | 10015 | yes: outcome:portcov-v3 |
| `auto/reachability-sabata-projectile-alternate` | play | pass | 1203 | match | 3648 | yes: outcome:portcov-v3 |
| `auto/reachability-sabata-summon-sequence` | play | pass | 1541 | match | 10478 | yes: outcome:portcov-v3 |
| `auto/reachability-screamer-defeat` | play | pass | 1334 | match | 3574 | yes: expectedOutcome, outcome:screamer-defeat-v1 |
| `auto/reachability-solarsmith-earth-modifier` | play | pass | 1612 | match | 8205 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-first-status` | play | pass | 1612 | match | 8785 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-flame-modifier` | play | pass | 1612 | match | 8221 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-forge-result` | play | pass | 1472 | match | 7533 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-second-status` | play | pass | 1609 | match | 8769 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-sol-modifier` | play | pass | 1711 | match | 9814 | yes: outcome:san-miguel-forge-v1 |
| `auto/reachability-solarsmith-tutorial` | play | pass | 1294 | match | 5653 | yes: expectedOutcome |
| `auto/reachability-storage-sword-deposit` | play | pass | 1426 | match | 3111 | yes: outcome:san-miguel-storage-equipment-v1 |
| `auto/reachability-trinity-piledriver` | play | pass | 1348 | match | 7753 | yes: expectedOutcome |
| `auto/reachability-vanargand-dark-grab` | play | pass | 1252 | match | 2048 | yes: outcome:portcov-v3 |
| `auto/reachability-vanargand-head-departure` | play | pass | 1605 | match | 7978 | yes: expectedOutcome |
| `auto/reachability-vanargand-head-sprite-trail` | play | pass | 1032 | match | 7403 | yes: outcome:portcov-v3 |
| `auto/reachability-vanargand-part-contact` | play | pass | 1182 | match | 1790 | yes: outcome:portcov-v3 |
| `auto/reachability-vorn-hidden-recovery` | play | pass | 1368 | match | 4287 | yes: outcome:portcov-v3 |
| `auto/reachability-warp-circle-ancient-tree` | play | pass | 1206 | match | 2524 | yes: expectedOutcome |
| `auto/reachability-weapon-shop-transactions` | play | pass | 1421 | match | 3117 | yes: outcome:solar-bank-v1 |
| `auto/result-minigame-opening` | staged-on-both | pass | 826 | match | 1717 | yes: stageWitness |
| `auto/result-minigame-transformation` | staged-on-both | pass | 852 | match | 5417 | yes: stageWitness |
| `auto/sabata-dream-vanargand-timeout` | play | pass | 1510 | match | 10312 | yes: outcome:portcov-v3 |
| `auto/sabata-rider-command` | staged-on-both | pass | 1082 | match | 1403 | no reviewed outcome |
| `auto/sabata-white-forest-arena-exit` | staged-on-both | pass | 1205 | match | 1482 | yes: stageWitness |
| `auto/san-miguel-first-house-visit` | play | pass | 1331 | match | 4564 | yes: outcome:san-miguel-first-house-visit-v1 |
| `auto/san-miguel-forge-result` | play | pass | 1468 | match | 7621 | yes: outcome:san-miguel-forge-v1 |
| `auto/san-miguel-forge-tutorial` | play | pass | 1297 | match | 6133 | yes: outcome:san-miguel-forge-tutorial-v1 |
| `auto/san-miguel-kuro-conversation` | play | pass | 1264 | match | 2536 | yes: outcome:san-miguel-kuro-v1 |
| `auto/san-miguel-kuro-pile-parts` | play | pass | 1254 | match | 3628 | yes: outcome:san-miguel-kuro-return-v1 |
| `auto/san-miguel-kuro-placement` | staged-on-both | pass | 1263 | match | 2568 | yes: stageWitness |
| `auto/san-miguel-monster-book-transitions` | play | pass | 1281 | match | 3593 | yes: outcome:san-miguel-monster-book-v1 |
| `auto/san-miguel-outcome` | play | pass | 746 | match | 1841 | yes: outcome:Continue into San Miguel |
| `auto/san-miguel-storage-equipment` | play | pass | 1379 | match | 3192 | yes: outcome:san-miguel-storage-equipment-v1 |
| `auto/san-miguel-storage-transfer` | play | pass | 1356 | match | 2829 | yes: outcome:san-miguel-storage-v1 |
| `auto/san-miguel-violet-warehouse` | staged-on-both | pass | 1379 | match | 2700 | yes: stageWitness |
| `auto/san-miguel-weapon-shop-transactions` | play | pass | 1420 | match | 4234 | yes: outcome:san-miguel-weapon-shop-v1 |
| `auto/sealed-prison-advance-story` | staged-on-both | pass | 1024 | match | 1730 | yes: stageWitness |
| `auto/sealed-prison-otenko-arrival` | staged-on-both | pass | 1096 | match | 1903 | yes: stageWitness |
| `auto/sealed-prison-outcome` | play | pass | 1052 | match | 1841 | yes: outcome:Continue into Sealed Prison |
| `auto/serial-link-handshake-panel` | staged-on-both | pass | 816 | match | 1805 | no reviewed outcome |
| `auto/shop-1929-equipment-trade` | play | pass | 1404 | match | 2042 | yes: conformance:shop-equipment |
| `auto/skeleton-3232-revival` | play | pass | 1576 | match | 4274 | yes: conformance:skeleton-revival |
| `auto/smith-forge-result-menu` | staged-on-both | pass | 1424 | match | 3142 | yes: stageWitness |
| `auto/soft-reset-after-game-over` | play | pass | 1091 | match | 11207 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/solar-bank-deposit` | play | pass | 1266 | match | 2468 | yes: outcome:solar-bank-v1 |
| `auto/solar-bank-withdrawal` | play | pass | 1266 | match | 2931 | yes: outcome:solar-bank-v1 |
| `auto/sound-test-menu` | staged-on-both | pass | 796 | match | 1722 | yes: stageWitness |
| `auto/sound-test-previous-play` | staged-on-both | pass | 795 | match | 1740 | yes: outcome:staged-sound-test-v1 |
| `auto/stage-result-panel` | staged-on-both | pass | 858 | match | 1745 | yes: stageWitness |
| `auto/staged-absent-object-commands` | staged-on-both | pass | 1071 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-absent-object-commands-b` | staged-on-both | pass | 1060 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-armor-scene-commands` | staged-on-both | pass | 1257 | match | 3190 | yes: expectedOutcome |
| `auto/staged-armor-t11-knight` | staged-on-both | pass | 1357 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t13-dual` | staged-on-both | pass | 1329 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t5-cloud` | staged-on-both | pass | 1331 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t7-flame` | staged-on-both | pass | 1318 | match | 6184 | yes: expectedOutcome |
| `auto/staged-armor-t9-frost` | staged-on-both | pass | 1359 | match | 6184 | yes: expectedOutcome |
| `auto/staged-effect-object-destroys` | staged-on-both | pass | 1273 | match | 2700 | yes: outcome:staged-tasks-b-v1 |
| `auto/staged-effect-schedule-remove` | staged-on-both | pass | 1154 | match | 1760 | yes: outcome:staged-panels-v1 |
| `auto/staged-field-object-destroys` | staged-on-both | pass | 1352 | match | 2638 | yes: outcome:staged-tasks-v1 |
| `auto/staged-game-state-setters` | staged-on-both | pass | 1056 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-hud-commands` | staged-on-both | pass | 1059 | match | 1660 | yes: outcome:staged-hud-v1 |
| `auto/staged-menu-destroys` | staged-on-both | pass | 1209 | match | 1940 | yes: outcome:staged-menu-destroys-v1 |
| `auto/staged-menu-script-prompt` | staged-on-both | pass | 1144 | match | 1780 | yes: outcome:staged-menu-destroys-v1 |
| `auto/staged-message-window-setters` | staged-on-both | pass | 1062 | match | 1670 | yes: outcome:staged-message-window-v1 |
| `auto/staged-nidhoggr-cutscene-commands` | staged-on-both | pass | 1171 | match | 3980 | yes: expectedOutcome |
| `auto/staged-npc-kuro-states` | staged-on-both | pass | 1125 | match | 2240 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-disappearance` | staged-on-both | pass | 1109 | match | 2020 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-fade` | staged-on-both | pass | 1117 | match | 2140 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-projected` | staged-on-both | pass | 1037 | match | 3021 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-otenko-states` | staged-on-both | pass | 1122 | match | 2180 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-story-kinds` | staged-on-both | pass | 1129 | match | 2300 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-story-restarts` | staged-on-both | pass | 1146 | match | 2600 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-npc-story-route` | staged-on-both | pass | 1227 | match | 3980 | yes: outcome:staged-route-npc-v1 |
| `auto/staged-npc-story-states` | staged-on-both | pass | 1191 | match | 3080 | yes: outcome:staged-scene-npc-v1 |
| `auto/staged-otenko-controller` | staged-on-both | pass | 1154 | match | 2060 | yes: outcome:staged-otenko-v1 |
| `auto/staged-otenko-interaction` | staged-on-both | pass | 1064 | match | 1580 | yes: outcome:staged-otenko-v1 |
| `auto/staged-otenko-interaction-input` | staged-on-both | pass | 1152 | match | 2564 | yes: outcome:staged-otenko-v1 |
| `auto/staged-otenko-motion-phases` | staged-on-both | pass | 1141 | match | 2100 | yes: outcome:staged-otenko-v1 |
| `auto/staged-player-cues` | staged-on-both | pass | 1178 | match | 2360 | yes: outcome:staged-player-cue-v1 |
| `auto/staged-pooled-actor` | staged-on-both | pass | 1321 | match | 2572 | yes: outcome:staged-actor-pool-v1 |
| `auto/staged-ratatosk-scene-commands` | staged-on-both | pass | 1298 | match | 3760 | yes: expectedOutcome |
| `auto/staged-reference-queries` | staged-on-both | pass | 1060 | match | 1670 | yes: outcome:staged-results-v1 |
| `auto/staged-registry-bat` | staged-on-both | pass | 1203 | match | 2850 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-crows` | staged-on-both | pass | 1431 | match | 5146 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-ghosts` | staged-on-both | pass | 1735 | match | 7831 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-ghoul` | staged-on-both | pass | 1673 | match | 7171 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-luns` | staged-on-both | pass | 1144 | match | 2790 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-mimic` | staged-on-both | pass | 1301 | match | 3771 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-mummies` | staged-on-both | pass | 1341 | match | 2971 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-octopuses` | staged-on-both | pass | 1174 | match | 2730 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-skeleton-variants` | staged-on-both | pass | 1630 | match | 5646 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-skeletons` | staged-on-both | pass | 1491 | match | 4411 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-slimes` | staged-on-both | pass | 1167 | match | 2730 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-tentacle` | staged-on-both | pass | 1313 | match | 3231 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-registry-vorn` | staged-on-both | pass | 1453 | match | 5316 | yes: outcome:staged-room-actors-v1 |
| `auto/staged-revive` | staged-on-both | pass | 1255 | match | 2240 | yes: outcome:staged-revive-v1 |
| `auto/staged-save-queries` | staged-on-both | pass | 1062 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-save-request` | staged-on-both | pass | 1057 | match | 1820 | yes: outcome:staged-results-v1 |
| `auto/staged-scene-queries` | staged-on-both | pass | 1062 | match | 1640 | yes: outcome:staged-results-v1 |
| `auto/staged-script-selector` | staged-on-both | pass | 1129 | match | 2350 | yes: outcome:staged-selector-v1 |
| `auto/staged-sound-camera-commands` | staged-on-both | pass | 1092 | match | 1830 | yes: outcome:staged-sound-camera-v1 |
| `auto/staged-vanargand-head-modes` | staged-on-both | pass | 1077 | match | 3501 | yes: expectedOutcome |
| `auto/storage-2538-equipped-guard` | play | pass | 1393 | match | 2178 | yes: conformance:storage-equipment |
| `auto/story-actor-3254-dialogue-advance` | play | pass | 1149 | match | 1589 | yes: conformance:story-actor-dialogue |
| `auto/t77` | play | pass | 5153 | match | 732877 | yes: outcome:Reach story 82 in the Hresvelgr room |
| `auto/t77-erased-intro-outcome` | play | pass | 803 | match | 1735 | yes: outcome:Start a new game and reach the opening scene |
| `auto/t77-erased-opening` | play | pass | 1684 | match | 17766 | yes: expectedOutcome |
| `auto/t77-implicit-intro-control` | play | pass | 670 | different | — | — |
| `auto/t77-sealed-prison-outcome` | play | pass | 1674 | match | 16320 | yes: outcome:Finish the opening dream and enter Sealed Prison |
| `auto/tether-ring-3107-box-edge` | play | pass | 1116 | match | 1540 | yes: conformance:tether-ring |
| `auto/tether-ring-3107-gradius-reentry` | play | pass | 1271 | match | 1859 | yes: conformance:tether-ring |
| `auto/time-result-panel` | staged-on-both | pass | 784 | match | 1558 | yes: outcome:staged-panels-v1 |
| `auto/title-otenko-tutorial-outcome` | play | pass | 1155 | match | 2320 | yes: outcome:Play the Direction and Tilt tutorial and continue into the garage |
| `auto/trinity-3931-bomber-wall` | play | pass | 2204 | match | 15492 | yes: conformance:trinity-wall |
| `auto/trinity-before-count-outcome` | play | pass | 1334 | match | 5180 | yes: outcome:Finish the Trinity dialogue and enter the Count approach |
| `auto/tutorial-1480-otenko-curve` | play | pass | 679 | match | 2244 | yes: conformance:tutorial-otenko |
| `auto/tutorial-otenko-controller` | staged-on-both | pass | 614 | match | 1313 | no reviewed outcome |
| `auto/v26` | staged-on-both | pass | 2463 | match | 38436 | yes: expectedOutcome |
| `auto/v29` | play | pass | 2836 | match | 95734 | yes: expectedOutcome |
| `auto/vanargand-6165-sweeping-projectile` | play | pass | 1167 | match | 2149 | yes: conformance:vanargand-sweep |
| `auto/vanargand-6587-shaking-departure` | play | pass | 1544 | match | 6594 | yes: conformance:vanargand-head |
| `auto/vanargand-arena-exit` | staged-on-both | pass | 1173 | match | 1460 | yes: stageWitness |
| `auto/vanargand-coffin-bike-start-prompt` | staged-on-both | pass | 960 | match | 6527 | yes: stageWitness |
| `auto/vanargand-dream-timed-transition` | staged-on-both | pass | 1244 | match | 2195 | yes: stageWitness |
| `auto/vanargand-exit-carmilla-dialogue` | staged-on-both | pass | 1328 | match | 3240 | yes: stageWitness |
| `auto/vanargand-exit-ending-arrival` | staged-on-both | pass | 1520 | match | 8390 | yes: stageWitness |
| `auto/vanargand-head-departure` | play | pass | 1545 | match | 7803 | yes: outcome:portcov-v3 |
| `auto/vanargand-head-ending-outcome` | play | pass | 1346 | match | 4169 | yes: outcome:Follow the Vanargand head scene into story 191 |
| `auto/vanargand-head-foreground` | staged-on-both | pass | 877 | match | 1412 | yes: stageWitness |
| `auto/vanargand-interlude-approach` | staged-on-both | pass | 1100 | match | 1431 | yes: stageWitness |
| `auto/vanargand-paradise-exchange-outcome` | play | pass | 1683 | match | 9751 | yes: outcome:Reach the native Vanargand encounter and trade hits |
| `auto/vanargand-player-defeat` | play | pass | 1194 | match | 2648 | control: outcome also holds in the load-only control (no input after the load) |
| `auto/white-forest-axe-defeat` | play | pass | 2715 | match | 38100 | yes: outcome:portcov-v3 |
| `auto/white-forest-mummy-placement` | staged-on-both | pass | 1133 | match | 1412 | yes: stageWitness |
| `auto/white-forest-outcome` | play | pass | 1185 | match | 1841 | yes: outcome:Continue into White Forest |
| `auto/white-forest-trinity-release` | staged-on-both | pass | 1342 | match | 3000 | yes: stageWitness |
| `auto/white-forest-trinity-wall` | play | pass | 2221 | match | 14252 | yes: outcome:white-forest-trinity-wall-v1 |
| `auto/wireless-result-panel` | staged-on-both | pass | 772 | match | 1403 | yes: stageWitness |
| `auto/wireless-startup-and-exit` | staged-on-both | pass | 938 | match | 1711 | yes: expectedOutcome |
| `auto/world-map-outcome` | play | pass | 747 | match | 1841 | yes: outcome:Continue into the world map |
| `bank/0000` | play | pass | 1137 | match | 1841 | no reviewed outcome |
| `bank/0001` | play | pass | 1157 | match | 1841 | no reviewed outcome |
| `bank/0002` | play | pass | 1052 | match | 1841 | no reviewed outcome |
| `bank/0003` | play | pass | 1096 | match | 1841 | no reviewed outcome |
| `bank/0004` | play | pass | 1110 | match | 1841 | no reviewed outcome |
| `bank/0005` | play | pass | 1121 | match | 1841 | no reviewed outcome |
| `bank/0006` | play | pass | 741 | match | 1841 | no reviewed outcome |
| `bank/0007` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `bank/0008` | play | pass | 747 | match | 1841 | no reviewed outcome |
| `bank/0009` | play | pass | 1016 | match | 1841 | no reviewed outcome |
| `bank/0010` | play | pass | 1079 | match | 1841 | no reviewed outcome |
| `bank/0011` | play | pass | 1105 | match | 1841 | no reviewed outcome |
| `bank/0012` | play | pass | 1105 | match | 1841 | no reviewed outcome |
| `bank/0013` | play | pass | 1123 | match | 1841 | no reviewed outcome |
| `bank/0014` | play | pass | 1150 | match | 1841 | no reviewed outcome |
| `bank/0015` | play | pass | 1202 | match | 1841 | no reviewed outcome |
| `bank/0016` | play | pass | 1177 | match | 1841 | no reviewed outcome |
| `bank/0017` | play | pass | 745 | match | 1841 | no reviewed outcome |
| `bank/0018` | play | pass | 747 | match | 1841 | no reviewed outcome |
| `bank/0019` | play | pass | 1144 | match | 1841 | no reviewed outcome |
| `bank/0021` | play | pass | 1111 | match | 1841 | no reviewed outcome |
| `bank/0022` | play | pass | 1203 | match | 1841 | no reviewed outcome |
| `bank/0023` | play | pass | 1231 | match | 1841 | no reviewed outcome |
| `bank/0024` | play | pass | 1200 | match | 1841 | no reviewed outcome |
| `bank/0025` | play | pass | 1192 | match | 1841 | no reviewed outcome |
| `bank/0026` | play | pass | 1064 | match | 1841 | no reviewed outcome |
| `bank/0027` | play | pass | 745 | match | 1841 | no reviewed outcome |
| `bank/0028` | play | pass | 747 | match | 1841 | no reviewed outcome |
| `bank/0029` | play | pass | 1106 | match | 1841 | no reviewed outcome |
| `bank/0030` | play | pass | 1185 | match | 1841 | no reviewed outcome |
| `bank/0031` | play | pass | 1080 | match | 1841 | no reviewed outcome |
| `bank/0032` | play | pass | 1148 | match | 1841 | no reviewed outcome |
| `bank/0033` | play | pass | 1174 | match | 1841 | no reviewed outcome |
| `bank/0034` | play | pass | 1199 | match | 1841 | no reviewed outcome |
| `bank/0035` | play | pass | 1195 | match | 1841 | no reviewed outcome |
| `bank/0036` | play | pass | 745 | match | 1841 | no reviewed outcome |
| `bank/0037` | play | pass | 747 | match | 1841 | no reviewed outcome |
| `bank/0038` | play | pass | 1032 | match | 1841 | no reviewed outcome |
| `bank/0039` | play | pass | 1235 | match | 1841 | no reviewed outcome |
| `bank/0040` | play | pass | 1108 | match | 1841 | no reviewed outcome |
| `bank/0041` | play | pass | 1053 | match | 1841 | no reviewed outcome |
| `bank/0042` | play | pass | 1141 | match | 1841 | no reviewed outcome |
| `bank/0043` | play | pass | 1117 | match | 1841 | no reviewed outcome |
| `bank/0044` | play | pass | 1265 | match | 1841 | no reviewed outcome |
| `bank/0045` | play | pass | 1192 | match | 1841 | no reviewed outcome |
| `bank/0046` | play | pass | 1316 | match | 1841 | no reviewed outcome |
| `bank/0047` | play | pass | 1260 | match | 1841 | no reviewed outcome |
| `bank/0048` | play | pass | 1177 | match | 1841 | no reviewed outcome |
| `bank/0049` | play | pass | 745 | match | 1841 | no reviewed outcome |
| `bank/0050` | play | pass | 747 | match | 1841 | no reviewed outcome |
| `bank/0051` | play | pass | 1179 | match | 1841 | no reviewed outcome |
| `bank/0052` | play | pass | 786 | match | 1841 | no reviewed outcome |
| `bank/0053` | play | pass | 989 | match | 1841 | no reviewed outcome |
| `bank/0054` | play | pass | 1120 | match | 1841 | no reviewed outcome |
| `bank/0055` | play | pass | 1141 | match | 1841 | no reviewed outcome |
| `bank/0056` | play | pass | 1123 | match | 1841 | no reviewed outcome |
| `bank/0057` | play | pass | 989 | match | 1841 | no reviewed outcome |
| `bank/0058` | play | pass | 1112 | match | 1841 | no reviewed outcome |
| `bank/0059` | play | pass | 1141 | match | 1841 | no reviewed outcome |
| `bank/0060` | play | pass | 1112 | match | 1841 | no reviewed outcome |
| `bank/0061` | play | pass | 1139 | match | 1841 | no reviewed outcome |
| `bank/0062` | play | pass | 1142 | match | 1841 | no reviewed outcome |
| `bank/0063` | play | pass | 1073 | match | 1841 | no reviewed outcome |
| `bank/0064` | play | pass | 1133 | match | 1841 | no reviewed outcome |
| `bank/0065` | play | pass | 1280 | match | 1841 | no reviewed outcome |
| `bank/0066` | play | pass | 744 | match | 1841 | no reviewed outcome |
| `bank/0067` | play | pass | 747 | match | 1841 | no reviewed outcome |
| `bank/0068` | play | pass | 1058 | match | 1841 | no reviewed outcome |
| `bank/0069` | play | pass | 1205 | match | 1841 | no reviewed outcome |
| `bank/0070` | play | pass | 1241 | match | 1841 | no reviewed outcome |
| `bank/0071` | play | pass | 869 | match | 1841 | no reviewed outcome |
| `bank/0072` | play | pass | 892 | match | 1841 | no reviewed outcome |
| `bank/0073` | play | pass | 1020 | match | 1841 | no reviewed outcome |
| `bank/0074` | play | pass | 1241 | match | 1841 | no reviewed outcome |
| `bank/0075` | play | pass | 869 | match | 1841 | no reviewed outcome |
| `bank/0076` | play | pass | 892 | match | 1841 | no reviewed outcome |
| `bank/0077` | play | pass | 1041 | match | 1841 | no reviewed outcome |
| `bank/0078` | play | pass | 1241 | match | 1841 | no reviewed outcome |
| `bank/0082` | play | pass | 1241 | match | 1841 | no reviewed outcome |
| `bank/0083` | play | pass | 869 | match | 1841 | no reviewed outcome |
| `bank/0084` | play | pass | 892 | match | 1841 | no reviewed outcome |
| `bank/0085` | play | pass | 1080 | match | 1841 | no reviewed outcome |
| `bank/0086` | play | pass | 782 | match | 1841 | no reviewed outcome |
| `checkpoint/ancient-tree` | play | pass | 1144 | match | 1841 | no reviewed outcome |
| `checkpoint/ancient-tree-inventory-glyph` | play | pass | 1157 | match | 1750 | no reviewed outcome |
| `checkpoint/credits` | play | pass | 782 | match | 1841 | no reviewed outcome |
| `checkpoint/dark-castle` | play | pass | 1120 | match | 1841 | no reviewed outcome |
| `checkpoint/lifeless-town-after-armor` | play | pass | 1240 | match | 2201 | no reviewed outcome |
| `checkpoint/lifeless-town-reset` | play | pass | 1048 | match | 3373 | no reviewed outcome |
| `checkpoint/lifeless-town-swords` | play | pass | 1183 | match | 2049 | no reviewed outcome |
| `checkpoint/lost-paradise` | play | pass | 1205 | match | 1841 | no reviewed outcome |
| `checkpoint/pirate-island` | play | pass | 1235 | match | 1841 | no reviewed outcome |
| `checkpoint/san-miguel` | play | pass | 746 | match | 1841 | no reviewed outcome |
| `checkpoint/sealed-prison` | play | pass | 1052 | match | 1841 | no reviewed outcome |
| `checkpoint/white-forest` | play | pass | 1185 | match | 1841 | no reviewed outcome |
| `checkpoint/world-map` | play | pass | 747 | match | 1841 | no reviewed outcome |
| `example/ghoul` | port-only | pass | 1271 | port-only | — | — |
| `example/menu` | port-only | pass | 1105 | port-only | — | — |
| `example/props-and-projectiles` | port-only | pass | 1143 | port-only | — | — |
| `example/replay` | play | pass | 1055 | match | 1730 | no reviewed outcome |
| `example/script-and-c` | port-only | pass | 1124 | port-only | — | — |
| `example/solar-bank` | play | pass | 741 | match | 2296 | no reviewed outcome |
| `menu/accessory shop` | port-only | pass | 1128 | port-only | — | — |
| `menu/collection book` | port-only | pass | 1095 | port-only | — | — |
| `menu/forging book` | port-only | pass | 1115 | port-only | — | — |
| `menu/item shop` | port-only | pass | 1129 | port-only | — | — |
| `menu/link lobby` | port-only | pass | 1107 | port-only | — | — |
| `menu/link save` | port-only | pass | 1108 | port-only | — | — |
| `menu/monster book` | port-only | pass | 1105 | port-only | — | — |
| `menu/pause/accessory` | play | pass | 1142 | match | 1828 | no reviewed outcome |
| `menu/pause/config` | play | pass | 1152 | match | 1828 | no reviewed outcome |
| `menu/pause/items` | play | pass | 1100 | match | 1756 | no reviewed outcome |
| `menu/pause/map` | play | pass | 1126 | match | 1774 | no reviewed outcome |
| `menu/pause/save` | play | pass | 1133 | match | 1792 | no reviewed outcome |
| `menu/pause/sleep` | play | pass | 1135 | match | 1810 | no reviewed outcome |
| `menu/pause/solar gun` | play | pass | 1118 | match | 1792 | no reviewed outcome |
| `menu/pause/status` | play | pass | 1170 | match | 1846 | no reviewed outcome |
| `menu/pause/sword` | play | pass | 1132 | match | 1810 | no reviewed outcome |
| `menu/pause/valuables` | play | pass | 1104 | match | 1774 | no reviewed outcome |
| `menu/weapon shop` | port-only | pass | 1130 | port-only | — | — |
| `staged/01A2` | staged-on-both | pass | 1135 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/0314` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/056E` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/05A5` | staged-on-both | pass | 1339 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/0866` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/0AC7` | staged-on-both | pass | 1238 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/0B50` | staged-on-both | pass | 1117 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/0BFE` | port-only | hang | 0 | unavailable | — | — |
| `staged/0E37` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/0F87` | staged-on-both | pass | 1105 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/12C4` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/1488` | staged-on-both | pass | 1143 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/15DE` | staged-on-both | pass | 1084 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/162E` | staged-on-both | pass | 1113 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/1744` | staged-on-both | pass | 1185 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/1745` | staged-on-both | pass | 1208 | match | 2298 | yes: outcome:staged-scene-v1 |
| `staged/1909` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/1C82` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/1E93` | staged-on-both | pass | 1306 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2388` | staged-on-both | pass | 1111 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2687` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2734` | staged-on-both | pass | 1084 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/286F` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/287D` | staged-on-both | pass | 1123 | match | 2321 | yes: outcome:staged-task-v1 |
| `staged/28CB` | staged-on-both | pass | 1107 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2B8C` | staged-on-both | pass | 1237 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/2C8A` | staged-on-both | pass | 1105 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/2D30` | staged-on-both | pass | 1295 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/2FA5` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/30AC` | port-only | pass | 1139 | port-only | — | — |
| `staged/33FF` | port-only | pass | 1147 | port-only | — | — |
| `staged/34EA` | staged-on-both | pass | 1135 | match | 2370 | yes: outcome:staged-task-v1 |
| `staged/377D` | staged-on-both | pass | 1093 | match | 2373 | no reviewed outcome |
| `staged/382F` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3960` | port-only | pass | 1144 | port-only | — | — |
| `staged/3A31` | port-only | hang | 0 | unavailable | — | — |
| `staged/3C9F` | staged-on-both | pass | 1241 | match | 2345 | yes: outcome:staged-task-v1 |
| `staged/3D38` | staged-on-both | pass | 1141 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/3D64` | staged-on-both | pass | 1092 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3D91` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3DB0` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3DF7` | staged-on-both | pass | 1116 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3F74` | staged-on-both | pass | 1112 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/3F99` | staged-on-both | pass | 1236 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/4063` | staged-on-both | pass | 1165 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/4383` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/44BC` | staged-on-both | pass | 1200 | match | 2345 | yes: outcome:staged-task-v1 |
| `staged/472E` | staged-on-both | pass | 1084 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4759` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4963` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4CD8` | staged-on-both | pass | 1160 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/4D4D` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4DDF` | staged-on-both | pass | 1102 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/4E69` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/5153` | staged-on-both | pass | 1169 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/52BF` | staged-on-both | pass | 1130 | match | 2314 | yes: outcome:staged-task-v1 |
| `staged/55C2` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/55E9` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/5734` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/5856` | staged-on-both | pass | 1128 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/5941` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/5CBB` | port-only | hang | 0 | unavailable | — | — |
| `staged/6273` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/62C5` | staged-on-both | pass | 1094 | match | 2373 | no reviewed outcome |
| `staged/648F` | port-only | hang | 0 | unavailable | — | — |
| `staged/680E` | staged-on-both | pass | 1204 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/6913` | staged-on-both | pass | 1183 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/6A37` | staged-on-both | pass | 1137 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/70B6` | staged-on-both | pass | 1174 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/71BA` | staged-on-both | pass | 1085 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/723E` | staged-on-both | pass | 1093 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7314` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/73FE` | staged-on-both | pass | 1092 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/778B` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/794C` | staged-on-both | pass | 1084 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7BBC` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7C56` | staged-on-both | pass | 1302 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/7C62` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/7CA2` | staged-on-both | pass | 1148 | match | 2314 | yes: outcome:staged-task-v1 |
| `staged/80E2` | staged-on-both | pass | 1096 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/8192` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/82B7` | staged-on-both | pass | 1088 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/8337` | staged-on-both | pass | 1151 | match | 2373 | no reviewed outcome |
| `staged/84CF` | staged-on-both | pass | 1128 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/87E4` | staged-on-both | pass | 1238 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/8EA3` | staged-on-both | pass | 1134 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/8ECD` | staged-on-both | pass | 1102 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/8FCC` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9053` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9066` | staged-on-both | pass | 1092 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/917F` | staged-on-both | pass | 1137 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9284` | staged-on-both | pass | 1130 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/92BE` | staged-on-both | pass | 1089 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/9519` | staged-on-both | pass | 1120 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9531` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/95A8` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/95F8` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/96CD` | port-only | hang | 0 | unavailable | — | — |
| `staged/975E` | staged-on-both | pass | 1097 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/98CB` | staged-on-both | pass | 1100 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/98EC` | staged-on-both | pass | 1344 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/99CA` | staged-on-both | pass | 1093 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/9C24` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9CC2` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/9E8D` | staged-on-both | pass | 1218 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/A046` | staged-on-both | pass | 1131 | match | 2289 | yes: outcome:staged-task-v1 |
| `staged/A2DB` | staged-on-both | pass | 1130 | match | 2314 | yes: outcome:staged-task-v1 |
| `staged/A4FC` | staged-on-both | pass | 1117 | match | 2373 | no reviewed outcome |
| `staged/A628` | staged-on-both | pass | 1092 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/A67B` | port-only | hang | 0 | unavailable | — | — |
| `staged/A8CB` | staged-on-both | pass | 1134 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/A8F1` | staged-on-both | pass | 1092 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/ACE3` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/AD03` | staged-on-both | pass | 1281 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/AEB2` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/AF33` | staged-on-both | pass | 1096 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B06E` | staged-on-both | pass | 1121 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B0BC` | port-only | hang | 0 | unavailable | — | — |
| `staged/B164` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/B3D1` | staged-on-both | pass | 1099 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B426` | staged-on-both | pass | 1201 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/B4B4` | staged-on-both | pass | 1084 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B639` | staged-on-both | pass | 1084 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/B87B` | staged-on-both | pass | 1114 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/BB34` | staged-on-both | pass | 1133 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/BCD2` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/BD3D` | staged-on-both | pass | 1127 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/BEF5` | staged-on-both | pass | 1187 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/C077` | staged-on-both | pass | 1311 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/C0B0` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/C281` | staged-on-both | pass | 1210 | match | 2289 | yes: outcome:staged-task-v1 |
| `staged/C3BC` | staged-on-both | pass | 1214 | match | 2345 | yes: outcome:staged-room-v1 |
| `staged/C419` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C438` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C52A` | staged-on-both | pass | 1096 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C60F` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/C946` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/CBB0` | staged-on-both | pass | 1116 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/CC28` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/CCD3` | staged-on-both | pass | 1164 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/CF58` | staged-on-both | pass | 1095 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/CFD2` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D017` | staged-on-both | pass | 1214 | match | 2345 | yes: outcome:staged-task-v1 |
| `staged/D3A9` | staged-on-both | pass | 1084 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D459` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D53D` | staged-on-both | pass | 1091 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D854` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/D972` | staged-on-both | pass | 1216 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/D9D3` | staged-on-both | pass | 1089 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DA0B` | staged-on-both | pass | 1167 | match | 2329 | yes: outcome:staged-task-v1 |
| `staged/DA0E` | staged-on-both | pass | 1126 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DB8D` | staged-on-both | pass | 1171 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DC21` | staged-on-both | pass | 1095 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/DFC6` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/DFDC` | staged-on-both | pass | 1247 | match | 2373 | yes: outcome:staged-room-v1 |
| `staged/E00D` | staged-on-both | pass | 1097 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E02A` | staged-on-both | pass | 1094 | match | 2373 | no reviewed outcome |
| `staged/E02E` | staged-on-both | pass | 1150 | match | 2342 | yes: outcome:staged-task-v1 |
| `staged/E043` | staged-on-both | pass | 1130 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E131` | staged-on-both | pass | 1277 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/E28B` | staged-on-both | pass | 1084 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E435` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E7BC` | staged-on-both | pass | 1097 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E881` | staged-on-both | pass | 1203 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/E9D3` | staged-on-both | pass | 1111 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/EC71` | staged-on-both | pass | 1169 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/EF66` | staged-on-both | pass | 1087 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F04B` | staged-on-both | pass | 1102 | match | 2373 | no reviewed outcome |
| `staged/F083` | staged-on-both | pass | 1142 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F156` | staged-on-both | pass | 1094 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F1F9` | staged-on-both | pass | 1149 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F246` | staged-on-both | pass | 1118 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/F3E4` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F41A` | staged-on-both | pass | 1096 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F426` | staged-on-both | pass | 1153 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F5EB` | staged-on-both | pass | 1086 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F639` | staged-on-both | pass | 1153 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F6D3` | staged-on-both | pass | 1088 | match | 2373 | yes: outcome:staged-task-v1 |
| `staged/F836` | staged-on-both | pass | 1349 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/F86E` | port-only | hang | 0 | unavailable | — | — |
| `staged/F8BE` | staged-on-both | pass | 1192 | match | 2317 | yes: outcome:staged-room-v1 |
| `staged/FB8C` | staged-on-both | pass | 1084 | match | 2373 | no reviewed outcome |
| `staged/FE92` | staged-on-both | pass | 1141 | match | 2317 | yes: outcome:staged-task-v1 |
| `staged/FEBB` | staged-on-both | pass | 1090 | match | 2373 | yes: outcome:staged-task-v1 |
