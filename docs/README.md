---
title: "Skullmonkeys (SLES-01090) Documentation"
category: root
tags: []
---

# Skullmonkeys (SLES-01090) Documentation

This documentation covers the reverse engineering of **Skullmonkeys** (PAL SLES-01090) for the PlayStation 1, with a focus on the BLB archive format and game data structures.

> **Clean-room naming caveat:** Function names, struct names, and field names are inferred labels from reverse engineering, not original source symbols. Ghidra datatypes are the current working source of truth for decompiler analysis, but every name should still be treated as a hypothesis backed by specific code/data evidence.

## Quick Start

- **[Decompilation Guide](decompilation-guide.md)** - How to add new functions to the decompilation
- **[Compiler Quirks](compiler-quirks.md)** - Required compiler version, codegen quirks, and matching workarounds (read before decompiling!)
- **[BLB File Format Overview](blb/README.md)** - Start here for understanding the game's data format
- **[Knowledge Gaps](KNOWLEDGE_GAPS.md)** - What we still don't understand
- **[Code-Structure TODO](TODO.md)** - Cleanup/naming backlog (things we understand but haven't organized)
- **[Systems Index](SYSTEMS_INDEX.md)** - Complete documentation index

## Documentation Structure

### BLB File Format (`blb/`)
The GAME.BLB archive format and its contents:

| Document | Description |
|----------|-------------|
| [README.md](blb/README.md) | BLB format overview and file hierarchy |
| [header.md](blb/header.md) | BLB header structure (0x1000 bytes) |
| [level-metadata.md](blb/level-metadata.md) | Level entry format (0x70 bytes each) |
| [asset-types.md](blb/asset-types.md) | Complete asset type reference (100-700) |
| [toc-format.md](blb/toc-format.md) | TOC and sub-TOC structures |

### Runtime Systems (`systems/`)
Game engine subsystems and runtime behavior:

| Document | Description |
|----------|-------------|
| [tiles-and-tilemaps.md](systems/tiles-and-tilemaps.md) | Tile graphics and tilemap rendering |
| [collision.md](systems/collision.md) | **Tile collision attributes and physics** |
| [sprites.md](systems/sprites.md) | RLE sprite format and lookup system |
| [animation-framework.md](systems/animation-framework.md) | **5-layer animation system with sequences** |
| [entities.md](systems/entities.md) | Entity system and spawn data |
| [fsm-callback-patterns.md](systems/fsm-callback-patterns.md) | Ghidra-backed FSM/callback slot architecture |
| [entity-identification.md](systems/entity-identification.md) | **Entity type identification guide** |
| [player-system.md](systems/player/player-system.md) | **Player mechanics, powerups, death** |
| [player-state-fsm.md](systems/player/player-state-fsm.md) | Ghidra-backed normal player FSM slot table |
| [player-physics.md](systems/player/player-physics.md) | **Player physics constants and movement** |
| [audio.md](systems/audio.md) | SPU audio sample system |
| [rendering-order.md](systems/rendering-order.md) | Layer/entity z-ordering and priorities |
| [level-loading.md](systems/level-loading.md) | Stage loading state machine |
| [game-loop.md](systems/game-loop.md) | Main loop and mode callbacks |

### Architecture (`architecture/`)

| Document | Description |
|----------|-------------|
| [memory-layout.md](architecture/memory-layout.md) | Section organization and PSY-Q memory layout |
| [source-directory-hypothesis.md](architecture/source-directory-hypothesis.md) | Ghidra-backed high-level source tree / architecture hypothesis |

### Reference (`reference/`)
Technical reference material:

| Document | Description |
|----------|-------------|
| [items.md](reference/items.md) | **Complete item/powerup reference with verified addresses** |
| [entity-types.md](reference/entity-types.md) | **Entity callback table (121 types) and type mappings** |
| [cheat-codes.md](reference/cheat-codes.md) | **All 22 cheat codes with button sequences** |
| [level-data-context.md](reference/level-data-context.md) | LevelDataContext structure (128 bytes) |
| [game-functions.md](reference/game-functions.md) | Key function addresses and purposes |
| [pal-jp-comparison.md](reference/pal-jp-comparison.md) | Regional version differences |

### Analysis (`analysis/`)
Ongoing research and unverified findings:

| Document | Description |
|----------|-------------|
| [KNOWLEDGE_GAPS.md](KNOWLEDGE_GAPS.md) | Knowledge gaps (canonical; absorbed the historical gap-analysis) |
| [unconfirmed-findings.md](analysis/unconfirmed-findings.md) | Observations awaiting verification |
| [port-decomp-findings.md](analysis/port-decomp-findings.md) | Struct maps / data tables / name corrections harvested from the `port/decomp/` functional-C reconstructions |
| [struct-field-cleanup-2026-06-12.md](analysis/struct-field-cleanup-2026-06-12.md) | Ghidra-backed cleanup of placeholder struct field names |
| [hd-films.md](analysis/hd-films.md) | Films and art: the preferred restore-first approach, and upscaling results so far |

### Project Status

| Document | Description |
|----------|-------------|
| [KNOWLEDGE_GAPS.md](KNOWLEDGE_GAPS.md) | **Current gaps in understanding** |
| [SYSTEMS_INDEX.md](SYSTEMS_INDEX.md) | Complete documentation index with status |

## Key Addresses (PAL SLES-01090)

| Address | Name | Description |
|---------|------|-------------|
| 0x800AE3E0 | blbHeaderBuffer | BLB header loaded at game boot |
| 0x8009DCC4 | LevelDataContext | Level loading state (GameState+0x84) |
| 0x8009B4B4 | g_GameBLBFile | CdlFILE structure for GAME.BLB |
| 0x800A59F0 | g_GameBLBSector | BLB starting sector (0x146) |

## Tools

- **`docs/blb.hexpat`** - ImHex template (source of truth for format)
- **`tools/extract_blb/`** - Python BLB extraction tool

## Related Projects

- **[evil-engine](../../evil-engine/)** - Godot 4.5 viewer/editor using C99 core
- **PCSX-Redux** - Emulator with debugging support

## Verification Status

| Category | Status |
|----------|--------|
| BLB header format | ✅ Fully verified |
| Level metadata | ✅ Fully verified |
| Asset types 100-700 | ✅ Fully verified |
| Sprite format | ✅ Fully verified |
| Entity system | ✅ Fully documented (121 types) |
| Tile collision | ✅ Complete (collision-complete.md) |
| Animation system | ✅ 5-layer framework documented |
| Camera system | ✅ Smooth scrolling documented |
| Audio system | ✅ SPU format verified |
| GameState structure | ⚠️ ~75% fields documented |
| Boss AI | ⚠️ ~40% depth documented |
| Sound effect IDs | ⚠️ ~35% mapped |

**Overall Coverage**: ~85% (see [KNOWLEDGE_GAPS.md](KNOWLEDGE_GAPS.md) for details)
