# Source port coverage

Tags: #port #coverage #tooling

- **Entered on the port:** 59.35% (6,756 / 11,384) of the function symbol inventory.
- **Entered with ROM agreement:** 41.33% (4,705 / 11,384) of the function symbol inventory.

The C progress inventory is 57.98% (6,847 / 11,810) entered and 40.25% (4,753 / 11,810) entered with agreement. The ledger includes all 11,835 unique addresses from the two inventories.

Agreement compares each sampled input tick from boot through the listed zero-based tick. It covers scene, story, saved life, player position and controller bits. The agreeing prefix stops before the first different or missing sample. Port-only staged mutations receive entry credit.

**Under half their blocks run:** 322 entered functions. This counts pre-optimization LLVM IR blocks across the whole port run union.

| Category | Functions | Entered | With ROM agreement |
|---|---:|---:|---:|
| Intentional assembly | 25 | 76.00% (19 / 25) | 76.00% (19 / 25) |
| Engine core | 968 | 74.28% (719 / 968) | 65.81% (637 / 968) |
| Effects and presentation | 1,558 | 54.56% (850 / 1,558) | 38.45% (599 / 1,558) |
| Field objects and hazards | 1,046 | 68.36% (715 / 1,046) | 41.40% (433 / 1,046) |
| Menus, HUD and dialogue | 2,016 | 70.14% (1,414 / 2,016) | 51.69% (1,042 / 2,016) |
| Minigames | 122 | 27.05% (33 / 122) | 17.21% (21 / 122) |
| Scene actors and NPCs | 1,982 | 51.51% (1,021 / 1,982) | 31.28% (620 / 1,982) |
| Link and wireless | 622 | 28.78% (179 / 622) | 1.77% (11 / 622) |
| Monsters | 1,501 | 65.36% (981 / 1,501) | 42.04% (631 / 1,501) |
| Player | 736 | 46.60% (343 / 736) | 39.67% (292 / 736) |
| Bosses | 717 | 46.30% (332 / 717) | 30.54% (219 / 717) |
| Hardware, time and save | 244 | 71.31% (174 / 244) | 66.80% (163 / 244) |
| Libraries | 298 | 28.86% (86 / 298) | 28.52% (85 / 298) |

## Coverage by recipe set

Counts are cumulative on the C progress inventory.

| Recipe set | Entered | Gain | With ROM agreement | Gain |
|---|---:|---:|---:|---:|
| Testbench | 40.11% (4,737 / 11,810) | +40.11 pp | 11.00% (1,299 / 11,810) | +11.00 pp |
| Also checkpoint and bank movies | 43.92% (5,187 / 11,810) | +3.81 pp | 25.05% (2,958 / 11,810) | +14.05 pp |
| Also archived Autopilot | 57.98% (6,847 / 11,810) | +14.06 pp | 40.25% (4,753 / 11,810) | +15.20 pp |

320 replays. ROM evidence: 1 different, 121 match, 198 unreproducible.

- `auto/t77` first differs at tick 1632, port frame 1648, in story (port `ffff`, ROM `0000`).

| Recipe | Port result | Entries | ROM result | Agrees through tick |
|---|---|---:|---|---:|
| `actor/01A2` | pass | 1098 | unreproducible | — |
| `actor/0314` | pass | 1077 | unreproducible | — |
| `actor/056E` | pass | 1071 | unreproducible | — |
| `actor/05A5` | pass | 1325 | unreproducible | — |
| `actor/0866` | pass | 1066 | unreproducible | — |
| `actor/0AC7` | pass | 1225 | unreproducible | — |
| `actor/0B50` | pass | 1099 | unreproducible | — |
| `actor/0BFE` | pass | 1098 | unreproducible | — |
| `actor/0E37` | pass | 1066 | unreproducible | — |
| `actor/0F87` | pass | 1086 | unreproducible | — |
| `actor/12C4` | pass | 1071 | unreproducible | — |
| `actor/1488` | pass | 1125 | unreproducible | — |
| `actor/15DE` | pass | 1066 | unreproducible | — |
| `actor/162E` | pass | 1094 | unreproducible | — |
| `actor/1744` | pass | 1181 | unreproducible | — |
| `actor/1745` | pass | 1190 | unreproducible | — |
| `actor/1909` | pass | 1072 | unreproducible | — |
| `actor/1C82` | pass | 1069 | unreproducible | — |
| `actor/1E93` | pass | 1295 | unreproducible | — |
| `actor/2388` | pass | 1093 | unreproducible | — |
| `actor/2687` | pass | 1076 | unreproducible | — |
| `actor/2734` | pass | 1066 | unreproducible | — |
| `actor/286F` | pass | 1072 | unreproducible | — |
| `actor/287D` | pass | 1105 | unreproducible | — |
| `actor/28CB` | pass | 1089 | unreproducible | — |
| `actor/2B8C` | pass | 1219 | unreproducible | — |
| `actor/2C8A` | pass | 1098 | unreproducible | — |
| `actor/2D30` | pass | 1277 | unreproducible | — |
| `actor/2FA5` | pass | 1071 | unreproducible | — |
| `actor/30AC` | pass | 1121 | unreproducible | — |
| `actor/33FF` | pass | 1129 | unreproducible | — |
| `actor/34EA` | pass | 1117 | unreproducible | — |
| `actor/377D` | pass | 1076 | unreproducible | — |
| `actor/382F` | pass | 1069 | unreproducible | — |
| `actor/3960` | pass | 1126 | unreproducible | — |
| `actor/3A31` | pass | 1093 | unreproducible | — |
| `actor/3C9F` | pass | 1223 | unreproducible | — |
| `actor/3D38` | pass | 1117 | unreproducible | — |
| `actor/3D64` | pass | 1074 | unreproducible | — |
| `actor/3D91` | pass | 1069 | unreproducible | — |
| `actor/3DB0` | pass | 1072 | unreproducible | — |
| `actor/3DF7` | pass | 1098 | unreproducible | — |
| `actor/3F74` | pass | 1094 | unreproducible | — |
| `actor/3F99` | pass | 1233 | unreproducible | — |
| `actor/4063` | pass | 1147 | unreproducible | — |
| `actor/4383` | pass | 1073 | unreproducible | — |
| `actor/44BC` | pass | 1182 | unreproducible | — |
| `actor/472E` | pass | 1066 | unreproducible | — |
| `actor/4759` | pass | 1072 | unreproducible | — |
| `actor/4963` | pass | 1070 | unreproducible | — |
| `actor/4CD8` | pass | 1143 | unreproducible | — |
| `actor/4D4D` | pass | 1077 | unreproducible | — |
| `actor/4DDF` | pass | 1084 | unreproducible | — |
| `actor/4E69` | pass | 1066 | unreproducible | — |
| `actor/5153` | pass | 1139 | unreproducible | — |
| `actor/52BF` | pass | 1112 | unreproducible | — |
| `actor/55C2` | pass | 1069 | unreproducible | — |
| `actor/55E9` | pass | 1069 | unreproducible | — |
| `actor/5734` | pass | 1076 | unreproducible | — |
| `actor/5856` | pass | 1110 | unreproducible | — |
| `actor/5941` | pass | 1066 | unreproducible | — |
| `actor/5CBB` | pass | 1081 | unreproducible | — |
| `actor/6273` | pass | 1066 | unreproducible | — |
| `actor/62C5` | pass | 1076 | unreproducible | — |
| `actor/648F` | pass | 1080 | unreproducible | — |
| `actor/680E` | pass | 1211 | unreproducible | — |
| `actor/6913` | pass | 1214 | unreproducible | — |
| `actor/6A37` | pass | 1118 | unreproducible | — |
| `actor/70B6` | pass | 1155 | unreproducible | — |
| `actor/71BA` | pass | 1067 | unreproducible | — |
| `actor/723E` | pass | 1075 | unreproducible | — |
| `actor/7314` | pass | 1077 | unreproducible | — |
| `actor/73FE` | pass | 1074 | unreproducible | — |
| `actor/778B` | pass | 1073 | unreproducible | — |
| `actor/794C` | pass | 1066 | unreproducible | — |
| `actor/7BBC` | pass | 1070 | unreproducible | — |
| `actor/7C56` | pass | 1284 | unreproducible | — |
| `actor/7C62` | pass | 1072 | unreproducible | — |
| `actor/7CA2` | pass | 1130 | unreproducible | — |
| `actor/7F5E` | pass | 721 | match | 2296 |
| `actor/80E2` | pass | 1112 | unreproducible | — |
| `actor/8192` | pass | 1072 | unreproducible | — |
| `actor/82B7` | pass | 1070 | unreproducible | — |
| `actor/8337` | pass | 1134 | unreproducible | — |
| `actor/84CF` | pass | 1110 | unreproducible | — |
| `actor/87E4` | pass | 1224 | unreproducible | — |
| `actor/8EA3` | pass | 1116 | unreproducible | — |
| `actor/8ECD` | pass | 1083 | unreproducible | — |
| `actor/8FCC` | pass | 1069 | unreproducible | — |
| `actor/9053` | pass | 1072 | unreproducible | — |
| `actor/9066` | pass | 1074 | unreproducible | — |
| `actor/917F` | pass | 1119 | unreproducible | — |
| `actor/9284` | pass | 1112 | unreproducible | — |
| `actor/92BE` | pass | 1071 | unreproducible | — |
| `actor/9519` | pass | 1102 | unreproducible | — |
| `actor/9531` | pass | 1070 | unreproducible | — |
| `actor/95A8` | pass | 1071 | unreproducible | — |
| `actor/95F8` | pass | 1072 | unreproducible | — |
| `actor/96CD` | pass | 1074 | unreproducible | — |
| `actor/975E` | pass | 1079 | unreproducible | — |
| `actor/98CB` | pass | 1082 | unreproducible | — |
| `actor/98EC` | pass | 1330 | unreproducible | — |
| `actor/99CA` | pass | 1075 | unreproducible | — |
| `actor/9C24` | pass | 1076 | unreproducible | — |
| `actor/9CC2` | pass | 1070 | unreproducible | — |
| `actor/9E8D` | pass | 1200 | unreproducible | — |
| `actor/A046` | pass | 1113 | unreproducible | — |
| `actor/A2DB` | pass | 1112 | unreproducible | — |
| `actor/A4FC` | pass | 1113 | unreproducible | — |
| `actor/A628` | pass | 1074 | unreproducible | — |
| `actor/A67B` | pass | 1075 | unreproducible | — |
| `actor/A8CB` | pass | 1116 | unreproducible | — |
| `actor/A8F1` | pass | 1074 | unreproducible | — |
| `actor/AB8E` | pass | 1071 | match | 2296 |
| `actor/ACE3` | pass | 1070 | unreproducible | — |
| `actor/AD03` | pass | 1267 | unreproducible | — |
| `actor/AEB2` | pass | 1070 | unreproducible | — |
| `actor/AF33` | pass | 1076 | unreproducible | — |
| `actor/B06E` | pass | 1103 | unreproducible | — |
| `actor/B0BC` | pass | 1103 | unreproducible | — |
| `actor/B164` | pass | 1066 | unreproducible | — |
| `actor/B3D1` | pass | 1081 | unreproducible | — |
| `actor/B426` | pass | 1183 | unreproducible | — |
| `actor/B4B4` | pass | 1066 | unreproducible | — |
| `actor/B639` | pass | 1066 | unreproducible | — |
| `actor/B87B` | pass | 1096 | unreproducible | — |
| `actor/BB34` | pass | 1115 | unreproducible | — |
| `actor/BCD2` | pass | 1070 | unreproducible | — |
| `actor/BD3D` | pass | 1109 | unreproducible | — |
| `actor/BEF5` | pass | 1222 | unreproducible | — |
| `actor/C077` | pass | 1292 | unreproducible | — |
| `actor/C0B0` | pass | 1066 | unreproducible | — |
| `actor/C281` | pass | 1191 | unreproducible | — |
| `actor/C3BC` | pass | 1202 | unreproducible | — |
| `actor/C419` | pass | 1069 | unreproducible | — |
| `actor/C438` | pass | 1070 | unreproducible | — |
| `actor/C52A` | pass | 1078 | unreproducible | — |
| `actor/C60F` | pass | 1069 | unreproducible | — |
| `actor/C946` | pass | 1077 | unreproducible | — |
| `actor/CBB0` | pass | 1098 | unreproducible | — |
| `actor/CC28` | pass | 1066 | unreproducible | — |
| `actor/CCD3` | pass | 1196 | unreproducible | — |
| `actor/CF58` | pass | 1077 | unreproducible | — |
| `actor/CFD2` | pass | 1077 | unreproducible | — |
| `actor/D017` | pass | 1196 | unreproducible | — |
| `actor/D3A9` | pass | 1066 | unreproducible | — |
| `actor/D459` | pass | 1099 | unreproducible | — |
| `actor/D53D` | pass | 1073 | unreproducible | — |
| `actor/D854` | pass | 1066 | unreproducible | — |
| `actor/D972` | pass | 1198 | unreproducible | — |
| `actor/D9D3` | pass | 1071 | unreproducible | — |
| `actor/DA0B` | pass | 1149 | unreproducible | — |
| `actor/DA0E` | pass | 1108 | unreproducible | — |
| `actor/DB8D` | pass | 1152 | unreproducible | — |
| `actor/DC21` | pass | 1077 | unreproducible | — |
| `actor/DFC6` | pass | 1066 | unreproducible | — |
| `actor/DFDC` | pass | 1283 | unreproducible | — |
| `actor/E00D` | pass | 1079 | unreproducible | — |
| `actor/E02A` | pass | 1096 | unreproducible | — |
| `actor/E02E` | pass | 1132 | unreproducible | — |
| `actor/E043` | pass | 1112 | unreproducible | — |
| `actor/E131` | pass | 1259 | unreproducible | — |
| `actor/E28B` | pass | 1066 | unreproducible | — |
| `actor/E435` | pass | 1072 | unreproducible | — |
| `actor/E7BC` | pass | 1079 | unreproducible | — |
| `actor/E881` | pass | 1185 | unreproducible | — |
| `actor/E9D3` | pass | 1093 | unreproducible | — |
| `actor/EC71` | pass | 1150 | unreproducible | — |
| `actor/EF66` | pass | 1069 | unreproducible | — |
| `actor/F04B` | pass | 1084 | unreproducible | — |
| `actor/F083` | pass | 1115 | unreproducible | — |
| `actor/F156` | pass | 1076 | unreproducible | — |
| `actor/F1F9` | pass | 1116 | unreproducible | — |
| `actor/F246` | pass | 1100 | unreproducible | — |
| `actor/F3E4` | pass | 1072 | unreproducible | — |
| `actor/F41A` | pass | 1112 | unreproducible | — |
| `actor/F426` | pass | 1137 | unreproducible | — |
| `actor/F5EB` | pass | 1068 | unreproducible | — |
| `actor/F639` | pass | 1135 | unreproducible | — |
| `actor/F6D3` | pass | 1070 | unreproducible | — |
| `actor/F836` | pass | 1331 | unreproducible | — |
| `actor/F86E` | pass | 1070 | unreproducible | — |
| `actor/F8BE` | pass | 1174 | unreproducible | — |
| `actor/FB8C` | pass | 1066 | unreproducible | — |
| `actor/FE92` | pass | 1109 | unreproducible | — |
| `actor/FEBB` | pass | 1072 | unreproducible | — |
| `actor/native:scene-particle` | pass | 1076 | unreproducible | — |
| `actor/native:scene-projectile` | pass | 1082 | unreproducible | — |
| `auto/b26` | pass | 2444 | match | 38406 |
| `auto/b29` | pass | 2814 | match | 95704 |
| `auto/b29s` | pass | 2893 | match | 132486 |
| `auto/b35` | pass | 2882 | match | 136673 |
| `auto/b36` | pass | 2882 | match | 136673 |
| `auto/b37` | pass | 2939 | match | 135899 |
| `auto/b38` | pass | 2953 | match | 138932 |
| `auto/b40` | pass | 3210 | match | 205651 |
| `auto/b44` | pass | 3225 | match | 212210 |
| `auto/t77` | pass | 5131 | different | 1631 |
| `auto/v26` | pass | 2444 | match | 38436 |
| `auto/v29` | pass | 2814 | match | 95734 |
| `bank/0000` | pass | 1117 | match | 1841 |
| `bank/0001` | pass | 1137 | match | 1841 |
| `bank/0002` | pass | 1032 | match | 1841 |
| `bank/0003` | pass | 1076 | match | 1841 |
| `bank/0004` | pass | 1090 | match | 1841 |
| `bank/0005` | pass | 1101 | match | 1841 |
| `bank/0006` | pass | 721 | match | 1841 |
| `bank/0007` | pass | 726 | match | 1841 |
| `bank/0008` | pass | 727 | match | 1841 |
| `bank/0009` | pass | 996 | match | 1841 |
| `bank/0010` | pass | 1059 | match | 1841 |
| `bank/0011` | pass | 1085 | match | 1841 |
| `bank/0012` | pass | 1085 | match | 1841 |
| `bank/0013` | pass | 1103 | match | 1841 |
| `bank/0014` | pass | 1130 | match | 1841 |
| `bank/0015` | pass | 1182 | match | 1841 |
| `bank/0016` | pass | 1157 | match | 1841 |
| `bank/0017` | pass | 725 | match | 1841 |
| `bank/0018` | pass | 727 | match | 1841 |
| `bank/0019` | pass | 1123 | match | 1841 |
| `bank/0021` | pass | 1091 | match | 1841 |
| `bank/0022` | pass | 1182 | match | 1841 |
| `bank/0023` | pass | 1209 | match | 1841 |
| `bank/0024` | pass | 1179 | match | 1841 |
| `bank/0025` | pass | 1172 | match | 1841 |
| `bank/0026` | pass | 1044 | match | 1841 |
| `bank/0027` | pass | 725 | match | 1841 |
| `bank/0028` | pass | 727 | match | 1841 |
| `bank/0029` | pass | 1086 | match | 1841 |
| `bank/0030` | pass | 1165 | match | 1841 |
| `bank/0031` | pass | 1060 | match | 1841 |
| `bank/0032` | pass | 1128 | match | 1841 |
| `bank/0033` | pass | 1153 | match | 1841 |
| `bank/0034` | pass | 1179 | match | 1841 |
| `bank/0035` | pass | 1175 | match | 1841 |
| `bank/0036` | pass | 725 | match | 1841 |
| `bank/0037` | pass | 727 | match | 1841 |
| `bank/0038` | pass | 1012 | match | 1841 |
| `bank/0039` | pass | 1215 | match | 1841 |
| `bank/0040` | pass | 1088 | match | 1841 |
| `bank/0041` | pass | 1032 | match | 1841 |
| `bank/0042` | pass | 1121 | match | 1841 |
| `bank/0043` | pass | 1097 | match | 1841 |
| `bank/0044` | pass | 1244 | match | 1841 |
| `bank/0045` | pass | 1171 | match | 1841 |
| `bank/0046` | pass | 1294 | match | 1841 |
| `bank/0047` | pass | 1240 | match | 1841 |
| `bank/0048` | pass | 1157 | match | 1841 |
| `bank/0049` | pass | 725 | match | 1841 |
| `bank/0050` | pass | 727 | match | 1841 |
| `bank/0051` | pass | 1158 | match | 1841 |
| `bank/0052` | pass | 765 | match | 1841 |
| `bank/0053` | pass | 969 | match | 1841 |
| `bank/0054` | pass | 1100 | match | 1841 |
| `bank/0055` | pass | 1121 | match | 1841 |
| `bank/0056` | pass | 1103 | match | 1841 |
| `bank/0057` | pass | 969 | match | 1841 |
| `bank/0058` | pass | 1092 | match | 1841 |
| `bank/0059` | pass | 1121 | match | 1841 |
| `bank/0060` | pass | 1092 | match | 1841 |
| `bank/0061` | pass | 1118 | match | 1841 |
| `bank/0062` | pass | 1121 | match | 1841 |
| `bank/0063` | pass | 1052 | match | 1841 |
| `bank/0064` | pass | 1112 | match | 1841 |
| `bank/0065` | pass | 1259 | match | 1841 |
| `bank/0066` | pass | 724 | match | 1841 |
| `bank/0067` | pass | 727 | match | 1841 |
| `bank/0068` | pass | 1037 | match | 1841 |
| `bank/0069` | pass | 1185 | match | 1841 |
| `bank/0070` | pass | 1220 | match | 1841 |
| `bank/0071` | pass | 849 | match | 1841 |
| `bank/0072` | pass | 872 | match | 1841 |
| `bank/0073` | pass | 999 | match | 1841 |
| `bank/0074` | pass | 1220 | match | 1841 |
| `bank/0075` | pass | 849 | match | 1841 |
| `bank/0076` | pass | 872 | match | 1841 |
| `bank/0077` | pass | 1020 | match | 1841 |
| `bank/0078` | pass | 1220 | match | 1841 |
| `bank/0082` | pass | 1220 | match | 1841 |
| `bank/0083` | pass | 849 | match | 1841 |
| `bank/0084` | pass | 872 | match | 1841 |
| `bank/0085` | pass | 1059 | match | 1841 |
| `bank/0086` | pass | 762 | match | 1841 |
| `checkpoint/ancient-tree` | pass | 1123 | match | 1841 |
| `checkpoint/ancient-tree-inventory-glyph` | pass | 1136 | match | 1750 |
| `checkpoint/credits` | pass | 762 | match | 1841 |
| `checkpoint/dark-castle` | pass | 1100 | match | 1841 |
| `checkpoint/lifeless-town-after-armor` | pass | 1219 | match | 2201 |
| `checkpoint/lifeless-town-reset` | pass | 1028 | match | 3373 |
| `checkpoint/lifeless-town-swords` | pass | 1163 | match | 2049 |
| `checkpoint/lost-paradise` | pass | 1185 | match | 1841 |
| `checkpoint/pirate-island` | pass | 1215 | match | 1841 |
| `checkpoint/san-miguel` | pass | 726 | match | 1841 |
| `checkpoint/sealed-prison` | pass | 1032 | match | 1841 |
| `checkpoint/white-forest` | pass | 1165 | match | 1841 |
| `checkpoint/world-map` | pass | 727 | match | 1841 |
| `example/ghoul` | pass | 1254 | unreproducible | — |
| `example/menu` | pass | 1084 | unreproducible | — |
| `example/props-and-projectiles` | pass | 1122 | unreproducible | — |
| `example/replay` | pass | 1034 | match | 1730 |
| `example/script-and-c` | pass | 1104 | unreproducible | — |
| `example/solar-bank` | pass | 721 | match | 2296 |
| `menu/accessory shop` | pass | 1107 | unreproducible | — |
| `menu/collection book` | pass | 1074 | unreproducible | — |
| `menu/forging book` | pass | 1094 | unreproducible | — |
| `menu/item shop` | pass | 1108 | unreproducible | — |
| `menu/link lobby` | pass | 1086 | unreproducible | — |
| `menu/link save` | pass | 1087 | unreproducible | — |
| `menu/monster book` | pass | 1084 | unreproducible | — |
| `menu/pause/accessory` | pass | 1122 | match | 1828 |
| `menu/pause/config` | pass | 1132 | match | 1828 |
| `menu/pause/items` | pass | 1080 | match | 1756 |
| `menu/pause/map` | pass | 1106 | match | 1774 |
| `menu/pause/save` | pass | 1113 | match | 1792 |
| `menu/pause/sleep` | pass | 1115 | match | 1810 |
| `menu/pause/solar gun` | pass | 1098 | match | 1792 |
| `menu/pause/status` | pass | 1150 | match | 1846 |
| `menu/pause/sword` | pass | 1112 | match | 1810 |
| `menu/pause/valuables` | pass | 1084 | match | 1774 |
| `menu/weapon shop` | pass | 1109 | unreproducible | — |
