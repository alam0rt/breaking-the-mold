# Port priority ranking — call-frequency analysis

*Generated 2026-07-14 against `build/SLES_010.90.elf` (commit 5545223).*
*Regenerate: see "Method" below.*

## What this is

A ranking of Skullmonkeys functions by **static call-site count**, filtered to those
that still need real work in the PC port. Use it to pick what to port next: the
higher the count, the more call sites unblock when that function gets a real body.

## Method

1. Disassemble the fully-linked ELF and count every `jal <symbol>` target. This is the
   **complete** static call graph — call sites inside already-matched C are included,
   unlike counting only `asm/nonmatchings/`.
   ```
   mipsel-unknown-linux-gnu-objdump -d build/SLES_010.90.elf \
     | grep -oE 'jal\s+[0-9a-f]+ <[A-Za-z_][A-Za-z0-9_]*>' \
     | sed -E 's/.*<([A-Za-z0-9_]+)>/\1/' | sort | uniq -c | sort -rn
   ```
2. Keep only names that are still a weak `port_stub(...)` in `port/decomp/_autostubs.c`.
3. Subtract names that already have a **strong body** in `port/decomp/**.c` (the stub
   generator only scans `src/`, so it emits weak stubs even for functions the port has
   already implemented — those are done and excluded here).
4. Split **game logic** (real port work) from **PSY-Q / BIOS** (belongs in a platform
   shim layer, not a decomp).

## Caveats

- **Static, not runtime.** Count = number of call *sites*, a proxy for hotness, not
  measured per-frame frequency.
- **Misses indirect dispatch.** `jalr` calls through entity vtables / callback tables
  are NOT counted. This engine dispatches most per-entity behavior that way, so
  callback bodies (tick/update/event handlers) are systematically *undercounted* here.
  For those, a runtime trace ranking is the better signal.
- Snapshot in time; regenerate after landing new port bodies.

## Summary

| Bucket | Functions | Blocked call sites |
|--------|----------:|-------------------:|
| Game logic (real port work) | 201 | 547 |
| Platform / PSY-Q (shim layer) | 98 | 315 |
| **Total unported** | **299** | **862** |

Complete static graph: 822 distinct callees.

## Game logic — ranked port priorities (201 functions)

The two particle initializers alone (`InitDebrisParticleEntity` + `InitParticleEntity`)
unblock 84 call sites — the clear starting point.

| Rank | Calls | Function |
|-----:|------:|----------|
| 1 | 44 | `InitDebrisParticleEntity` |
| 2 | 40 | `InitParticleEntity` |
| 3 | 16 | `IsEntityOffScreen_EntityLoop` |
| 4 | 15 | `InterpolateTimedPathPosition` |
| 5 | 15 | `GetEntitySpawnData` |
| 6 | 14 | `RenderTilemapSprites16x16` |
| 7 | 14 | `AddEntityToBothLists` |
| 8 | 13 | `InitMenuEntityWithVtable` |
| 9 | 12 | `PlayerProcessBounceCollision` |
| 10 | 11 | `PlayerExitShrinkZone` |
| 11 | 11 | `PlayerEnterShrinkZone` |
| 12 | 10 | `SetSpawnOffsetGroup2` |
| 13 | 10 | `SetSpawnOffsetGroup1` |
| 14 | 10 | `CheckTriggerZoneCollision` |
| 15 | 8 | `FlushDebugFontAndEndFrame` |
| 16 | 8 | `CreateFadeOverlayEntity` |
| 17 | 7 | `SetEntitySpawnData` |
| 18 | 6 | `WaitForVBlankIfNeeded` |
| 19 | 6 | `SendMessageToPlayer` |
| 20 | 6 | `InitPathFollowingEnemy` |
| 21 | 6 | `EndingTickCallback` |
| 22 | 5 | `UpdateHUDItemVisibility` |
| 23 | 5 | `SetupAndStartLevel` |
| 24 | 5 | `initPlayerState` |
| 25 | 4 | `SpawnPlayerColoredParticle` |
| 26 | 4 | `JoeHeadJoeCheckPlayerInAttackRange` |
| 27 | 4 | `InitEntityDataPointers` |
| 28 | 4 | `CreateCollectibleWithFlags` |
| 29 | 4 | `CheckEntityNearTileY` |
| 30 | 3 | `WaitForDecodeBufferSync` |
| 31 | 3 | `UploadTextureOrClut` |
| 32 | 3 | `UpdateEntityAlongPath` |
| 33 | 3 | `RenderSprite` |
| 34 | 3 | `InitScaledMenuEntityWithChild` |
| 35 | 3 | `InitProjectileWithTimer` |
| 36 | 3 | `InitMovieStreamingBuffers` |
| 37 | 3 | `InitClockPlatformWithTimer` |
| 38 | 3 | `InitClayballOnPath` |
| 39 | 3 | `InitClayballAtWaypoint` |
| 40 | 3 | `InitAuraEffectAtPlayer` |
| 41 | 3 | `FreeLayerRenderSlot` |
| 42 | 3 | `CreatePlayerParticleEntity` |
| 43 | 3 | `CalcEntityYFromTileCollision` |
| 44 | 2 | `UpdateChildEntityOffset` |
| 45 | 2 | `PlayerFireProjectile` |
| 46 | 2 | `SpawnUniverseEnemaGlow` |
| 47 | 2 | `SpawnEntityOrTriggerZone` |
| 48 | 2 | `ResetPlayerUnlocksByLevel` |
| 49 | 2 | `PlatformEntityCheckTriggerZones` |
| 50 | 2 | `LoadBGColorFromTileHeader` |
| 51 | 2 | `InitWalkingEnemyEntity` |
| 52 | 2 | `InitScaledPlatformEntity` |
| 53 | 2 | `InitScaledEntityWithSprite` |
| 54 | 2 | `InitScalableTimerEntity` |
| 55 | 2 | `InitEntity_ScaledSprite2` |
| 56 | 2 | `InitEntity_168254b5` |
| 57 | 2 | `InitDirectionalScaledEntity` |
| 58 | 2 | `InitConditionalStateEntity` |
| 59 | 2 | `GetTileAttributeAtPosition` |
| 60 | 2 | `GetSpriteFrameDataByIndex` |
| 61 | 2 | `GetFrameMetadata` |
| 62 | 2 | `FinnVehicleMovementUpdate` |
| 63 | 2 | `FinnUpdateRotationSprite` |
| 64 | 2 | `MonkeyMageEventHandler` |
| 65 | 2 | `EnemyUpdateWithCollisionAndDeath` |
| 66 | 2 | `DecodeStaticFrame` |
| 67 | 2 | `DecodeNextMovieFrame` |
| 68 | 2 | `ClayballResetState` |
| 69 | 2 | `CheckPointCollisionAndNotify` |
| 70 | 2 | `CheckCheatCodeInput` |
| 71 | 2 | `CalculateVectorMagnitude` |
| 72 | 2 | `CalculateStereoVolume` |
| 73 | 2 | `ShrineyGuardBossEventHandler` |
| 74 | 1 | `TripleLaserMonkeyDeathTick` |
| 75 | 1 | `TriggerEndingSequence` |
| 76 | 1 | `SpawnProjectileEntityDef` |
| 77 | 1 | `SpawnParticleAndMenuEntity` |
| 78 | 1 | `SpawnAngledProjectile` |
| 79 | 1 | `ShowPauseMenuHUD` |
| 80 | 1 | `SetupSpriteFromFrame` |
| 81 | 1 | `SetupMovieDisplay` |
| 82 | 1 | `SetupAlternateEntitySpriteContext` |
| 83 | 1 | `SetTexturePageParams` |
| 84 | 1 | `SetMovieDisplayEnvironment` |
| 85 | 1 | `SendMessageToPlayerVariant` |
| 86 | 1 | `RunnSteeringTick` |
| 87 | 1 | `ResetPlayerCollectibles` |
| 88 | 1 | `PlayerEntityEventHandlerAlt` |
| 89 | 1 | `PlatformEntityTickMoving` |
| 90 | 1 | `PlatformEntityProcessInput` |
| 91 | 1 | `PlatformEntityOnCollision` |
| 92 | 1 | `PauseGameAndShowMenu` |
| 93 | 1 | `MarkLevelCompleteAndClearCollectibles` |
| 94 | 1 | `LoadSecondaryColorFromTileHeader` |
| 95 | 1 | `JoeHeadJoeUpdateWithCollisionCheck` |
| 96 | 1 | `JoeHeadJoeSetIdleState` |
| 97 | 1 | `JoeHeadJoeAttackEventHandler` |
| 98 | 1 | `IsEntityOutsideSpawnBounds` |
| 99 | 1 | `InitWalkingCollectibleEnemy` |
| 100 | 1 | `InitUniverseEnemaCollectible` |
| 101 | 1 | `InitTimerBasedMenuEntity` |
| 102 | 1 | `InitTilemapLayerRendering` |
| 103 | 1 | `InitTilemapLayer16x16` |
| 104 | 1 | `InitTileLayerPrimitives` |
| 105 | 1 | `InitSoundEmittingEnemy` |
| 106 | 1 | `InitSnoBloEnemy` |
| 107 | 1 | `InitSimpleParameterEntity` |
| 108 | 1 | `InitShrineyGuardBoss` |
| 109 | 1 | `InitScaledSpriteEntity` |
| 110 | 1 | `InitScaledMovingEntity` |
| 111 | 1 | `InitPlayerSpawnPosition` |
| 112 | 1 | `InitPlayerSparkParticle` |
| 113 | 1 | `InitPlayerEntity` |
| 114 | 1 | `InitPathFollowingHazard` |
| 115 | 1 | `InitPathFollowingEntity_Alt` |
| 116 | 1 | `InitPasswordSymbolEntity` |
| 117 | 1 | `InitPasswordEntity` |
| 118 | 1 | `InitPasswordDisplayEntity` |
| 119 | 1 | `InitNegativeVelocityEntity` |
| 120 | 1 | `InitMonkeyMageBoss` |
| 121 | 1 | `InitMenuStage4` |
| 122 | 1 | `InitMenuStage3` |
| 123 | 1 | `InitMenuStage2` |
| 124 | 1 | `InitMenuSpriteEntity` |
| 125 | 1 | `InitMenuEntityWithChildAndParams` |
| 126 | 1 | `InitUniverseEnemaShockEntity` |
| 127 | 1 | `InitLevelStateCollectible` |
| 128 | 1 | `InitLayerScrollContext` |
| 129 | 1 | `InitLayerRenderContext_Standard` |
| 130 | 1 | `InitLayerRenderContext_Small` |
| 131 | 1 | `InitLayerRenderContext_Medium` |
| 132 | 1 | `InitKloggBoss` |
| 133 | 1 | `InitJoeHeadJoeBoss` |
| 134 | 1 | `InitJoeHeadJoeBallSpiky` |
| 135 | 1 | `InitJoeHeadJoeBallSpecial` |
| 136 | 1 | `InitJoeHeadJoeBallRegular` |
| 137 | 1 | `InitInteractiveDecorEntity` |
| 138 | 1 | `InitializePlayerState` |
| 139 | 1 | `InitGridSpriteContext` |
| 140 | 1 | `InitGridLineEntity` |
| 141 | 1 | `InitGlennYntisBoss` |
| 142 | 1 | `InitFadeMenuEntityWithChild` |
| 143 | 1 | `InitEntityWithChildSprite` |
| 144 | 1 | `InitEntityType0x3DE` |
| 145 | 1 | `InitEntity_ScaledSprite1` |
| 146 | 1 | `InitEntity_ScaledAnimated1` |
| 147 | 1 | `InitEntity_PathDecor2` |
| 148 | 1 | `InitEnemySpawnerEntity` |
| 149 | 1 | `InitPhoenixHandProjectile` |
| 150 | 1 | `InitDirectionalPositionEntity` |
| 151 | 1 | `InitCircularPlatformEntity` |
| 152 | 1 | `InitBonusItemEntity` |
| 153 | 1 | `InitBonusClayballEntity` |
| 154 | 1 | `InitAnimatedTimedCollectible` |
| 155 | 1 | `InitSuperWillieProjectile` |
| 156 | 1 | `HidePauseMenuHUD` |
| 157 | 1 | `GetSpriteFrameCount` |
| 158 | 1 | `GetNextStreamSector` |
| 159 | 1 | `FreeResourceType3` |
| 160 | 1 | `FreeResourceType2` |
| 161 | 1 | `FreeMultiAllocResource` |
| 162 | 1 | `FreeEntityNoTeardown_80074f68` |
| 163 | 1 | `FreeEntityNoTeardown_800740d0` |
| 164 | 1 | `FreeEntityNoTeardown_80073308` |
| 165 | 1 | `FreeEntityNoTeardown_80055760` |
| 166 | 1 | `FreeEntityNoTeardown_80025964` |
| 167 | 1 | `FinnStateIdle` |
| 168 | 1 | `FinnHandleInput` |
| 169 | 1 | `FinnCheckTriggerZones` |
| 170 | 1 | `FindNearestTargetEntity` |
| 171 | 1 | `EntitySwapChildPointer` |
| 172 | 1 | `MonkeyMageState_Idle` |
| 173 | 1 | `EntityCheckTriggerZone` |
| 174 | 1 | `KloggEventHandler` |
| 175 | 1 | `EnemyDeathWithParticles` |
| 176 | 1 | `EnableDemoPlaybackMode` |
| 177 | 1 | `DisplayTransitionSprite` |
| 178 | 1 | `DispatchEventToCollidingEntity` |
| 179 | 1 | `DecrementPlayerLives` |
| 180 | 1 | `DecodePassword` |
| 181 | 1 | `CreateYellowBirdEntity` |
| 182 | 1 | `CreateSoarPlayerEntity` |
| 183 | 1 | `CreateRunnPlayerEntity` |
| 184 | 1 | `CreateResultsScreenEntity` |
| 185 | 1 | `CreateFinnPlayerEntity` |
| 186 | 1 | `CollectibleTickFinnMode` |
| 187 | 1 | `CleanupRespawnEntities` |
| 188 | 1 | `CleanupDeadEntities` |
| 189 | 1 | `ClayballSpawnSwitchBlock` |
| 190 | 1 | `CheckEntityBehindCamera` |
| 191 | 1 | `CalculatePathDistance` |
| 192 | 1 | `BuildPasswordFromPlayerState` |
| 193 | 1 | `BroadcastPointCollision` |
| 194 | 1 | `BroadcastBoxCollision` |
| 195 | 1 | `AwardSwirlyQsAndHamsters` |
| 196 | 1 | `AddUniverseEnemas` |
| 197 | 1 | `AddSuperWillies` |
| 198 | 1 | `AddPlayerLives` |
| 199 | 1 | `AddPhoenixHands` |
| 200 | 1 | `AddPhartHeads` |
| 201 | 1 | `Add1970Icons` |

## Platform / PSY-Q — shim layer, not decomp (98 functions)

These are BIOS / PSY-Q library calls. They should be backed by a host platform shim
(SDL/host CD/timing/DMA), tracked separately from the game-logic queue above.

## Runtime profiling — companion to the static ranking

The static counts above miss indirect (`jalr` / vtable / callback-table) dispatch.
`scripts/pc_profiler.lua` closes that gap: it installs an **Exec breakpoint** on the
entry of every profiled function and counts how often each fires while a demo or level
runs. An Exec breakpoint triggers regardless of how the function was reached, so this
captures the per-entity tick/update/event handlers the static scan undercounts.

Run it (needs a working PCSX-Redux launch — same GL/display requirement as `make emu`):

```bash
# attract-demo, restricted to the 299 unported functions, ~1 min:
PROFILE_LIST=game_watcher/profile_targets.txt PROFILE_FRAMES=3600 \
  make lua SCRIPT=scripts/pc_profiler.lua

# or profile a specific level instead of the title demo:
LEVEL=1 STAGE=0 PROFILE_FRAMES=3600 make lua SCRIPT=scripts/pc_profiler.lua

# or every symbol in symbol_addrs.txt (heavier):
make lua SCRIPT=scripts/pc_profiler.lua
```

Output: `game_watcher/profile.tsv` — `hits <TAB> function <TAB> addr`, sorted desc.
`game_watcher/profile_targets.txt` holds the 299 unported names (regenerate from the
method above). Merge the `hits` column back here as a "runtime" ranking alongside the
static counts once a representative trace exists — the two together (static call sites
+ measured runtime hits) are the full port-priority signal.

> Status: tool built and validated (`luac -p` clean, all 299 targets resolve to a
> `.text` symbol). Runtime numbers not yet captured — the emulator failed to launch in
> the automation shell (nixGL mesa `dri_gbm.so` ELF-class mismatch at GL init). Run the
> command above in an environment where `make emu` works to populate the numbers.

| Rank | Calls | Function |
|-----:|------:|----------|
| 1 | 36 | `VSync` |
| 2 | 21 | `CdControl` |
| 3 | 13 | `CD_cw` |
| 4 | 12 | `SetDefDispEnv` |
| 5 | 12 | `ExitCriticalSection` |
| 6 | 12 | `EnterCriticalSection` |
| 7 | 11 | `CdPosToInt` |
| 8 | 10 | `BIOS_puts` |
| 9 | 9 | `CdReadyCallback` |
| 10 | 8 | `CdSearchFile` |
| 11 | 6 | `ChangeClearPAD` |
| 12 | 6 | `CdSyncCallback` |
| 13 | 6 | `CdIntToPos` |
| 14 | 6 | `CdControlF` |
| 15 | 5 | `SetIntrMask` |
| 16 | 5 | `ChangeClearRCnt` |
| 17 | 5 | `CdReadSync` |
| 18 | 5 | `CD_flush` |
| 19 | 5 | `CdControlB` |
| 20 | 4 | `getintr` |
| 21 | 4 | `FlushCache` |
| 22 | 4 | `CD_sync` |
| 23 | 3 | `SetDumpFnt` |
| 24 | 3 | `LoadClut` |
| 25 | 3 | `init_ring_status` |
| 26 | 3 | `FntOpen` |
| 27 | 3 | `FntLoad` |
| 28 | 3 | `dma_execute` |
| 29 | 3 | `DeliverEvent` |
| 30 | 3 | `cd_read_retry` |
| 31 | 3 | `CdReadFile` |
| 32 | 3 | `CdRead` |
| 33 | 3 | `cd_read` |
| 34 | 2 | `v_wait` |
| 35 | 2 | `SysDeqIntRP` |
| 36 | 2 | `StCdInterrupt` |
| 37 | 2 | `SetPatchPad` |
| 38 | 2 | `SetDefDrawEnv` |
| 39 | 2 | `send_pad` |
| 40 | 2 | `ReturnFromException` |
| 41 | 2 | `remove_ChgclrPAD` |
| 42 | 2 | `patch_pad` |
| 43 | 2 | `HookEntryInt` |
| 44 | 2 | `ClearOrderingTables` |
| 45 | 2 | `CdRead2` |
| 46 | 1 | `trapIntr` |
| 47 | 1 | `SysEnqIntRP` |
| 48 | 1 | `StUnSetRing` |
| 49 | 1 | `StSetStream` |
| 50 | 1 | `StopPAD2` |
| 51 | 1 | `StopPAD` |
| 52 | 1 | `StGetNext` |
| 53 | 1 | `StGetBackloc` |
| 54 | 1 | `StFreeRing` |
| 55 | 1 | `StClearRing` |
| 56 | 1 | `StartPAD2` |
| 57 | 1 | `startIntrVSync` |
| 58 | 1 | `startIntrDMA` |
| 59 | 1 | `SsUtReverbOn` |
| 60 | 1 | `SpuSetCommonAttr` |
| 61 | 1 | `SpuRSetVoiceAttr` |
| 62 | 1 | `spu_note2pitch` |
| 63 | 1 | `SetVideoMode` |
| 64 | 1 | `setjmp` |
| 65 | 1 | `ResetEntryInt` |
| 66 | 1 | `RemovePatchPad` |
| 67 | 1 | `PAD_init2` |
| 68 | 1 | `PAD_init` |
| 69 | 1 | `PadInit` |
| 70 | 1 | `PAD_dr` |
| 71 | 1 | `memclr_3` |
| 72 | 1 | `memclr_2` |
| 73 | 1 | `memclr_1` |
| 74 | 1 | `LoadTPage` |
| 75 | 1 | `LoadClut2` |
| 76 | 1 | `InitPAD2` |
| 77 | 1 | `FntFlush` |
| 78 | 1 | `EnablePAD` |
| 79 | 1 | `DisablePAD` |
| 80 | 1 | `data_ready_callback` |
| 81 | 1 | `ClearTickList` |
| 82 | 1 | `ClearHamsterCount` |
| 83 | 1 | `CD_vol` |
| 84 | 1 | `CD_searchdir` |
| 85 | 1 | `CdReset` |
| 86 | 1 | `CD_ready` |
| 87 | 1 | `CdReadMode` |
| 88 | 1 | `CdReadCallback` |
| 89 | 1 | `CD_newmedia` |
| 90 | 1 | `CD_initvol` |
| 91 | 1 | `CD_initintr` |
| 92 | 1 | `CD_init` |
| 93 | 1 | `CdInit` |
| 94 | 1 | `CD_getsector2` |
| 95 | 1 | `CD_getsector` |
| 96 | 1 | `CD_datasync` |
| 97 | 1 | `CD_cachefile` |
| 98 | 1 | `BIOS_96_remove` |
