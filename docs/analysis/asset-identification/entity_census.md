---
title: "Per-level entity census (BLB Asset 501)"
category: analysis/asset-identification
tags: [analysis, asset, identification, entity, census]
---

# Per-level entity census (BLB Asset 501)

> **Out of date.** For what each object type is, see [object-types.md](../../reference/object-types.md), which is
> generated from the source. Sprite numbers, speeds and behaviour below were guesses made
> before the code was known, and some are wrong.

Entity types populating each level, mapped to role via `EntityType###_*_Init` symbols. Gives the role *context* for each level's assets (the 274 BLB-only assets can't be code-categorized, but their level's entity roster says what kinds of things live there).

## Entity types game-wide (internal type → role, total placements)

| type | role | category | placements |
|---|---|---|---|
| 2 | GreenBullets | Projectile | 5727 |
| 3 | PickupVariant | Collectible | 308 |
| 48 | SoundPlatform | Platform/Decor | 297 |
| 34 | TriggerPlatform | Platform/Decor | 276 |
| 61 | UniverseEnema | Other | 249 |
| 41 | ClayKeeperEnemy | Enemy | 232 |
| 24 | SpecialAmmo | Projectile | 227 |
| 11 | ExtraLife | Collectible | 197 |
| 64 | Particle | Other | 163 |
| 16 | type16 | Other | 160 |
| 9 | Collectible | Collectible | 151 |
| 15 | type15 | Other | 146 |
| 8 | KloggCatchableBall | Projectile | 144 |
| 215 | type215 | Other | 143 |
| 0 | PickupVariant | Collectible | 142 |
| 103 | type103 | Other | 114 |
| 42 | type42 | Other | 113 |
| 10 | EggBeater | Other | 112 |
| 28 | GreenHeart | Collectible | 99 |
| 4 | PickupVariant | Collectible | 98 |
| 22 | EnemyCluster | Enemy | 95 |
| 23 | PhoenixHand | Collectible | 92 |
| 102 | type102 | Other | 81 |
| 82 | PathHazard | Other | 75 |
| 6 | MovingPlatformB | Platform/Decor | 69 |
| 13 | type13 | Other | 66 |
| 81 | PathDecor2 | Other | 66 |
| 226 | type226 | Other | 65 |
| 55 | type55 | Other | 63 |
| 202 | type202 | Other | 57 |
| 29 | ScaleReset | Other | 57 |
| 35 | TriggerPlatform | Platform/Decor | 48 |
| 26 | FlyingEnemy | Enemy | 44 |
| 5 | MovingPlatformA | Platform/Decor | 43 |
| 51 | BossPart | Boss | 40 |
| 12 | MovingPlatformC | Platform/Decor | 40 |
| 101 | type101 | Other | 39 |
| 43 | type43 | Other | 35 |
| 201 | type201 | Other | 32 |
| 211 | type211 | Other | 31 |
| 45 | BounceClay | Other | 30 |
| 36 | TriggerPlatform | Platform/Decor | 29 |
| 107 | FallingPlatform | Platform/Decor | 28 |
| 213 | type213 | Other | 27 |
| 50 | BossMain | Boss | 22 |
| 127 | type127 | Other | 20 |
| 30 | CollectibleAlt | Collectible | 18 |
| 225 | type225 | Other | 17 |
| 216 | type216 | Other | 17 |
| 105 | TriggerZone | Platform/Decor | 16 |
| 21 | ClockPlatformC | Platform/Decor | 15 |
| 227 | type227 | Other | 14 |
| 206 | type206 | Other | 14 |
| 204 | type204 | Other | 14 |
| 14 | type14 | Other | 13 |
| 207 | type207 | Other | 13 |
| 33 | ScaledMovingPlatform | Platform/Decor | 12 |
| 210 | type210 | Other | 12 |
| 106 | FallingPlatform | Platform/Decor | 11 |
| 85 | TriggerZone | Platform/Decor | 10 |
| 25 | PhartHeadCollectible | Collectible | 10 |
| 49 | BossRelated | Boss | 10 |
| 208 | type208 | Other | 9 |
| 109 | TimedCollectible | Collectible | 7 |
| 37 | DirectionalScaled | Platform/Decor | 6 |
| 31 | ScaledMovingPlatform | Platform/Decor | 6 |
| 209 | type209 | Other | 6 |
| 218 | type218 | Other | 5 |
| 67 | ClayballVariantD | Projectile | 5 |
| 46 | Object | Other | 4 |
| 223 | type223 | Other | 4 |
| 70 | HamsterShield | Other | 4 |
| 228 | type228 | Other | 4 |
| 212 | type212 | Other | 4 |
| 7 | Clayball | Projectile | 4 |
| 68 | ClayballVariantE | Projectile | 3 |
| 97 | GridHelper | Platform/Decor | 2 |
| 161 | type161 | Other | 2 |
| 162 | type162 | Other | 2 |
| 163 | type163 | Other | 2 |
| 164 | type164 | Other | 2 |
| 219 | type219 | Other | 2 |
| 203 | type203 | Other | 2 |
| 214 | type214 | Other | 2 |
| 44 | type44 | Other | 1 |
| 143 | type143 | Other | 1 |
| 144 | type144 | Other | 1 |
| 145 | type145 | Other | 1 |
| 142 | type142 | Other | 1 |
| 205 | type205 | Other | 1 |
| 165 | type165 | Other | 1 |
| 166 | type166 | Other | 1 |
| 54 | type54 | Other | 1 |
| 62 | ClayballVariantA | Projectile | 1 |
| 221 | type221 | Other | 1 |
| 141 | type141 | Other | 1 |

## Per-level roster

| level | entities | categories | roster |
|---|---|---|---|
| BOIL | 944 | Projectile:562;Other:209;Collectible:74; | GreenBullets=553 type215=78 PathHazard=75 PickupVariant=45 SoundPlatform=36 EnemyCluster=3 |
| BRG1 | 312 | Projectile:141;Other:115;Collectible:32; | GreenBullets=123 type103=34 UniverseEnema=30 type102=21 GreenHeart=19 KloggCatchableBall=1 |
| CAVE | 456 | Projectile:192;Other:144;Platform/Decor: | GreenBullets=181 UniverseEnema=114 SoundPlatform=33 TriggerPlatform=24 type16=15 ClayKeepe |
| CLOU | 402 | Projectile:282;Enemy:46;Other:44;Collect | GreenBullets=242 SpecialAmmo=40 EnemyCluster=38 PickupVariant=19 type202=11 ClayKeeperEnem |
| CRYS | 749 | Projectile:475;Collectible:124;Other:102 | GreenBullets=417 SpecialAmmo=54 UniverseEnema=52 PickupVariant=32 GreenHeart=29 ExtraLife= |
| CSTL | 641 | Other:315;Projectile:269;Enemy:38;Collec | GreenBullets=259 type15=141 type55=56 ScaleReset=45 ClayKeeperEnemy=34 PathDecor2=32 Parti |
| EGGS | 564 | Projectile:330;Platform/Decor:141;Other: | GreenBullets=326 TriggerPlatform=112 UniverseEnema=22 SoundPlatform=18 type16=16 ClayKeepe |
| EVIL | 375 | Collectible:136;Other:96;Projectile:92;P | type215=65 SpecialAmmo=64 PickupVariant=47 MovingPlatformA=42 PickupVariant=40 PhoenixHand |
| FINN | 67 | Projectile:26;Other:22;Collectible:19 | GreenBullets=26 PhartHeadCollectible=10 Collectible=9 type208=9 type218=5 type223=4 type13 |
| FOOD | 384 | Projectile:211;Collectible:74;Other:65;P | GreenBullets=192 PhoenixHand=43 SoundPlatform=20 CollectibleAlt=18 type225=17 ClayKeeperEn |
| GLEN | 1 | Other:1 | type143=1 |
| GLID | 774 | Projectile:521;Platform/Decor:150;Collec | GreenBullets=511 TriggerPlatform=113 TriggerPlatform=28 ExtraLife=27 EggBeater=16 PickupVa |
| HEAD | 1 | Other:1 | type144=1 |
| KLOG | 1 | Other:1 | type145=1 |
| MEGA | 6 | Platform/Decor:2;Collectible:2;Other:2 | GridHelper=2 GreenHeart=2 type142=1 type205=1 |
| MENU | 10 | Other:10 | type161=2 type162=2 type163=2 type164=2 type165=1 type166=1 |
| MOSS | 445 | Projectile:261;Other:60;Enemy:54;Collect | GreenBullets=211 KloggCatchableBall=45 ExtraLife=34 ClayKeeperEnemy=32 EnemyCluster=22 Pat |
| PHRO | 545 | Projectile:326;Collectible:101;Other:57; | GreenBullets=322 PickupVariant=97 SoundPlatform=29 BossMain=22 Particle=17 type227=12 type |
| RUNN | 629 | Projectile:608;Other:17;Collectible:4 | GreenBullets=604 type43=15 Collectible=4 SpecialAmmo=3 type227=2 ClayballVariantA=1 |
| SCIE | 670 | Projectile:452;Collectible:113;Platform/ | GreenBullets=422 SoundPlatform=66 PickupVariant=48 KloggCatchableBall=26 PickupVariant=22  |
| SEVN | 193 | Projectile:65;Collectible:55;Other:41;Pl | GreenBullets=65 Collectible=45 type213=27 SoundPlatform=20 ClayKeeperEnemy=8 ExtraLife=8 t |
| SNOW | 715 | Projectile:294;Other:221;Collectible:91; | GreenBullets=280 Particle=117 ExtraLife=68 SoundPlatform=33 type201=32 FallingPlatform=28  |
| SOAR | 960 | Projectile:566;Other:232;Platform/Decor: | GreenBullets=548 type103=70 type226=65 MovingPlatformB=65 type102=60 PickupVariant=33 type |
| TMPL | 409 | Projectile:239;Other:122;Collectible:21; | GreenBullets=222 type16=17 type216=17 PathDecor2=15 type206=14 type204=14 type207=13 ClayK |
| WEED | 453 | Projectile:199;Other:113;Platform/Decor: | GreenBullets=196 TriggerPlatform=51 type202=46 type211=31 UniverseEnema=22 GreenHeart=20 T |
| WIZZ | 1 | Other:1 | type141=1 |
