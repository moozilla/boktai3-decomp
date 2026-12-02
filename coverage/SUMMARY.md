# Source port coverage

Tags: #port #coverage #tooling

- **Entered on the port:** 60.60% (6,899 / 11,384) of the function symbol inventory.
- **Entered with ROM agreement:** 58.16% (6,621 / 11,384) of the function symbol inventory.

The C progress inventory is 59.41% (7,016 / 11,810) entered and 56.99% (6,731 / 11,810) entered with agreement. The ledger includes all 11,835 unique addresses from the two inventories.

48 shim or replacement trace IDs ran. Their evidence is listed in [trace.tsv](trace.tsv).

Strict agreement requires a completed `portcov-v3` interval, equality at every input poll, and entry of the original body on each executor before the closing observation. The ledger retains the shortest passing witness per function, measured in input polls.

| Inventory | Baseline entered | Strict entered | Baseline with agreement | Strict with agreement |
|---|---:|---:|---:|---:|
| Function symbols | 59.35% (6,756 / 11,384) | 60.60% (6,899 / 11,384) | 41.33% (4,705 / 11,384) | 58.16% (6,621 / 11,384) |
| C progress | 57.98% (6,847 / 11,810) | 59.41% (7,016 / 11,810) | 40.25% (4,753 / 11,810) | 56.99% (6,731 / 11,810) |

**Under half their blocks run:** 319 entered functions. This counts pre-optimization LLVM IR blocks across the whole port run union.

| Category | Functions | Entered | With ROM agreement |
|---|---:|---:|---:|
| Intentional assembly | 25 | 0.00% (0 / 25) | 0.00% (0 / 25) |
| Engine core | 968 | 74.69% (723 / 968) | 73.86% (715 / 968) |
| Effects and presentation | 1,558 | 55.65% (867 / 1,558) | 51.35% (800 / 1,558) |
| Field objects and hazards | 1,046 | 68.55% (717 / 1,046) | 62.62% (655 / 1,046) |
| Menus, HUD and dialogue | 2,016 | 70.98% (1,431 / 2,016) | 68.95% (1,390 / 2,016) |
| Minigames | 122 | 56.56% (69 / 122) | 56.56% (69 / 122) |
| Scene actors and NPCs | 1,982 | 52.52% (1,041 / 1,982) | 50.81% (1,007 / 1,982) |
| Link and wireless | 622 | 35.53% (221 / 622) | 33.76% (210 / 622) |
| Monsters | 1,501 | 66.16% (993 / 1,501) | 63.09% (947 / 1,501) |
| Player | 736 | 46.74% (344 / 736) | 45.38% (334 / 736) |
| Bosses | 717 | 47.84% (343 / 717) | 47.14% (338 / 717) |
| Hardware, time and save | 244 | 71.72% (175 / 244) | 71.72% (175 / 244) |
| Libraries | 298 | 30.87% (92 / 298) | 30.54% (91 / 298) |

## Coverage by recipe set

Counts are cumulative on the C progress inventory.

| Recipe set | Entered | Gain | With ROM agreement | Gain |
|---|---:|---:|---:|---:|
| Testbench | 40.07% (4,732 / 11,810) | +40.07 pp | 10.97% (1,296 / 11,810) | +10.97 pp |
| Also checkpoint and bank movies | 43.88% (5,182 / 11,810) | +3.81 pp | 25.01% (2,954 / 11,810) | +14.04 pp |
| Also archived Autopilot | 59.41% (7,016 / 11,810) | +15.53 pp | 56.99% (6,731 / 11,810) | +31.98 pp |

370 replays. ROM evidence: 172 match, 198 port-only.


| Recipe | Evidence | Port result | Trace IDs | ROM result | Agrees through tick |
|---|---|---|---:|---|---:|
| `actor/01A2` | port-only | pass | 1119 | port-only | — |
| `actor/0314` | port-only | pass | 1098 | port-only | — |
| `actor/056E` | port-only | pass | 1092 | port-only | — |
| `actor/05A5` | port-only | pass | 1346 | port-only | — |
| `actor/0866` | port-only | pass | 1087 | port-only | — |
| `actor/0AC7` | port-only | pass | 1246 | port-only | — |
| `actor/0B50` | port-only | pass | 1120 | port-only | — |
| `actor/0BFE` | port-only | pass | 1119 | port-only | — |
| `actor/0E37` | port-only | pass | 1087 | port-only | — |
| `actor/0F87` | port-only | pass | 1108 | port-only | — |
| `actor/12C4` | port-only | pass | 1092 | port-only | — |
| `actor/1488` | port-only | pass | 1146 | port-only | — |
| `actor/15DE` | port-only | pass | 1087 | port-only | — |
| `actor/162E` | port-only | pass | 1116 | port-only | — |
| `actor/1744` | port-only | pass | 1202 | port-only | — |
| `actor/1745` | port-only | pass | 1211 | port-only | — |
| `actor/1909` | port-only | pass | 1093 | port-only | — |
| `actor/1C82` | port-only | pass | 1090 | port-only | — |
| `actor/1E93` | port-only | pass | 1316 | port-only | — |
| `actor/2388` | port-only | pass | 1114 | port-only | — |
| `actor/2687` | port-only | pass | 1097 | port-only | — |
| `actor/2734` | port-only | pass | 1087 | port-only | — |
| `actor/286F` | port-only | pass | 1093 | port-only | — |
| `actor/287D` | port-only | pass | 1126 | port-only | — |
| `actor/28CB` | port-only | pass | 1110 | port-only | — |
| `actor/2B8C` | port-only | pass | 1240 | port-only | — |
| `actor/2C8A` | port-only | pass | 1119 | port-only | — |
| `actor/2D30` | port-only | pass | 1298 | port-only | — |
| `actor/2FA5` | port-only | pass | 1092 | port-only | — |
| `actor/30AC` | port-only | pass | 1142 | port-only | — |
| `actor/33FF` | port-only | pass | 1150 | port-only | — |
| `actor/34EA` | port-only | pass | 1138 | port-only | — |
| `actor/377D` | port-only | pass | 1097 | port-only | — |
| `actor/382F` | port-only | pass | 1090 | port-only | — |
| `actor/3960` | port-only | pass | 1147 | port-only | — |
| `actor/3A31` | port-only | pass | 1114 | port-only | — |
| `actor/3C9F` | port-only | pass | 1244 | port-only | — |
| `actor/3D38` | port-only | pass | 1138 | port-only | — |
| `actor/3D64` | port-only | pass | 1095 | port-only | — |
| `actor/3D91` | port-only | pass | 1090 | port-only | — |
| `actor/3DB0` | port-only | pass | 1093 | port-only | — |
| `actor/3DF7` | port-only | pass | 1119 | port-only | — |
| `actor/3F74` | port-only | pass | 1115 | port-only | — |
| `actor/3F99` | port-only | pass | 1254 | port-only | — |
| `actor/4063` | port-only | pass | 1168 | port-only | — |
| `actor/4383` | port-only | pass | 1094 | port-only | — |
| `actor/44BC` | port-only | pass | 1203 | port-only | — |
| `actor/472E` | port-only | pass | 1087 | port-only | — |
| `actor/4759` | port-only | pass | 1093 | port-only | — |
| `actor/4963` | port-only | pass | 1091 | port-only | — |
| `actor/4CD8` | port-only | pass | 1164 | port-only | — |
| `actor/4D4D` | port-only | pass | 1098 | port-only | — |
| `actor/4DDF` | port-only | pass | 1105 | port-only | — |
| `actor/4E69` | port-only | pass | 1087 | port-only | — |
| `actor/5153` | port-only | pass | 1160 | port-only | — |
| `actor/52BF` | port-only | pass | 1133 | port-only | — |
| `actor/55C2` | port-only | pass | 1090 | port-only | — |
| `actor/55E9` | port-only | pass | 1090 | port-only | — |
| `actor/5734` | port-only | pass | 1097 | port-only | — |
| `actor/5856` | port-only | pass | 1131 | port-only | — |
| `actor/5941` | port-only | pass | 1087 | port-only | — |
| `actor/5CBB` | port-only | pass | 1102 | port-only | — |
| `actor/6273` | port-only | pass | 1087 | port-only | — |
| `actor/62C5` | port-only | pass | 1097 | port-only | — |
| `actor/648F` | port-only | pass | 1101 | port-only | — |
| `actor/680E` | port-only | pass | 1232 | port-only | — |
| `actor/6913` | port-only | pass | 1235 | port-only | — |
| `actor/6A37` | port-only | pass | 1140 | port-only | — |
| `actor/70B6` | port-only | pass | 1177 | port-only | — |
| `actor/71BA` | port-only | pass | 1088 | port-only | — |
| `actor/723E` | port-only | pass | 1096 | port-only | — |
| `actor/7314` | port-only | pass | 1098 | port-only | — |
| `actor/73FE` | port-only | pass | 1095 | port-only | — |
| `actor/778B` | port-only | pass | 1094 | port-only | — |
| `actor/794C` | port-only | pass | 1087 | port-only | — |
| `actor/7BBC` | port-only | pass | 1091 | port-only | — |
| `actor/7C56` | port-only | pass | 1305 | port-only | — |
| `actor/7C62` | port-only | pass | 1093 | port-only | — |
| `actor/7CA2` | port-only | pass | 1151 | port-only | — |
| `actor/7F5E` | play | pass | 741 | match | 2296 |
| `actor/80E2` | port-only | pass | 1133 | port-only | — |
| `actor/8192` | port-only | pass | 1093 | port-only | — |
| `actor/82B7` | port-only | pass | 1091 | port-only | — |
| `actor/8337` | port-only | pass | 1154 | port-only | — |
| `actor/84CF` | port-only | pass | 1131 | port-only | — |
| `actor/87E4` | port-only | pass | 1245 | port-only | — |
| `actor/8EA3` | port-only | pass | 1137 | port-only | — |
| `actor/8ECD` | port-only | pass | 1105 | port-only | — |
| `actor/8FCC` | port-only | pass | 1090 | port-only | — |
| `actor/9053` | port-only | pass | 1094 | port-only | — |
| `actor/9066` | port-only | pass | 1095 | port-only | — |
| `actor/917F` | port-only | pass | 1140 | port-only | — |
| `actor/9284` | port-only | pass | 1133 | port-only | — |
| `actor/92BE` | port-only | pass | 1092 | port-only | — |
| `actor/9519` | port-only | pass | 1123 | port-only | — |
| `actor/9531` | port-only | pass | 1091 | port-only | — |
| `actor/95A8` | port-only | pass | 1092 | port-only | — |
| `actor/95F8` | port-only | pass | 1093 | port-only | — |
| `actor/96CD` | port-only | pass | 1095 | port-only | — |
| `actor/975E` | port-only | pass | 1100 | port-only | — |
| `actor/98CB` | port-only | pass | 1103 | port-only | — |
| `actor/98EC` | port-only | pass | 1351 | port-only | — |
| `actor/99CA` | port-only | pass | 1096 | port-only | — |
| `actor/9C24` | port-only | pass | 1097 | port-only | — |
| `actor/9CC2` | port-only | pass | 1091 | port-only | — |
| `actor/9E8D` | port-only | pass | 1221 | port-only | — |
| `actor/A046` | port-only | pass | 1134 | port-only | — |
| `actor/A2DB` | port-only | pass | 1133 | port-only | — |
| `actor/A4FC` | port-only | pass | 1134 | port-only | — |
| `actor/A628` | port-only | pass | 1095 | port-only | — |
| `actor/A67B` | port-only | pass | 1096 | port-only | — |
| `actor/A8CB` | port-only | pass | 1137 | port-only | — |
| `actor/A8F1` | port-only | pass | 1095 | port-only | — |
| `actor/AB8E` | play | pass | 1091 | match | 2296 |
| `actor/ACE3` | port-only | pass | 1091 | port-only | — |
| `actor/AD03` | port-only | pass | 1288 | port-only | — |
| `actor/AEB2` | port-only | pass | 1091 | port-only | — |
| `actor/AF33` | port-only | pass | 1097 | port-only | — |
| `actor/B06E` | port-only | pass | 1124 | port-only | — |
| `actor/B0BC` | port-only | pass | 1124 | port-only | — |
| `actor/B164` | port-only | pass | 1087 | port-only | — |
| `actor/B3D1` | port-only | pass | 1102 | port-only | — |
| `actor/B426` | port-only | pass | 1204 | port-only | — |
| `actor/B4B4` | port-only | pass | 1087 | port-only | — |
| `actor/B639` | port-only | pass | 1087 | port-only | — |
| `actor/B87B` | port-only | pass | 1117 | port-only | — |
| `actor/BB34` | port-only | pass | 1136 | port-only | — |
| `actor/BCD2` | port-only | pass | 1091 | port-only | — |
| `actor/BD3D` | port-only | pass | 1130 | port-only | — |
| `actor/BEF5` | port-only | pass | 1243 | port-only | — |
| `actor/C077` | port-only | pass | 1313 | port-only | — |
| `actor/C0B0` | port-only | pass | 1087 | port-only | — |
| `actor/C281` | port-only | pass | 1213 | port-only | — |
| `actor/C3BC` | port-only | pass | 1223 | port-only | — |
| `actor/C419` | port-only | pass | 1090 | port-only | — |
| `actor/C438` | port-only | pass | 1091 | port-only | — |
| `actor/C52A` | port-only | pass | 1099 | port-only | — |
| `actor/C60F` | port-only | pass | 1090 | port-only | — |
| `actor/C946` | port-only | pass | 1098 | port-only | — |
| `actor/CBB0` | port-only | pass | 1119 | port-only | — |
| `actor/CC28` | port-only | pass | 1087 | port-only | — |
| `actor/CCD3` | port-only | pass | 1217 | port-only | — |
| `actor/CF58` | port-only | pass | 1098 | port-only | — |
| `actor/CFD2` | port-only | pass | 1098 | port-only | — |
| `actor/D017` | port-only | pass | 1217 | port-only | — |
| `actor/D3A9` | port-only | pass | 1087 | port-only | — |
| `actor/D459` | port-only | pass | 1120 | port-only | — |
| `actor/D53D` | port-only | pass | 1094 | port-only | — |
| `actor/D854` | port-only | pass | 1087 | port-only | — |
| `actor/D972` | port-only | pass | 1219 | port-only | — |
| `actor/D9D3` | port-only | pass | 1092 | port-only | — |
| `actor/DA0B` | port-only | pass | 1170 | port-only | — |
| `actor/DA0E` | port-only | pass | 1129 | port-only | — |
| `actor/DB8D` | port-only | pass | 1173 | port-only | — |
| `actor/DC21` | port-only | pass | 1098 | port-only | — |
| `actor/DFC6` | port-only | pass | 1087 | port-only | — |
| `actor/DFDC` | port-only | pass | 1304 | port-only | — |
| `actor/E00D` | port-only | pass | 1100 | port-only | — |
| `actor/E02A` | port-only | pass | 1117 | port-only | — |
| `actor/E02E` | port-only | pass | 1153 | port-only | — |
| `actor/E043` | port-only | pass | 1133 | port-only | — |
| `actor/E131` | port-only | pass | 1280 | port-only | — |
| `actor/E28B` | port-only | pass | 1087 | port-only | — |
| `actor/E435` | port-only | pass | 1093 | port-only | — |
| `actor/E7BC` | port-only | pass | 1100 | port-only | — |
| `actor/E881` | port-only | pass | 1206 | port-only | — |
| `actor/E9D3` | port-only | pass | 1114 | port-only | — |
| `actor/EC71` | port-only | pass | 1172 | port-only | — |
| `actor/EF66` | port-only | pass | 1090 | port-only | — |
| `actor/F04B` | port-only | pass | 1105 | port-only | — |
| `actor/F083` | port-only | pass | 1136 | port-only | — |
| `actor/F156` | port-only | pass | 1097 | port-only | — |
| `actor/F1F9` | port-only | pass | 1137 | port-only | — |
| `actor/F246` | port-only | pass | 1121 | port-only | — |
| `actor/F3E4` | port-only | pass | 1093 | port-only | — |
| `actor/F41A` | port-only | pass | 1133 | port-only | — |
| `actor/F426` | port-only | pass | 1158 | port-only | — |
| `actor/F5EB` | port-only | pass | 1089 | port-only | — |
| `actor/F639` | port-only | pass | 1156 | port-only | — |
| `actor/F6D3` | port-only | pass | 1091 | port-only | — |
| `actor/F836` | port-only | pass | 1352 | port-only | — |
| `actor/F86E` | port-only | pass | 1092 | port-only | — |
| `actor/F8BE` | port-only | pass | 1195 | port-only | — |
| `actor/FB8C` | port-only | pass | 1087 | port-only | — |
| `actor/FE92` | port-only | pass | 1130 | port-only | — |
| `actor/FEBB` | port-only | pass | 1093 | port-only | — |
| `actor/native:scene-particle` | port-only | pass | 1097 | port-only | — |
| `actor/native:scene-projectile` | port-only | pass | 1103 | port-only | — |
| `auto/axe-room-intro-transition` | staged-on-both | pass | 1292 | match | 1647 |
| `auto/axe-room-white-forest` | staged-on-both | pass | 1154 | match | 1836 |
| `auto/b26` | play | pass | 2466 | match | 38406 |
| `auto/b29` | play | pass | 2836 | match | 95704 |
| `auto/b29s` | play | pass | 2915 | match | 132486 |
| `auto/b35` | play | pass | 2905 | match | 136673 |
| `auto/b36` | play | pass | 2905 | match | 136673 |
| `auto/b37` | play | pass | 2962 | match | 135899 |
| `auto/b38` | play | pass | 2976 | match | 138932 |
| `auto/b40` | play | pass | 3233 | match | 205651 |
| `auto/b44` | play | pass | 3248 | match | 212210 |
| `auto/cannon-battery-configuration` | staged-on-both | pass | 848 | match | 1731 |
| `auto/catalog-collection-menu` | staged-on-both | pass | 837 | match | 1729 |
| `auto/collection-book-navigation` | staged-on-both | pass | 829 | match | 1458 |
| `auto/course-selection-panel` | staged-on-both | pass | 878 | match | 1746 |
| `auto/dark-castle-armor-combat-palette` | staged-on-both | pass | 1243 | match | 1676 |
| `auto/dark-generator-control-panel` | staged-on-both | pass | 1184 | match | 1838 |
| `auto/dark-loan-confirmation` | staged-on-both | pass | 795 | match | 1712 |
| `auto/encoded-record-message-menu` | staged-on-both | pass | 842 | match | 1739 |
| `auto/five-slot-spark-burst` | staged-on-both | pass | 794 | match | 1445 |
| `auto/forging-book-navigation` | staged-on-both | pass | 773 | match | 1414 |
| `auto/link-connection-panel-disconnected` | staged-on-both | pass | 788 | match | 1404 |
| `auto/link-connection-record-panel` | staged-on-both | pass | 854 | match | 1462 |
| `auto/link-lobby-screen` | staged-on-both | pass | 770 | match | 1403 |
| `auto/link-record-panel-no-session` | staged-on-both | pass | 764 | match | 1403 |
| `auto/link-score-panel` | staged-on-both | pass | 778 | match | 1404 |
| `auto/link-session-record-menu` | staged-on-both | pass | 918 | match | 1799 |
| `auto/link-text-sequence` | staged-on-both | pass | 764 | match | 1403 |
| `auto/lost-paradise-move-sequence` | staged-on-both | pass | 1307 | match | 1806 |
| `auto/monster-book-bestiary` | staged-on-both | pass | 839 | match | 1713 |
| `auto/native-projectile-effect` | staged-on-both | pass | 919 | match | 1805 |
| `auto/nidhoggr-form-two-effects` | staged-on-both | pass | 1092 | match | 1656 |
| `auto/nidhoggr-form-two-movement-effects` | staged-on-both | pass | 1177 | match | 1902 |
| `auto/options-menu-navigation` | staged-on-both | pass | 790 | match | 1722 |
| `auto/password-menu-navigation` | staged-on-both | pass | 807 | match | 1713 |
| `auto/pirate-island-actor-sequence` | staged-on-both | pass | 1123 | match | 1718 |
| `auto/pirate-island-cannon-departure` | staged-on-both | pass | 1061 | match | 1695 |
| `auto/pirate-island-octopus-despawn` | staged-on-both | pass | 881 | match | 1819 |
| `auto/pirate-island-octopus-encounter` | staged-on-both | pass | 1249 | match | 1723 |
| `auto/pirate-island-poison-hand-setup` | staged-on-both | pass | 1105 | match | 1403 |
| `auto/pirate-island-scene-message` | staged-on-both | pass | 1077 | match | 1403 |
| `auto/pirate-island-scheduled-effect-setup` | staged-on-both | pass | 1026 | match | 1403 |
| `auto/pirate-island-scheduled-effect-teardown` | staged-on-both | pass | 824 | match | 1819 |
| `auto/pirate-island-screamer-setup` | staged-on-both | pass | 999 | match | 1403 |
| `auto/pirate-island-ship-wheel` | staged-on-both | pass | 1024 | match | 1403 |
| `auto/pirate-island-sword` | staged-on-both | pass | 1096 | match | 1734 |
| `auto/play-statistics-results` | staged-on-both | pass | 794 | match | 1709 |
| `auto/ratatosk-arena-movement` | staged-on-both | pass | 1185 | match | 1718 |
| `auto/result-minigame-opening` | staged-on-both | pass | 823 | match | 1717 |
| `auto/result-minigame-transformation` | staged-on-both | pass | 849 | match | 5417 |
| `auto/sabata-rider-command` | staged-on-both | pass | 1082 | match | 1403 |
| `auto/serial-link-handshake-panel` | staged-on-both | pass | 816 | match | 1805 |
| `auto/sound-test-menu` | staged-on-both | pass | 796 | match | 1722 |
| `auto/stage-result-panel` | staged-on-both | pass | 858 | match | 1745 |
| `auto/t77` | play | pass | 5155 | match | 732877 |
| `auto/t77-erased-opening` | play | pass | 1684 | match | 17766 |
| `auto/time-result-panel` | staged-on-both | pass | 784 | match | 1558 |
| `auto/tutorial-otenko-controller` | staged-on-both | pass | 614 | match | 1313 |
| `auto/v26` | play | pass | 2466 | match | 38436 |
| `auto/v29` | play | pass | 2836 | match | 95734 |
| `auto/wireless-result-panel` | staged-on-both | pass | 772 | match | 1403 |
| `auto/wireless-startup-and-exit` | staged-on-both | pass | 938 | match | 1711 |
| `bank/0000` | play | pass | 1137 | match | 1841 |
| `bank/0001` | play | pass | 1157 | match | 1841 |
| `bank/0002` | play | pass | 1052 | match | 1841 |
| `bank/0003` | play | pass | 1096 | match | 1841 |
| `bank/0004` | play | pass | 1110 | match | 1841 |
| `bank/0005` | play | pass | 1121 | match | 1841 |
| `bank/0006` | play | pass | 741 | match | 1841 |
| `bank/0007` | play | pass | 746 | match | 1841 |
| `bank/0008` | play | pass | 747 | match | 1841 |
| `bank/0009` | play | pass | 1016 | match | 1841 |
| `bank/0010` | play | pass | 1079 | match | 1841 |
| `bank/0011` | play | pass | 1105 | match | 1841 |
| `bank/0012` | play | pass | 1105 | match | 1841 |
| `bank/0013` | play | pass | 1123 | match | 1841 |
| `bank/0014` | play | pass | 1150 | match | 1841 |
| `bank/0015` | play | pass | 1202 | match | 1841 |
| `bank/0016` | play | pass | 1177 | match | 1841 |
| `bank/0017` | play | pass | 745 | match | 1841 |
| `bank/0018` | play | pass | 747 | match | 1841 |
| `bank/0019` | play | pass | 1144 | match | 1841 |
| `bank/0021` | play | pass | 1111 | match | 1841 |
| `bank/0022` | play | pass | 1203 | match | 1841 |
| `bank/0023` | play | pass | 1231 | match | 1841 |
| `bank/0024` | play | pass | 1200 | match | 1841 |
| `bank/0025` | play | pass | 1192 | match | 1841 |
| `bank/0026` | play | pass | 1064 | match | 1841 |
| `bank/0027` | play | pass | 745 | match | 1841 |
| `bank/0028` | play | pass | 747 | match | 1841 |
| `bank/0029` | play | pass | 1106 | match | 1841 |
| `bank/0030` | play | pass | 1185 | match | 1841 |
| `bank/0031` | play | pass | 1080 | match | 1841 |
| `bank/0032` | play | pass | 1148 | match | 1841 |
| `bank/0033` | play | pass | 1174 | match | 1841 |
| `bank/0034` | play | pass | 1199 | match | 1841 |
| `bank/0035` | play | pass | 1195 | match | 1841 |
| `bank/0036` | play | pass | 745 | match | 1841 |
| `bank/0037` | play | pass | 747 | match | 1841 |
| `bank/0038` | play | pass | 1032 | match | 1841 |
| `bank/0039` | play | pass | 1235 | match | 1841 |
| `bank/0040` | play | pass | 1108 | match | 1841 |
| `bank/0041` | play | pass | 1053 | match | 1841 |
| `bank/0042` | play | pass | 1141 | match | 1841 |
| `bank/0043` | play | pass | 1117 | match | 1841 |
| `bank/0044` | play | pass | 1265 | match | 1841 |
| `bank/0045` | play | pass | 1192 | match | 1841 |
| `bank/0046` | play | pass | 1316 | match | 1841 |
| `bank/0047` | play | pass | 1260 | match | 1841 |
| `bank/0048` | play | pass | 1177 | match | 1841 |
| `bank/0049` | play | pass | 745 | match | 1841 |
| `bank/0050` | play | pass | 747 | match | 1841 |
| `bank/0051` | play | pass | 1179 | match | 1841 |
| `bank/0052` | play | pass | 786 | match | 1841 |
| `bank/0053` | play | pass | 989 | match | 1841 |
| `bank/0054` | play | pass | 1120 | match | 1841 |
| `bank/0055` | play | pass | 1141 | match | 1841 |
| `bank/0056` | play | pass | 1123 | match | 1841 |
| `bank/0057` | play | pass | 989 | match | 1841 |
| `bank/0058` | play | pass | 1112 | match | 1841 |
| `bank/0059` | play | pass | 1141 | match | 1841 |
| `bank/0060` | play | pass | 1112 | match | 1841 |
| `bank/0061` | play | pass | 1139 | match | 1841 |
| `bank/0062` | play | pass | 1142 | match | 1841 |
| `bank/0063` | play | pass | 1073 | match | 1841 |
| `bank/0064` | play | pass | 1133 | match | 1841 |
| `bank/0065` | play | pass | 1280 | match | 1841 |
| `bank/0066` | play | pass | 744 | match | 1841 |
| `bank/0067` | play | pass | 747 | match | 1841 |
| `bank/0068` | play | pass | 1058 | match | 1841 |
| `bank/0069` | play | pass | 1205 | match | 1841 |
| `bank/0070` | play | pass | 1241 | match | 1841 |
| `bank/0071` | play | pass | 869 | match | 1841 |
| `bank/0072` | play | pass | 892 | match | 1841 |
| `bank/0073` | play | pass | 1020 | match | 1841 |
| `bank/0074` | play | pass | 1241 | match | 1841 |
| `bank/0075` | play | pass | 869 | match | 1841 |
| `bank/0076` | play | pass | 892 | match | 1841 |
| `bank/0077` | play | pass | 1041 | match | 1841 |
| `bank/0078` | play | pass | 1241 | match | 1841 |
| `bank/0082` | play | pass | 1241 | match | 1841 |
| `bank/0083` | play | pass | 869 | match | 1841 |
| `bank/0084` | play | pass | 892 | match | 1841 |
| `bank/0085` | play | pass | 1080 | match | 1841 |
| `bank/0086` | play | pass | 782 | match | 1841 |
| `checkpoint/ancient-tree` | play | pass | 1144 | match | 1841 |
| `checkpoint/ancient-tree-inventory-glyph` | play | pass | 1157 | match | 1750 |
| `checkpoint/credits` | play | pass | 782 | match | 1841 |
| `checkpoint/dark-castle` | play | pass | 1120 | match | 1841 |
| `checkpoint/lifeless-town-after-armor` | play | pass | 1239 | match | 2201 |
| `checkpoint/lifeless-town-reset` | play | pass | 1048 | match | 3373 |
| `checkpoint/lifeless-town-swords` | play | pass | 1183 | match | 2049 |
| `checkpoint/lost-paradise` | play | pass | 1205 | match | 1841 |
| `checkpoint/pirate-island` | play | pass | 1235 | match | 1841 |
| `checkpoint/san-miguel` | play | pass | 746 | match | 1841 |
| `checkpoint/sealed-prison` | play | pass | 1052 | match | 1841 |
| `checkpoint/white-forest` | play | pass | 1185 | match | 1841 |
| `checkpoint/world-map` | play | pass | 747 | match | 1841 |
| `example/ghoul` | port-only | pass | 1275 | port-only | — |
| `example/menu` | port-only | pass | 1105 | port-only | — |
| `example/props-and-projectiles` | port-only | pass | 1143 | port-only | — |
| `example/replay` | play | pass | 1055 | match | 1730 |
| `example/script-and-c` | port-only | pass | 1124 | port-only | — |
| `example/solar-bank` | play | pass | 741 | match | 2296 |
| `menu/accessory shop` | port-only | pass | 1128 | port-only | — |
| `menu/collection book` | port-only | pass | 1095 | port-only | — |
| `menu/forging book` | port-only | pass | 1115 | port-only | — |
| `menu/item shop` | port-only | pass | 1129 | port-only | — |
| `menu/link lobby` | port-only | pass | 1107 | port-only | — |
| `menu/link save` | port-only | pass | 1108 | port-only | — |
| `menu/monster book` | port-only | pass | 1105 | port-only | — |
| `menu/pause/accessory` | play | pass | 1142 | match | 1828 |
| `menu/pause/config` | play | pass | 1152 | match | 1828 |
| `menu/pause/items` | play | pass | 1100 | match | 1756 |
| `menu/pause/map` | play | pass | 1126 | match | 1774 |
| `menu/pause/save` | play | pass | 1133 | match | 1792 |
| `menu/pause/sleep` | play | pass | 1135 | match | 1810 |
| `menu/pause/solar gun` | play | pass | 1118 | match | 1792 |
| `menu/pause/status` | play | pass | 1170 | match | 1846 |
| `menu/pause/sword` | play | pass | 1132 | match | 1810 |
| `menu/pause/valuables` | play | pass | 1104 | match | 1774 |
| `menu/weapon shop` | port-only | pass | 1130 | port-only | — |
