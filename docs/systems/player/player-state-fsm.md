---
title: "Player State FSM"
category: systems/player
tags: [systems, player, state, fsm]
---

# Player State FSM

**Date:** 2026-06-12  
**Basis:** Ghidra `.sdata` state-slot scan, `Entity_SetState @ 0x8001EAAC` xrefs, and current inferred `PlayerEntity` / `PlayerState` structs.  
**Clean-room caveat:** State names are inferred labels from Ghidra. They are not original source names, and some labels describe observed behavior only partially.

## Summary

The normal platformer player uses the same 8-byte `FSMStateSlot` pattern described in `../fsm-callback-patterns.md`. Its primary contiguous state table begins at `0x800A5D20` and contains 53 direct slots before the late-player/cleanup run that begins at `0x800A5ECC`.

The player is not driven by one enum field. The active behavior is a callback installed through `Entity_SetState`, while many state-init functions install secondary callbacks with `Entity_SetOnExit`. Input, physics, animation, collision, and powerup effects are layered through callbacks and fields in `PlayerEntity`.

## Core structures involved

| Struct / region | Important fields | Role |
|-----------------|------------------|------|
| `Entity+0x00/+0x04` | `tickMarker`, `tickCallback` | Per-frame dispatch through `World_PlaceEntities`. |
| `Entity+0x08/+0x0C` | `eventMarker`, `eventCallback` | Collision/trigger/damage event handler. |
| `SpriteEntity+0x98..0xAC` | `queuedState*`, `activeState*`, `exitCallback*` pairs | Used by `Entity_SetState`, `Entity_ProcessQueue`, and `Entity_SetOnExit`; `+0xA8/+0xAC` is an exit/finalizer hook, not the primary state pair. |
| `PlayerEntity+0x100` | `pInput` | Active controller input pointer. |
| `PlayerEntity+0x104/+0x108` | `inputStateMarker`, `inputStateCallback` | Player-specific input/secondary state slot. |
| `PlayerEntity+0x110/+0x114` | fixed-point Y/X velocity | Main platformer movement accumulators. |
| `PlayerState @ 0x8009B1D8` | inventory/powerup/boss fields | Persistent state pointed to by `g_pPlayerState @ 0x800A597C`. |

## Primary player state slots

These are direct `[0xFFFF0000, handler]` slots. The table below groups them by observed behavior rather than claiming original enum categories.

Notes on `PlayerStateInit_*` rows come from the sprite each state loads. The section headings below predate
those identifications, so a few rows sit under a heading that no longer fits.

### Baseline / idle / movement

| Slot | Handler | Notes |
|------|---------|-------|
| `0x800A5D20` | `Player_Idle @ 0x80066CE0` | Idle entry / baseline state init. |
| `0x800A5DA0` | `Player_RandomIdle @ 0x800670BC` | Idle animation variation. |
| `0x800A5DA8` | `Player_IdleLookAround @ 0x80066F60` | Idle look-around variant. |
| `0x800A5DD0` | `Player_RunOutOfTurn @ 0x8006762C` | Start running after a turn (`SQ_KLAY_RUN_START`). |
| `0x800A5E10` | `Player_RunStart @ 0x8006736C` | Start running (`SQ_KLAY_RUN_START`). |
| `0x800A5E18` | `Player_Turn @ 0x800674CC` | Turn around (`SQ_KLAY_TURN`). |
| `0x800A5E20` | `Player_PushWall @ 0x80067FC8` | Push against a wall (`SQ_KLAY_PUSH_WALL`). |
| `0x800A5E60` | `Player_PushWallRelease @ 0x80068130` | Stop pushing a wall (`SQ_KLAY_PUSH_WALL`, from frame 0xE). |
| `0x800A5E68` | `Player_ShootJumping @ 0x80069754` | Shoot in the air (`SQ_KLAY_SHOOT_JUMPING`). |
| `0x800A5EEC` | `Player_Land @ 0x8006888C` | Land (`SQ_KLAY_LAND_NORMAL` / `_LAND_FROM_FALL`). |

### Jumping / falling / landing

| Slot | Handler | Notes |
|------|---------|-------|
| `0x800A5DC8` | `Player_ButtBounce @ 0x80069200` | Bounce off something on his backside (`SQ_KLAY_BUTT_BOUNCE*`). |
| `0x800A5E08` | `Player_ContinueShootRunning @ 0x80067798` | Shot in progress, now running (`SQ_KLAY_SHOOT_RUNNING`). |
| `0x800A5E30` | `Player_DuckDown @ 0x8006A584` | Duck (`SQ_KLAY_DUCK_DOWN`). |
| `0x800A5E48` | `Player_RunStop @ 0x80067A34` | Stop running (`SQ_KLAY_RUN_STOP`). |
| `0x800A5E50` | `Player_RunFast @ 0x80067E28` | Run fast (`SQ_KLAY_RUN_FAST`). |
| `0x800A5E58` | `Player_Run @ 0x800678D4` | Run (`SQ_KLAY_RUN_NORMAL`). |
| `0x800A5E90` | `Player_DuckTurn @ 0x8006A940` | Turn while ducking (`SQ_KLAY_DUCK_TURN`). |
| `0x800A5EDC` | `Player_LandFromRide @ 0x80068D38` | Landing after platform/ride motion. |

### Bounce / collision response

| Slot | Handler | Notes |
|------|---------|-------|
| `0x800A5D30` | `Player_Fall @ 0x8006864C` | Fall (`SQ_KLAY_FALL`). |
| `0x800A5D38` | `Player_BlownDownRight @ 0x8006AE0C` | Selected by `Player_HitTile`. |
| `0x800A5D40` | `Player_BlownDown @ 0x8006AE58` | Bounce up setup. |
| `0x800A5D48` | `Player_BlownDownLeft @ 0x8006AE94` | Bounce up with extra velocity. |
| `0x800A5D50` | `Player_KnockedRight @ 0x8006ADBC` | Bounce down setup. |
| `0x800A5D58` | `Player_KnockedLeft @ 0x8006AEDC` | Quick-turn/collision response. |
| `0x800A5D60` | `Player_BlownUpRight @ 0x8006AD70` | Launching bounce. |
| `0x800A5D68` | `Player_KnockedUp @ 0x8006AD34` | Primary bouncy-surface callback. |
| `0x800A5D70` | `Player_BlownUpLeft @ 0x8006AF28` | Alternate bounce down / fast response. |
| `0x800A5E00` | `Player_ContinueShootJumping @ 0x80068F80` | Shot in progress, now airborne (`SQ_KLAY_SHOOT_JUMPING`). |
| `0x800A5F14` | `Player_ClearBounceFlag @ 0x800691D8` | Bounce flag cleanup. |
| `0x800A5F1C` | `Player_StopBouncingAndShooting @ 0x800691E8` | Clears the bounce flag and `isShooting`. |

### Death / respawn / damage

| Slot | Handler | Notes |
|------|---------|-------|
| `0x800A5D78` | `Player_BackToBody @ 0x8006C95C` | End a Phart Head run and return to the body (`SQ_KLAY_PU_FARTHEAD`). |
| `0x800A5D80` | `Player_Die @ 0x8006A0B8` | Death state. |
| `0x800A5D98` | `Player_StartDying @ 0x80069EF4` | Death start / setup. |
| `0x800A5EA8` | `Player_JumpOffPole @ 0x8006B974` | Jump off a pole (`SQ_KLAY_JUMP_NORMAL`). |
| `0x800A5EB0` | `Player_PoleUp @ 0x8006B3F8` | Climb up a pole (`SQ_KLAY_CLIMB_POLE_UP`). |
| `0x800A5EB8` | `Player_PoleDown @ 0x8006B4F4` | Climb down a pole (`SQ_KLAY_CLIMB_POLE_DOWN`). |
| `0x800A5EF4` | `Player_PoleFall @ 0x8006BC04` | Fall off a pole (`SQ_KLAY_CLIMB_POLE_FALL`). |
| `0x800A5F34` | `Player_StopPoleSound @ 0x8006B634` | Sound/voice cleanup callback. |

### Teleport / checkpoint / level exit

| Slot | Handler | Notes |
|------|---------|-------|
| `0x800A5DB8` | `Player_LeaveLevel @ 0x8006A214` | Level-exit teleporter. |
| `0x800A5DC0` | `Player_EnterLevel @ 0x8006A3F8` | Appear at level start or teleporter arrival (`SQ_KLAY_ENTER_LEVEL`). |
| `0x800A5DE0` | `Player_PhartHead @ 0x8006BF2C` | Use a Phart Head (`SQ_KLAY_PU_FARTHEAD`). |
| `0x800A5DF0` | `Player_SuperWillie @ 0x8006C3AC` | Use a Super Willie (`SQ_KLAY_PU_SUPERWILLIE`). |
| `0x800A5DF8` | `Player_ShootStanding @ 0x800698B8` | Shoot while standing (`SQ_KLAY_SHOOT_STANDING`). |
| `0x800A5E28` | `Player_ContinueShootDucking @ 0x8006A6E4` | Shot in progress, now ducking. |
| `0x800A5E38` | `Player_ShootRunning @ 0x80069A3C` | Shoot while running (`SQ_KLAY_SHOOT_RUNNING`). |
| `0x800A5E88` | `Player_ShootDucking @ 0x80069BBC` | Shoot while ducking (`SQ_KLAY_SHOOT_DUCKING`). |
| `0x800A5E98` | `Player_ContinueShootStandingFromDuck @ 0x8006ABF8` | Shot in progress, stood up from a duck. |
| `0x800A5EA0` | `Player_DuckGetUp @ 0x8006AA9C` | Stand up from a duck (`SQ_KLAY_DUCK_GET_UP`). |
| `0x800A5F24` | `Player_ToExit @ 0x8006B2DC` | Begin level-exit transition. |
| `0x800A5F2C` | `Player_ExitDone @ 0x80069EA4` | Level-exit completion. |
| `0x800A5F44` | `Player_PhartHeadDone @ 0x8006C0AC` | End of the Phart Head animation. |
| `0x800A5F54` | `Player_SuperWillieDone @ 0x8006C7CC` | End of the Super Willie animation. |

### Powerup / special action / misc

| Slot | Handler | Notes |
|------|---------|-------|
| `0x800A5D88` | `Player_CrouchSlide @ 0x800682A4` | Crouch/slide entry. |
| `0x800A5D90` | `Player_DebugCamera @ 0x8006D910` | Debug fly camera (`g_GameFlags` bit 0). |
| `0x800A5DB0` | `Player_Jump @ 0x80068B48` | Jump (`SQ_KLAY_JUMP_NORMAL`). |
| `0x800A5DD8` | `Player_PhoenixHand @ 0x8006BDD4` | Use a Phoenix Hand (`SQ_KLAY_PU_BIRD_THING`). |
| `0x800A5DE8` | `Player_UniverseEnema @ 0x8006C0D8` | Universe Enema powerup activation. |
| `0x800A5E40` | `Player_ContinueShootStandingFromRun @ 0x80067CF0` | Shot in progress, stopped running. |
| `0x800A5E70` | `Player_ChuteOpen @ 0x8006D048` | Open the parachute (`SQ_KLAY_FLIGHTY_CHUTE_OPEN`). |
| `0x800A5E78` | `Player_ChuteClose @ 0x8006D548` | Close the parachute (`SQ_KLAY_FLIGHTY_CHUTE_CLOSE`). |
| `0x800A5E80` | `Player_ChuteTurn @ 0x8006D3C8` | Turn under the parachute (`SQ_KLAY_FLIGHTY_TURN`). |
| `0x800A5EC0` | `Player_PoleStop @ 0x8006B658` | Stop moving on a pole (`SQ_KLAY_CLIMB_POLE_IDLE`). |
| `0x800A5ECC` | `Player_Elevator @ 0x8006D724` | Elevator: carried up by collision tile `0x53`. |
| `0x800A5ED4` | `Player_GrabPole @ 0x8006B7F8` | Grab a pole (`SQ_KLAY_CLIMB_POLE_LAND`). |
| `0x800A5EE4` | `Player_ContinueShootStandingFromAir @ 0x80068A0C` | Shot in progress, landed. |
| `0x800A5EFC` | `Player_HideGlow @ 0x800672F4` | Render/halo side-effect callback. |
| `0x800A5F04` | `Player_StopShooting @ 0x80069D3C` | Clears `isShooting`. |
| `0x800A5F0C` | `Player_StopRunSound @ 0x80067F90` | Sound cleanup + state cleanup. |
| `0x800A5F3C` | `Player_LetGoOfPole @ 0x8006BD80` | Removes attached helper entity. |
| `0x800A5F4C` | `Player_KillAllEnemies @ 0x8006C278` | Universe Enema effect. |
| `0x800A5F5C` | `Player_NormalHitbox @ 0x8006D6C8` | Restore normal hitbox after mode/powerup. |

## Transition patterns observed

1. **Input-driven transitions:** grounded/airborne state handlers inspect `PlayerEntity.pInput` and choose a new state slot with `Entity_SetState`.
2. **Collision-byte transitions:** `Player_HitTile @ 0x8005A630` maps tile/collision bytes to bounce state slots.
3. **Animation/timer finalizers:** many state init functions call `Entity_SetOnExit`, installing an exit/finalizer hook in `SpriteEntity+0xA8/+0xAC`. That hook runs before being replaced, before `Entity_SetState` installs a new state, and before a callback sequence step. Player examples clear airborne/bounce flags, stop sounds, restore hitboxes, remove attached helper entities, or complete checkpoint/powerup effects.
4. **Event-handler transitions:** trigger zones, hazards, pickups, and checkpoints call `Entity_SetState` from event handlers rather than directly changing an enum.
5. **Powerup overlay transitions:** shrink, hamster, halo, Universe Enema, and projectile actions use the same player state mechanism but also modify persistent `PlayerState` fields and child entities.

## What this replaces in older notes

Older player docs sometimes describe “4 main state callbacks” or model `PlayerEntity+0x104/+0x108` as a simple secondary state enum. Ghidra now shows a broader callback-slot architecture:

- `+0x104/+0x108` is the player-specific input/secondary callback slot.
- The normal player has more than 50 named state slots in `.sdata`.
- Transitions are callback installs, not enum assignments.
- Some table entries are cleanup/follow-up callbacks, not long-lived movement states.

## Follow-ups

- Build an edge graph by decompiling every `Entity_SetState` caller in the `0x80058000-0x8006DFFF` range.
- Rename ambiguous handlers such as `Player_Fall` after tracing their installed sub-callbacks.
- Build a focused `Entity_SetOnExit` table for the player range that separates flag cleanup, sound cleanup, hitbox restoration, and delayed powerup effects.
- Merge this table with runtime traces from `game_watcher.lua` to separate frequent gameplay states from rare cutscene/death/checkpoint states.
