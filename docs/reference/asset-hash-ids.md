---
title: "32-bit Opaque IDs (asset hashes & magic tokens)"
category: reference
tags: [reference, asset, hash, ids]
---

# 32-bit Opaque IDs (asset hashes & magic tokens)

Investigation 2026-06-15. Supersedes the "4-letter packed ASCII" description that appears in
several Ghidra plate comments (e.g. `GliderEventHandler`, the multi-segment contact pipeline).
**That description is wrong** — see below.

## What they are

The engine is full of 32-bit constants that look like hashes: `0x21842018` (player sprite),
`0x7003474c` (pickup SFX), `0x8B603980` (burst particle), `0x10D86282` (glider spawn-variant
token). They appear in three roles, but are **one flat namespace**:

| Role | Passed to | Example |
|---|---|---|
| Sprite id | `SetEntitySpriteId`, `InitEntitySprite(entity, id, …)` | `0x21842018` Klaymen |
| Sound id | `PlaySoundEffect(id, pan, force)` | `0x7003474c` item pickup |
| Event payload | dispatched as the event `arg`: "use THIS asset" | `0x8B603980` spawn burst particle on 0x1002 hit |
| Discriminator token | compared for equality to select a code path | `0x10D86282` / `0xB0C10420` glider on/off (event 1) |

The asset **type** is not encoded in the bits — it comes from which BLB container the id is looked
up in (TOC type `600`=sprites, `601`=audio; see `docs/blb/toc-format.md`). The same 32-bit value
space is reused for sprites, sounds, particles, and opaque discriminator tokens.

## The "packed ASCII" claim is false

Byte analysis of the supposed "4-letter packed ASCII IDs":

```
0x1020AC7D -> 10 20 AC 7D   ". .}"   2/4 printable
0x10D86282 -> 10 D8 62 82   "..b."   1/4 printable
0xB0C10420 -> B0 C1 04 20   "... "   1/4 printable
0x8B603980 -> 8B 60 39 80   ".`9."   2/4 printable
0x90810000 -> 90 81 00 00   "...."   0/4 printable
```

These are high-entropy values with non-printable bytes in random positions — not 4-letter strings.
They are **opaque hashes**, almost certainly computed from asset names by an offline build tool.

Likely origin of the mixup: the BLB *header* has genuine `char[4]` "short name" fields
(`docs/blb/header.md` +0x08) and the BLB carries human-readable **level titles**
("Skullmonkey Gate", "Monkey Mage", …). Those are real ASCII — but they are level/section names,
a different thing from these per-asset hashes.

## How they resolve at runtime

There is **no string-hashing function in the binary**. The runtime only does *equality compares*:

- Sprites: `LoadSpriteFramesToVRAM` / the 20-slot layer cache scan `slot.spriteHash == id`
  (@ 0x8009AE58); on miss it parses the matching BLB container entry.
- Sounds: id is matched against BLB audio container (`601`) entries.
- Discriminator tokens: literal `if (eventArg == 0x10D86282)` branches.

So the IDs are baked into both the code and the BLB TOC at build time; the game never reverses them.

## Are the original names recoverable?

**Not from the ROM.** Confirmed:

- No string→hash function exists in the binary (grepped the full decompile; every `spriteHash`
  reference is a *consumer*, never a producer).
- No asset-name strings in rodata — only CD filenames (`\GAME.BLB;1`, `\MUSIC1.XA;1`) and PSY-Q
  library debug strings.
- The BLB asset containers are keyed by hash only; there is no per-asset name directory (the BLB
  *does* hold level titles + 2/4-char section codes, but not a sprite/sound name table).

Recovering original names would require either the external build tool's hash algorithm + a name
wordlist (algorithm unknown; not present here), or an asset-name list from another SKU/build.

## Empirical investigation (2026-06-15) — name recovery attempt

Used the extracted assets (`./extracted/<LEVEL>/.../601_audio_samples.bin` etc.) where each
container is `count:u32` then `(id, size, offset)` triples, sorted ascending by id (binary-search
lookup). Findings:

- **IDs are globally stable per asset.** Across 117 audio containers / 227 unique sample ids,
  **226 are byte-identical** wherever they appear. So an id is a deterministic function of asset
  *identity*, not of pool position (rules out per-level sequential numbering).
- **Exactly one collision:** id `0x60830860` is `SNOW` (34528 bytes) vs `RUNN` (7456 bytes) — two
  different sounds. A uniform 32-bit *content* hash colliding even once among 227 items is ~6e-6
  likely, so this is the signature of a **name hash** (a shared-name asset overridden per level),
  not a content hash.
- **Content-checksum ruled out:** CRC32 / CRC32^-1 / Adler-32 / FNV-1a / byte-sum over each
  sample's raw bytes match **0/227** ids.
- **No hash function exists in the game binary.** Every `spriteHash` reference is a consumer;
  asset lookup is binary search over the pre-baked sorted ids. The password system
  (`DecodePassword` @0x80025e48) uses bit-permutation tables + a 3-bit checksum, not a string hash.
- **Dictionary attack negative.** 8 algorithms (crc32, crc32^-1, djb2, djb2a, sdbm, fnv1, fnv1a,
  elf) × ~1600 candidate strings (level codes, official enemy names, SFX vocabulary, with
  case + `.vag/.spr/.tim/...` extension transforms) against the full 639-id pool → **0 hits**.
- **No name table in any BLB.** retail / `beta.blb` / `slps-01501` (JP) / `papx-90053` (demo) contain
  no asset-name strings — only level *titles* and the header's 2/4-char section codes; the apparent
  "strings" in asset bodies are PCM/pixel bytes that fall in the printable range.

**Conclusion:** the ids are opaque, build-time, name-derived hashes (likely a non-standard or
seeded algorithm), and the generator + name list lived only in the lost asset-build pipeline.
**Original names are not recoverable from any shipped artifact.** Pursue role/behavior labels
instead. (A future long-shot: a multi-GB brute force of a seeded/custom hash, or locating the
original Neverhood/DreamWorks asset toolchain.)

## Hash-family analysis (2026-06-15, round 2)

Goal: identify the hash *algorithm* so names could be brute-forced. Result: narrowed the family,
did not crack it. Engine lineage (per AWN "Our Animation Process", Mike Dietz, Dec 1997):
Skullmonkeys reuses the **same engine as the PC game The Neverhood** (programmers Kenton Leach,
Tim Lorenzen, Brian Bellfield; assets authored in Kenton Leach's **ToolX**). The Neverhood's
resource hash (`calcHash`, ScummVM `engines/neverhood/resource.cpp`) is a sparse **bit-toggle**
hash:

```c
uint32 calcHash(const char *s){ uint32 h=0,sh=0; for(;*s;s++){ char c=*s;
  if(isalnum(c)){ if(islower(c))c-=32; else if(isdigit(c))c+=22; sh+=c-64; if(sh>=32)sh-=32;
                  h ^= 1u<<sh; } } return h; }
```

Findings:

- **The ids are a sparse bit-toggle hash, NOT a content/CRC/multiplicative hash.** Real id
  popcount averages **10.9/32** (every bit position is used, p≈0.34); a CRC/FNV/multiplicative
  hash would average **16/32** (p=0.5). 639 ids put this ~46σ from uniform. `calcHash` of a
  realistic ~15-char filename averages popcount ~10.6 — a direct match. This rules out the entire
  content-hash family and matches the Neverhood bit-toggle family.
- **One unified name-hash namespace.** `sprite_id`, `anim_id` (animations cross-reference other
  sprites by hash), and sound ids are all 32-bit hashes; frame `callback_id`s are small indices
  (1–53), not hashes. Assets reference each other by name-hash — classic hashed-filename system.
- **Per-type hot bits** suggest type-specific name prefixes/extensions: sound ids set bit 6 in 82%
  of cases; sprite ids favour bits 4/19 (~67%). A shared prefix per asset class biases a few bits
  the same way — consistent with `calcHash` over names like `S_*`/`*.SPR`/etc.
- **Could NOT confirm `calcHash` is the exact Skullmonkeys function.** Skullmonkeys' BLB layout
  differs from The Neverhood's (no `0x02004940` magic; different container TOC), so the hash may be
  a variant. Every low-noise known-plaintext test was negative: `calcHash(levelcode)` is not in the
  level's own metadata entry (0/26); a dictionary of game vocabulary × 9 algorithms × transforms
  hit 0/639 ids; whole-binary searches for `calcHash(code)` were statistically indistinguishable
  from random (13/26 real vs 13.9/26 random control).
- **No name corpus exists to confirm against.** Neverhood BLBs store only hashes (pyBLB emits
  synthetic `file{id}` names); no shipped Skullmonkeys/Neverhood artifact carries asset filenames.

**Net:** the ids are sparse bit-toggle **name-hashes**, in one cross-referenced namespace, over
type-prefixed asset names. Recovery still blocked on the missing piece: a list of real asset names
(from ToolX/the build pipeline or a leaked asset tree).

## Round 3 (2026-06-15): calcHash empirically ruled out; no hasher in the binary

A corpus/dictionary attack was run against **11 known-role anchor ids** (verified present in the
extracted pool): player/Klaymen `0x21842018`, Green-Bullets `0xb8700ca1`, Phoenix-Hand `0x9158a0f6`,
Phart-Head `0x8c510186`, 1-up `0xa9240484`, Klogg-ball `0x0c34aa22`, Moving-Platform-A `0x88783718`,
Sparkle `0x6a351094`, jump-sound `0x00248e52`, pickup-sound `0x7003474c`, projectile `0x168254b5`.

- Corpus: ~2000 function-name tokens (the dev's own vocabulary) + manual/enemy/item names.
- Grammar: prefix × token × suffix × extension (`S_`, `SPR`, numbers, `STAND/WALK/...`, `.SPR/.VAG/...`).
- Hashes: `calcHash` + two bit-toggle variants. **~5.8M candidate names × 2 variants → 0 hits** on
  any of the 11 anchors. (An earlier 14.6M-name run against the whole pool produced only collision
  false positives, e.g. `S_JUMP01.SND` → a *menu-sprite* id.)
- **No string→u32 hash function exists in the game.** A structural scan of all ~2400 decompiled
  functions found none that consumes a `char*`/`byte*` and accumulates it (shift/xor/mul) into a
  returned `uint`. Cheats are button sequences, not hashed strings. The game only binary-searches
  pre-baked ids; the hasher was build-time only.

## Round 4 (2026-06-15): multi-version comparison (disks/blb + beta binary)

- **Region builds share assets.** SLES-01090 (PAL) ≡ SLUS-00601 (US) BLB (identical). JP (SLPS-01501),
  demo (PAPX-90053), and SLES-01091/92 differ.
- **Beta vs retail = same names, different data → proves name-hash.** The prototype `GAME.BLB`
  (`disks/prototype/ext/GAME.BLB`, Dec 16 1997) is byte-different from retail yet its container-ID set
  is **100% identical (2820/2820**, all anchors present). Content was re-packed between beta and
  release but the IDs didn't move — so an ID depends only on the asset *name*, not its bytes. Confirms
  the name-hash conclusion independently (cf. the within-retail `0x60830860` collision). The hash +
  asset-name set were frozen ≥6 months before release.
- **Beta binary** (`disks/prototype/ext/SLUS_006.01`, 639 KB debug build) gives the engine's own
  vocabulary via debug strings — `sprt`, `seq` (sequence = ToolX animation file), `sndEfx`, `tile`,
  `clut`, `tpage`, `xtile`, `Master`, `Overlay`, `Layers`, `SubLevels`, `event` — and confirms
  ID-based lookup (`MISSING SEQ $%x`). A disassembly scan found **no bit-toggle hash loop**
  (`sllv 1`+`xor`+`lbu`) and no string→u32 hasher: even the debug build uses pre-baked IDs. No symbol
  table, no asset filenames.

**Net of round 4:** comparison corroborates everything (name-hash, frozen early, ID-based runtime) but
no shipped build (4 region retails, beta, JP, demo) carries a name table, a hasher, or symbols. The
missing piece is not on any disc we have.

## Round 5 (2026-06-15): demo disc (disks/demo, internal codename "N2")

The demo disc bundles two builds: `N1/` = The Neverhood (different game, ignore) and `N2/` =
Skullmonkeys (`disks/demo/N2/`).

- **Demo content = first 8 levels, strict subset.** Demo `GAME.BLB` level table: MENU, PHRO, SCIE,
  TMPL, FINN, MEGA, BOIL, SNOW. The other 18 retail levels (incl. 4 of 5 bosses — HEAD/GLEN/WIZZ/KLOG)
  are absent; **0 demo-only levels**. Container-ID scan: 1605 demo ids, 1488 shared with retail,
  ~1332 retail-only (the missing levels' assets).
- **Useful by-product: per-level ID attribution.** An ID present in the demo belongs to one of the 8
  demo levels or to common assets; an ID absent from the demo belongs to one of the 18 missing levels
  (e.g. CSTL-only IDs are Castle-de-los-Muertos assets). This sharpens role/level labeling and a
  future targeted wordlist — but is not name recovery.
- **`N2.EXE` is a stripped JP-derived demo build** (`BISLPS-01501NH00`, Jul 21 1998): even more
  stripped than the beta SLUS binary — no `MISSING SEQ`/`cant alloc` game strings, no asset names,
  and no string→u32 hasher in its disassembly. Least useful of the three binaries for the hash.

**Net of round 5:** the demo confirms scope and enables level attribution, but carries no names/hasher
either. On-disc avenues (4 region retails + beta + demo + JP, plus 7 BLB variants and 3 binaries) are
exhausted. `disks/demo/N1/` is The Neverhood, not Skullmonkeys; it is useful only as weak
engine-lineage context, not as direct evidence for Skullmonkeys ids.

**Revised conclusion:** the Neverhood `calcHash` is **disfavored** for Skullmonkeys (it fails on every
verified anchor over millions of plausible names) — Skullmonkeys uses a *different, unknown* sparse
hash. A forward dictionary/brute-force attack **cannot proceed** without the algorithm, and the
algorithm is not in any shipped artifact. **Practical name recovery is blocked** pending an external
input: the original asset tree / ToolX build tool, or ≥1 confirmed `(name → id)` pair from a dev or
leaked source (which would pin the algorithm and unlock a verifiable dictionary attack). Repro
scripts for all rounds are in this session's history.

## Round 6 (2026-06-15): PAL localization deltas crack the hash structure

Important scope note: the `disks/demo/N1/` folder is **The Neverhood**, not Skullmonkeys, so it is
not used as evidence here except as engine-history context. This round uses only Skullmonkeys BLBs:
SLES-01090 = English, SLES-01091 = French, SLES-01092 = German.

New repro helper: `tools/scripts/asset_hash_probe.py` parses Skullmonkeys BLBs directly and can
summarize pools / diff located container entries:

```bash
python3 tools/scripts/asset_hash_probe.py --pool
python3 tools/scripts/asset_hash_probe.py --diff disks/blb/sles-01090.blb disks/blb/sles-01091.blb
python3 tools/scripts/asset_hash_probe.py --diff disks/blb/sles-01090.blb disks/blb/sles-01092.blb
python3 tools/scripts/asset_hash_probe.py --regional
python3 tools/scripts/asset_hash_probe.py --dict
python3 tools/scripts/asset_hash_probe.py --lang
```

Findings:

- English retail / US / beta all have the same 642 unique sprite+animation+audio id pool. French
  and German keep the same counts, but replace exactly **23 unique top-level sprite ids**. Audio ids
  and internal animation ids do **not** change. Those 23 replacements appear at 198 located TOC
  entries because the same sprite banks are repeated across many levels.
- Most sprite payloads also differ by a tiny regional CLUT/VRAM value (`0x815d` English,
  `0x815f` French, `0x815b` German), so byte-for-byte sprite diffs are noisy. This does **not**
  explain the 23 id changes: thousands of sprite payloads get the CLUT tweak while their ids stay
  fixed. The id signal is specifically the 23 top-level TOC-key replacements below.
- SLES-01091 (French) and SLES-01092 (German) replace the same English sprite banks with different
  localized ids. Examples:

```text
English     French      German      Role (visual, from extracted English sprites)
0x524ec094  0x13ab9854  0x33aec615  common primary character bank
0x542a8850  0x4a7f0454  0x4a2ae046  monkey/enemy character bank
0x512c8430  0x5e064232  0x5e2cb03b  monkey/enemy character bank
0x620ec210  0x90a2a230  0x920d82a0  repeated stage object / creature bank
0x4aee0118  0xc924b098  0x892e0c1a  MEGA boss bank
0x492c8430  0x46064232  0x462cb03b  WIZZ boss bank
```

The breakthrough: every English→French XOR delta is a rotation of **one** 32-bit mask, and every
English→German delta is a rotation of **one** 32-bit mask:

```text
EN ^ FR ∈ rotations(0x01079563)   # popcount 12
EN ^ DE ∈ rotations(0x00340b0f)   # popcount 10, normalized form
```

Examples:

```text
0x512c8430 ^ 0x5e064232 = 0x0f2ac602 = rotl(0x01079563, 9)
0x524ec094 ^ 0x13ab9854 = 0x41e558c0 = rotl(0x01079563, 6)
0x620ec210 ^ 0x90a2a230 = 0xf2ac6020 = rotl(0x01079563, 13)

0x512c8430 ^ 0x5e2cb03b = 0x0f00340b = rotl(0x00340b0f, 24)
0x524ec094 ^ 0x33aec615 = 0x61e00681 = rotl(0x00340b0f, 21)
0x620ec210 ^ 0x920d82a0 = 0xf00340b0 = rotl(0x00340b0f, 28)
```

For the same English asset, the German rotation is always the French rotation + 15 (with the
normalized masks above). Aligning both substitutions to the same suffix coordinate gives:

```text
FR localized-suffix delta = 0x01079563
DE localized-suffix delta = rotl(0x00340b0f, 15) = 0x0587801a
```

This is the missing mathematical fingerprint. A fixed suffix replacement in a cumulative bit-toggle
hash produces exactly this pattern: a constant suffix-delta mask rotated by the rolling checksum of
the preceding filename. A content hash, CRC, FNV, integer id, or random remap would not make 23
independent old→new pairs collapse into one rotation class.

**Structural model now confirmed:**

```c
u32 toolx_asset_hash(const char *name) {
    u32 h = SEED_MASK_OR_0;
    u32 pos = SEED_POS_OR_0;
    for each normalized name character c:
        pos = (pos + step[c]) & 31;
        h ^= 1u << pos;
    return output_permutation(h);  // likely identity or a fixed bit/byte permutation
}
```

The French/German BLBs show the affected names differed by a **final localized suffix** (not a
prefix): something equivalent to `...<EnglishTag>` → `...<FrenchTag>` / `...<GermanTag>`. If the tag
were a prefix, the rest of the filename would also be re-rotated and the deltas would not be one
constant rotation class.

What remained not pinned at this stage:

- exact `step[c]` table / character normalization (it is **not** confirmed Neverhood `calcHash`);
- exact localized suffix strings (common candidates like `ENGLISH/FRENCH/GERMAN`, `EN/FR/DE`,
  serial tags, and both runtime-`calcHash` / ToolX-punctuation variants do not match the two delta
  masks);
- original asset names.

**Updated conclusion:** the hash mechanism is no longer a black box. It is a ToolX build-time,
cumulative **rotating bit-toggle name hash**. The remaining blocker for true name recovery is not
the family, but the exact character table / suffix tags / real filename corpus. One confirmed
`(asset name → id)` pair from ToolX or source would likely be enough to solve the final parameters;
without that, role labels remain the practical path.

## Visual anchor workflow (2026-06-15)

To turn visual knowledge into hash-cracking anchors, generate focused sprite contact sheets:

```bash
python3 tools/scripts/build_asset_contact_sheets.py --out docs/analysis/asset-identification
```

This produces a small, reviewable chunk rather than every asset:

- `docs/analysis/asset-identification/sprites_regional_01.png` — the 23 English sprite IDs that
  were replaced in French/German.
- `docs/analysis/asset-identification/sprites_focused_hash_neighborhood_*.png` — the same localized
  suspects plus nearby numeric-hash and low-Hamming-distance neighbors.
- `docs/analysis/asset-identification/sprite_identification_template.csv` — fill this with
  `human_role`, `possible_original_name`, `confidence`, and notes.

Hash proximity caveat: numeric sort order is only a weak clue for this sparse bit-toggle family.
The focused sheets include numeric neighbors because they are quick to inspect, but low Hamming
distance and shared level/segment/animation structure are better first-pass similarity signals.
Use visual labels as role anchors first; only treat a `possible_original_name` as a hash-solving
anchor if it is exact enough to test against all regional deltas and known IDs.

## Round 7 (2026-06-15): `YES`/`NO` visual anchors pin a candidate exact formula

User visual identification from the focused/regional sheets found two unusually strong anchors:

```text
0x29c0e211 = text "No"
0x2ad0f011 = text "Yes"
```

These are stronger than role labels such as "cursor" or "monkey" because the likely original text
tokens are exact. They match the canonical Neverhood/ToolX cumulative bit-toggle `calcHash` if
Skullmonkeys applies a fixed output rotation and XOR mask:

```text
calcHash("NO")  = 0x20004000
calcHash("YES") = 0x42020000

observed: 0x29c0e211 ^ 0x2ad0f011 = 0x03101200
expected: rotl(calcHash("NO") ^ calcHash("YES"), 27) = 0x03101200

seed from NO:  0x29c0e211 ^ rotl(0x20004000, 27) = 0x28c0e011
seed from YES: 0x2ad0f011 ^ rotl(0x42020000, 27) = 0x28c0e011
```

Current best candidate formula:

```c
u32 skullmonkeys_asset_hash(const char *name) {
  return 0x28c0e011 ^ rotl(neverhood_calcHash(name), 27);
}
```

Repro:

```bash
python3 tools/scripts/asset_hash_probe.py --seeded
```

The `--seeded` probe reproduces both `NO` and `YES` exactly. It also checks obvious visual-role
guesses (`CURSOR`, `MENU_CURSOR`, `MONKEY`, `SCREAMER_MONKEY`, `SHRINEY_GUARD`, etc.); those do
**not** hit, meaning the user-provided role labels are useful but are not exact ToolX filenames.

Under this candidate output rotation, the Round 6 regional suffix masks map back into pre-output
`calcHash` coordinates as:

```text
FR suffix delta: 0x20f2ac60
DE suffix delta: 0xb0f00340
```

The localized suffix strings are still unknown, but they can now be tested against a concrete hash
candidate rather than a whole family of variants.

## Round 8 (2026-06-15): MENU text anchors confirm the formula

Additional user visual identification from `MENU` primary sprites gave four more exact text anchors.
Important path note: `MENU` is the game level/section string from the BLB table; `primary` is the
extraction bucket name, not an original ToolX directory/name.

```text
0x0ad0f813 = text "Paused"   (visual read from the common all-level text bank)
0x68c0f413 = text "Quit"
0x69c04050 = text "Continue"
0x69c8f473 = text "Quit Game"
```

Together with `YES`/`NO`, all six exact text labels reproduce the same fixed output rotation and
XOR seed:

```text
Name       calcHash(name)  Asset id    Implied seed
NO         0x20004000      0x29c0e211  0x28c0e011
YES        0x42020000      0x2ad0f011  0x28c0e011
PAUSED     0x42030044      0x0ad0f813  0x28c0e011
QUIT       0x00028048      0x68c0f413  0x28c0e011
CONTINUE   0x20140828      0x69c04050  0x28c0e011
QUIT GAME  0x21028c48      0x69c8f473  0x28c0e011
```

`calcHash` ignores non-alphanumeric characters, so `QUIT GAME`, `QUIT_GAME`, and `QUITGAME` are
equivalent for hashing. This moves the formula from "candidate" to confirmed for alphanumeric
asset/text names:

```c
u32 skullmonkeys_asset_hash(const char *name) {
  return 0x28c0e011 ^ rotl(neverhood_calcHash(name), 27);
}
```

Expanded repro:

```bash
python3 tools/scripts/asset_hash_probe.py --seeded
```

The same user pass also identified `0x00e2f188` as a number-glyph sprite: frames 0-9 are the
digits `0` through `9`. Obvious exact-name guesses for that bank (`NUMBERS`, `NUMBER`, `NUM`,
`DIGITS`, `DIGIT`, and broader number/font variants) do **not** hash to `0x00e2f188`, so that
bank's original ToolX name is still unknown. This is expected: visual role labels are not always
source names, while literal menu text labels often are.

Current status: the hash code is cracked. Remaining work is corpus/name recovery: finding the real
ToolX names for non-literal sprites, sounds, animations, and shared banks.

## Practical naming

Since true names are unrecoverable, label these IDs by **role/behavior**, which is already
underway in the plate comments and reference tables:

- Sounds: `0x182D840C` = 1-up "jingle" (shared: checkpoint save, bonus life); `0x06E0A824` =
  "splash"; see `docs/reference/sound-ids-complete.md`.
- Sprites/particles: see `docs/reference/sprite-ids-complete.md`,
  `docs/reference/entity-sprite-id-mapping.md`.
- Discriminator tokens: name by the branch they select (e.g. `GLIDER_TOKEN_ENABLE = 0x10D86282`,
  `GLIDER_TOKEN_DISABLE = 0xB0C10420`).

## Cleanup note

The "4-letter packed ASCII" phrasing should be corrected wherever it appears in Ghidra plate
comments — it has propagated to several handlers (`GliderEventHandler`, multi-segment contact
pipeline). Replace with "opaque 32-bit asset-hash / discriminator token (not ASCII — see
docs/reference/asset-hash-ids.md)".

## Round 14 (2026-06-16): exhaustive cracking attempts and dead ends

Continued the cracking campaign with multiple attack vectors. **No new names confirmed**, but
several dead ends documented to help future sessions avoid repeating wasted work.

### Attack vectors tried (all yielding 0 confirmed names)

1. **Language suffix MITM (FR/DE delta orbits)** — extended round 6 work:
   - FR delta `0x01079563` (popcount 12): 0 alpha-only pairs at length ≤5, 14,788 pairs at
     length 6 but no plausible language tag pairs (no `USA/FRA`, no `ENG/FRA`, no `EN/FR`).
   - DE delta `0x0587801a` (popcount 10): 4,032 pairs at length ≤5, all garbage.
   - Direct constraint `calcHash(S_FR) XOR calcHash(S_DE) == 0x04801579`: also 0 plausible.
   - **Conclusion**: localized suffix is either >6 chars, uses non-alphanumeric chars, or
     has unusual structure; cannot reverse from the observed delta orbit alone.

2. **Neverhood ScummVM engine vocabulary** — derived from sister-game source:
   - Tested verbatim `asRecFont`, `sqDefault`, `meNumRows`, `meFirstChar`, `meCharWidth`,
     `meCharHeight`, `meTracking` against 658 unknowns: 0 hits.
   - Class prefixes (`As*`, `Ss*`, `Km*`, `Sc*`, `Mo*`) crossed with Skullmonkeys vocab: 0 hits.
   - Scene/Module numeric patterns (`Scene1101`, `Module2700`, etc.): 0 hits.
   - **Conclusion**: Skullmonkeys uses different internal naming than Neverhood despite
     sharing calcHash.

3. **Role-based attacks on visual targets**:
   - 9237 role-specific candidates for 8 role-annotated IDs: 0 hits.
   - 36,010 prefix+role combinations across all 8 targets: 0 hits.
   - 2-token MITM with role vocab × game vocab: 0 hits per target.
   - 3-token MITM against role-annotated targets: 0 hits per target.
   - **Conclusion**: visual role labels (e.g. "Shriney Guard slamming") are NOT the original
     ToolX file names. The build pipeline used different vocabulary.

4. **Function-context MITM with full English wordlist** (148K words):
   - Per-function attack using function-name tokens × dictionary: 9 hits where token-A
     aligns with function context but token-B is dictionary noise (e.g. `RIGHT_BARA`,
     `DOWN_MOUNTLET`, `MENU_ENSEAT`).
   - **Conclusion**: token-A side has signal, but second token vocabulary is incomplete.

5. **Compound 3-token attack** (`compound_hash_attack.py --max-parts 3`): yielded 11 ids
   hit, of which only 5 are non-anchor candidates with structural plausibility:
   - `0x085860d4` GEMCOMMON (MEGA, sprite|anim)
   - `0x18248010` SPIKESSPITTINGD (KLOG, sprite|anim)
   - `0x28a0c119`/`0x30a0c119`/`0x38a0c119` various ROYAL* / IDOL* (MENU, sprite|anim)
   - These are STRUCTURAL matches (level + role + index) but cannot be confirmed without
     ground truth.

6. **kcrack combine + extend** with focused wordlist:
   - Depth 2: only 5 anchors hit.
   - Depth 3: 32 IDs with hits, mostly noise but several level-aware candidates
     (`SHARDS_FX_02`, `RUNN_MUSIC_P2`, `WAYPOINT_PHRO_20`, `COINS_EVIL_25`).

### Practical reality

calcHash collapses 26 letters + 10 digits onto 32 bit positions via running XOR. Each
length-N alphanumeric string has expected ~N bits set in its hash, with collisions abundant:

- Length-7 alpha brute (8 billion strings): ~1M unique hashes out of 2^32.
- Each unknown ID has thousands of valid string preimages.
- 6 confirmed names took human visual inspection of rendered TEXT in sprite atlases.

**Without ground truth (visual inspection of sprite content, leaked source, original asset
list), distinguishing real names from collisions is mathematically impossible.** The 6 anchors
worked because they're literally rendered ASCII text inside sprite frames.

### Tooling additions this round

- `tools/lang_pair_orbit` (compiled, fixed): correct length-L pair search against a delta
  orbit (no popcount filter bug). Replaces buggy `tools/lang_suffix_crack`.
- `tools/scripts/role_target_focused.py`: 2/3-token MITM against role-annotated targets
  using game vocab. Returns 0 hits.
- `tools/scripts/lang_orbit_direct.py`: direct calcHash bucket search for orbit hits.
- `tools/scripts/lang_pair_efficient.py`: pivoted hash-bucket pair search.
- `tools/scripts/level_role_combo.py`, `level_names_brute.py`, `engine_strings_test.py`:
  various focused vocabulary attacks.
- `memories/session/round14_summary.md`: detailed session notes.

### Recommended next moves

- **Crowd-source via klay.iced.cool**: humans can name visual sprites with knowledge no
  algorithm has. The site is already running; manifest covers role-annotated sprites.
- **Visual identification expansion**: identify more rendered-text sprites (any text glyphs
  or readable labels in sprite atlases would be exact anchors).
- **Source code archaeology**: the original ToolX build pipeline lived at The Neverhood Inc.
  Any leaked source, tooling, or asset list from DreamWorks Interactive / Universal Studios
  archives would be definitive.
- **Family-extension from sibling structures**: when one name in a family is found, the
  others differ by a short affix; `kcrack extend` solves this in milliseconds.

## Round 15 (2026-06-16): TWO NAMESPACES — most BLB IDs use raw calcHash

### Decisive finding

The 658 master-CSV asset IDs span **TWO different hash namespaces**:

1. **Wrap namespace** (UI / menu strings only):
   `id = 0x28C0E011 ^ rotl(calcHash(name), 27)`
   - Used by: NO, YES, PAUSED, QUIT, CONTINUE, QUITGAME (Round 7-8 anchors).
   - Lives in the menu string-id table at RAM `0x8009b160`.

2. **Raw namespace** (BLB sprite/anim/audio assets — the vast majority):
   `id = calcHash(name)` — direct, no XOR/rotl wrap.
   - Lives in the asset-id table at RAM `0x8009c100..0x8009c270` (and elsewhere).
   - **60 of 63 entries** in this single table are present in the master CSV.

For Rounds 7-14 we brute-forced all 658 IDs assuming the wrap formula. **That was wrong** for
~99% of them. Every brute-force pass needs to be re-run with raw `calcHash`.

### How it was discovered

Mining 36 ScummVM Neverhood `*.cpp` files (~664 KB of source) for all 32-bit hex literals
yielded 1,929 unique values. Cross-referencing those raw values directly against the
Skullmonkeys master CSV produced **3 hits in `klaymen.cpp`**:

| Skullmonkeys ID | ScummVM call site | Asset role |
|---|---|---|
| `0x5900C41E` | `Klaymen::stIdleBlink` → `startAnimation(0x5900C41E, 0, -1)` | sprite\|anim |
| `0x9D406340` | `Klaymen::hmIdleHeadOff` → `playSound(0, 0x9D406340)` | audio |
| `0x5860C640` | `Klaymen::hmLandOnFeet`/`hmJumpToGrabRelease` → `playSound(0, 0x5860C640)` | audio |

These are **byte-identical raw `calcHash` outputs** — proving Skullmonkeys reused the same
asset-name strings as Neverhood for the player character (Klaymen / Klaymen-derived monkey).

The presence of `0x5900C41E` was independently confirmed in the Skullmonkeys binary at
RAM `0x8009c208` (file offset `0x8c9f0`), in a 60-entry table where every other entry is
also a master-CSV asset ID.

### Why the wrap anchors still hold

The 6 anchors in the wrap namespace are demonstrably real because (a) the formula matches
all 6 simultaneously with one shared seed `0x28C0E011`, and (b) they sit in their own
dedicated 6-slot table in the menu code path. They are simply a *separate namespace* used
by the menu rendering layer, not the BLB resource manager. The two systems were both
inherited from Neverhood — Neverhood's resource manager uses raw `calcHash`, while
Skullmonkeys layers a second hash on top for menu-internal indexing.

### Confirmed Klaymen-derived asset names (cross-game ground truth)

These three IDs are the first in 14 rounds to have **ground-truth provenance** — they
correspond to specific Klaymen animations/sounds documented in the open-source ScummVM
Neverhood engine:

| ID | Role | Klaymen function | Skullmonkeys levels |
|---|---|---|---|
| `0x5900C41E` | sprite\|anim | idle blink (startAnimation) | 21 levels (every gameplay level) |
| `0x9D406340` | audio | head-off idle sound | 12 levels |
| `0x5860C640` | audio | jump-land / grab-release sound | 21 levels |

The "21 levels" coverage maps exactly to every level that contains the player character —
strong corroboration that these are core player assets, just as in Neverhood.

### Tooling updated

- **`tools/kcrack`** now takes `--raw` to use the BLB namespace (raw `calcHash`) for
  `hash`, `match`, `combine`, and `extend` modes. Without `--raw`, the wrap formula is
  used (menu strings only).
- **`tools/scripts/neverhood_cross_reference.py`**: extracts every 32-bit hex literal from
  ScummVM Neverhood source, cross-checks against the master CSV (raw + wrap), emits
  `docs/analysis/asset-identification/neverhood_direct_hits.csv`.
- **`tools/scripts/role_aware_filter.py`**: filters raw-mode combine output by inferred
  asset role (audio / sprite / particle / background / tile / font / palette / music)
  derived from the calling function name in `asset_usage_by_function.csv`.

### What changes next

- Every previous brute-force pass must be re-run with `--raw`.
- The `floor(id) = popcount(id ^ 0x28C0E011)` rule is **wrong for raw-namespace IDs**;
  the correct lower bound is `popcount(id)`. Master-CSV `floor` column is now misleading
  for ~99% of entries.
- Existing wordlists are usable, but ScummVM Neverhood asset names + Skullmonkeys-specific
  level codes / character names are the highest-value seeds.
- ScummVM Neverhood source (in `/tmp/scummvm_neverhood/`) is a shared dictionary — any
  raw hex literal there is a candidate hash that may also appear in Skullmonkeys.

## Round 16 (2026-06-16): Family-targeted brute on FX_X_Y patterns

### Goal

Apply the two-namespace breakthrough to systematically extend the audio FX family
beyond the 11 names cracked in Round 15.

### Approach

1. **Audio-only filter**: restrict targets to `type=audio` uncracked IDs (211 entries).
2. **`FX_<ACTOR>_<VERB>[_<MOD>]` template**: every existing verified audio name follows this
   exact shape, so we brute only this template — ignoring sprite/particle prefixes.
3. **High-coverage actor + verb dictionaries**: ~80 actors (Klay, Skull, Finn, Phart, Boss,
   Bird, Rat, Gum, Pig, Bug, Glid, Robot, Alien, …) × ~250 verbs (movement, vocal sounds,
   damage, item interactions, mechanical/environmental) × ~50 modifiers (1-9, 01-20,
   A-J, _LOOP, _LEFT, _RIGHT, _BIG, _SM, _LO, _HI, _UP, _DN, …).
4. **Single-candidate filter**: only commit hits where exactly one name in the brute hits
   the target ID, AND the level coverage matches the actor/verb context.

### New verified cracks (12 audio names)

#### From `tools/scripts/aggressive_fx_brute.py`

| ID | Name | Levels | Reasoning |
|---|---|---|---|
| `0x7c108242` | `FX_SKULL_FLY_01` | EVIL;FOOD;MOSS;SOAR | flying skull bot in 4 levels incl. SOAR (autoscroll fly) |
| `0x7c108244` | `FX_SKULL_FLY_02` | CLOU;CRYS;SOAR | sister to FLY_01 |
| `0xc8830661` | `FX_BIRD_FLY_01` | BRG1;SOAR | bird in BRG1 + SOAR (sky levels) |
| `0xd914004f` | `FX_BIRD_SQUISH_01` | BRG1;PHRO;SOAR | bird squish in flying-enemy levels |

#### From `tools/scripts/audio_fx_targeted.py`

| ID | Name | Levels | Reasoning |
|---|---|---|---|
| `0x612010c9` | `FX_BOSS_HEAD_HIT` | HEAD only | HEAD level boss fight |
| `0x682080cd` | `FX_BOSS_HEAD_TURN` | HEAD only | sister |
| `0xa06088c9` | `FX_BOSS_HEAD_WALK` | HEAD only | sister |
| `0x603588e8` | `FX_BOSS_HEAD_IDLE_01` | HEAD only | sister |
| `0x71030240` | `FX_RAT_DASH_END` | BRG1 only | BRG1 has rat enemy |
| `0x1000c042` | `FX_SKULL_FOOTSTEP_LEFT` | 9 skullbot-enemy levels | left-foot footstep |
| `0x991003c2` | `FX_SKULL_FOOTSTEP_RIGHT` | 9 skullbot-enemy levels | right-foot footstep (pair) |
| `0xc00200c9` | `FX_GUM_PIERCE_DN` | MEGA only | MEGA has gum enemy |

### Why these are credible

- **Single brute candidate**: with ~31M unique strings tested, finding exactly one match for
  an ID confines the name to a tiny pre-image space.
- **Level coverage matches role**:
  - HEAD-only audio with `FX_BOSS_HEAD_*` prefix is internally consistent (one boss, one level).
  - Skullbot levels (PHRO/SCIE/MOSS/SNOW/CRYS/etc.) for `FX_SKULL_FOOTSTEP_*` matches the
    enemy's appearance set.
  - `FX_BIRD_FLY_01` on BRG1+SOAR matches the only two levels with flying bird enemies.
- **Pair/series consistency**: `FOOTSTEP_LEFT` and `FOOTSTEP_RIGHT` hash to two distinct IDs
  with the *same* 9-level coverage — exactly the pattern of a stereo-alternating walk SFX.
- **All 4 BOSS_HEAD verbs** (HIT, TURN, WALK, IDLE_01) live in the same single-level cohort.

### Running tally

After Round 16:

| Status | Count |
|---|---|
| `verified` | 29 (6 menu anchors + 23 raw-cracked audio) |
| `scummvm_anchor` | 2 (Klaymen anchors with role only) |
| `uncracked` | 627 |
| **Total** | **658** |

### Tooling

- `tools/scripts/aggressive_fx_brute.py` — broad FX_*+SFX_*+SND_* prefix sweep across all
  unknowns, ~31M unique strings.
- `tools/scripts/audio_fx_targeted.py` — audio-only filter (211 targets), `FX_*` only,
  ~8M unique strings.
- `tools/scripts/sister_hunt.py`, `tools/scripts/family_brute.py` — sister-asset probes
  per known family root.
- `tools/scripts/head_only_brute.py` — exhaustive boss-head-verb sweep on the 8
  remaining HEAD-only audio IDs (no hits — names use less-obvious verbs or longer forms).

## Round 17 (2026-06-16): family STRUCTURE cracked (names still blocked)

New approach: stop chasing literal strings, recover family *structure* + *role* instead. Full
write-up in [`docs/analysis/asset-identification/family-structure-and-categories.md`](../analysis/asset-identification/family-structure-and-categories.md).

- **Two namespaces re-confirmed:** RAW `id=calcHash(name)` (audio + gameplay sprites), WRAP
  `id=0x28C0E011^rotl(calcHash(name),27)` (localized menu text only).
- **Family structure is recoverable by per-bit majority vote.** A family (same object, members
  differ by one short token) has `id ^ stemhash = rotl(h(token), K)` → tiny residuals. Proven on
  the **FINN player directional family** (16 ids, stem hash `0x10b95810`, K=2, the 9 cardinal dirs
  = digits 1–9 clockwise from up) and an **enemy homing-projectile** trio (`0x4108xxf9`, stem
  `0x410808f9`). Sprites use `<base><sequential-token>` for directional/frame variants.
- **Aliases:** distinct ids share byte-identical art under unrelated names (the engine reuses art
  under multiple hashed names); they have no shared stem and can't be cracked jointly.
- **Categorization:** `categorize_families.py` joins families → referencing functions
  (`asset_usage_raw.csv`) → role. 68 families (47 sequence-style); code refs label Boss (Klogg,
  Glenn-Yntis), Enemy (Finn), Projectile (homing, clayball-debris), Player, Effect, Menu. 54 stay
  uncategorized (`refd=0`: loaded via data tables, not direct calls) — need visual ID.
- **Literal names remain unrecoverable** (preimage = word-salad; beta binary has no name table).
  Tools: `family_structure.py`, `categorize_families.py`.

## Round 18 (2026-06-17): sprite naming structure cracked — `STEM + <ACTION>`

Breakthrough; full write-up in
[`docs/analysis/asset-identification/family-structure-and-categories.md`](../analysis/asset-identification/family-structure-and-categories.md) §7.

- Gameplay **sprite animation families are `STEM + <ACTION>`**, where the action suffixes are the
  *same words as the FX sounds* (`HIT/TURN/WALK/IDLE/DIE/ATTACK/FALL/DIE_FALL/DUCK_DOWN/RUN_FAST`…).
- Found by a transform sweep (sound family ↔ sprite family share action-suffix spacing), **validated
  by code identity + level** (boss head → HEAD level + `JoeHeadJoe*`; player → `PlayerState_*`).
  A bare-item pickup coincidence failed this validation (mapped FARTHEAD→PhoenixHand sprite) — code
  identity is the discriminator.
- With known suffixes, the family stem hash solves exactly and **predicts the rest of the family**:
  boss head `stem=0x0a3809b2,sh=11` (7 sprites); player `stem=0x18288010,sh=21` (4+).
- **Recovered:** the action half of many sprite names. **Still opaque:** the entity STEM (≠ the
  sound's entity word; ~6–11 chars, no clean reversal). So sprite *sets* are now groupable +
  action-labeled even without full literal names. Tool: `tools/scripts/fx_sprite_families.py`.

## Round 19 (2026-06-17): pickup sprite naming convention cracked (code co-occurrence)

Full write-up in [`family-structure-and-categories.md`](../analysis/asset-identification/family-structure-and-categories.md) §8.

- **Method:** trace functions that play a verified `FX_PICKUP_*` sound AND set a sprite → behavioral
  (item ↔ sprite-id) pairing, independent of guessed function names. `tools/scripts/trace_sound_sprite.py`.
- **Convention:** pickup sprite = `calcHash(PREFIX + ITEM)`, `calcHash(PREFIX)=0x88200080, sh27`.
  5 exact confirmations: Phart-Head `0x8c510186`=`PREFIX+FARTHEAD`, Grow `0x8c30008c`=`+GROW`,
  1-up `0xa9240484`=`+ONE_UP`, Universe-Enema `0x6a351094`=`+UNIVERSE_ENEMA_1`, Super-Willie
  `0x902c0002`=`+WILLIE`.
- **Remaining unknown:** the shared PREFIX string (popcount 4, ≥4 chars, opaque). One word completes
  all pickup names.

## Round 21 (2026-06-17): the "WRAP namespace" is just calcHash with a fixed PREFIX — one hash, not two

A key realization (credit: user) collapses the two-namespace model. The concat identity for `calcHash`
is `calcHash(A+B).h = h_A ^ rotl(calcHash(B).h, sh_A)`. The WRAP formula
`id = 0x28C0E011 ^ rotl(calcHash(name), 27)` is **identical in form** with `h_A = 0x28C0E011`,
`sh_A = 27`. So **`27` is not a magic rotation constant — it is the end-`sh` (leftover shiftValue) of a
hashed PREFIX, and `0x28C0E011` is that prefix's accumulated `h`.**

- **Confirmed**: continuing `calcHash` from state `(h=0x28C0E011, sh=27)` over each menu word reproduces
  all six menu IDs exactly (`NO`→`0x29c0e211`, `YES`→`0x2ad0f011`, `PAUSED`,`QUIT`,`CONTINUE`,`QUITGAME`).
  So the menu sprites are literally named `‹MENU_PREFIX›NO`, `‹MENU_PREFIX›YES`, … — one `calcHash`, no
  second transform. The "RAW vs WRAP" split is really "empty prefix vs a fixed menu-section prefix."
- **`0x28C0E011` appears nowhere in the decompiled C** (the game stores only the final menu-ID table);
  there is no hasher in the binary. So `(0x28C0E011, 27)` is a **build-time** artifact — ToolX's hash
  state after hashing a real prefix string, not a runtime code seed. It is a genuine (unrecovered) ToolX
  name prefix.
- **Both known section prefixes end at `sh=27`**: menu `(0x28C0E011, 27)` and the pickup-item prefix
  `(0x88200080, 27)` (`id = calcHash(ITEM_PREFIX + ITEM)`, verified on FARTHEAD/GROW/ONE_UP/…). Two
  independently-derived prefixes sharing an end-shift hints at a **common parent path** in the asset
  tree (or a 1/32 coincidence). Neither prefix string inverts to a word even at minimum length
  (pickup→`GXVF`/`UJHT`; menu→9-char garbage), so the strings stay opaque.
- **Why this matters:** a section prefix is a *shared* bottleneck — cracking one prefix string unlocks
  **every** asset in that section at once (all menu text / all pickups), since the suffixes are already
  known. A much smaller, higher-leverage target than any individual long name. This is the most
  promising remaining avenue and reframes the namespace model for future work.

## Round 20 (2026-06-17): brute / SMT feasibility proof — name recovery is information-theoretically blocked

Full write-up: [`docs/analysis/asset-identification/name-cracking-feasibility.md`](../analysis/asset-identification/name-cracking-feasibility.md).

- **Low popcount ≠ short name.** `popcount(id) = name_len − 2·cancellations`; cracked audio names
  are 14–21 chars at popcount 5–9 (e.g. `FX_SKULL_FOOTSTEP_LEFT` = 19 chars, pc 5). So exhaustive
  short-string brute (`tools/invert_short`, ≤7 chars) can never contain the real (long) names.
- **SMT (z3) tested and ruled out.** A validated bit-vector model of `calcHash` inverts known names,
  but "contains a known word" is **non-discriminating** — SAT for `CHAIN`, `ZQXJV`, and `WUMBO`
  alike on the same target (lossy hash pads any substring to any target).
- **Full-vocabulary MITM is a collision salad:** ~36–68 distinct *fully-meaningful* game-word
  compositions hash to each single sprite target — no algorithmic way to pick the real one.
- **Conclusion:** a 32-bit lossy hash leaves ~50 meaningful preimages per ID; the distinguishing
  information was destroyed at hash time. No brute/BDD/SMT recovers it. Only rendered on-screen
  **text**, **cross-game** (Neverhood) hashes, or an external **(name→id)** pair beat the lossiness.
- **Useful byproduct:** `name_len ≡ popcount(id) (mod 2)`, `len ≥ popcount` — pins each name's
  length parity.

## Round 22 (2026-07-02): three-store reconciliation — gist ledger merged, CSV is authoritative again

The initiative had drifted into three diverging stores: `cracked_names.csv` (64 named),
`include/Game/asset_ids.h` (191 defines), and the untracked gist audit
(`docs/gist/asset-system/audited_ledger.json`, 151 graded ids). This round re-validated
**every** name against the hash math (`docs/gist/asset-system/decoder.py`) and merged:

- **Every merged name is hash-exact** in its namespace (`id = SEED ^ rotl(calcHash(name), 27)`,
  RAW/TEXT/PICKUP/BOSS). Role labels (`SPR_SHRINEY_GUARD_*`, `SPR_MENU_*`, `SPR_PLATFORM_*`,
  `ANIM_*`…) were **not** written into the CSV `name` column — they are not cracked names.
- **Ledger boss names corrected**: 10 of the gist's 21 BOSS-namespace decodes failed as
  written (shorthand dropped frame digits). All resolve exactly with suffixes:
  `WIZARD_{IDLE,ATTACK,HIT,DIE,FALL}_01` (+`FALL_02`), `KLOGG_IDLE_1`, `YNT_HIT_1/2`,
  `YNT_IDLE_1`, and the Shriney pair `MEGA_IDLE_1`=`0x4c106054` / `MEGA_IDLE_2`=`0x40106054`.
- **`0x40400270` adjudicated**: CSV said `FX_FINN_DIE_4` (brute guess), footstep remap-table
  row coherence says `FX_KLAY_FOOTSTEP_LEFT_WOOD` — the table wins; FINN_DIE_4 recorded as
  the collision false-positive (see `footstep-remap-table.md`).
- **CSV now: 161 verified + 5 candidate + 2 scummvm anchors = 168 named of 658** (was 64);
  490 uncracked (350 sprites, 96 audio, 16 type500/700, 3 anim, rest misc).
- `asset_ids.h` gained the decoded boss rosters (`SPR_WIZARD_*`, `SPR_KLOGG_*`, `SPR_YNT_*`),
  `SPR_PREFIX_STATUSNUMBERS`, `FX_BUTTON_PAUSE`, `FX_AMBIENT_DRAIN` (candidate), and per-define
  comments mapping Shriney FSM role labels to their decoded `MEGA_*` literal names. The six
  matching raw literals in `src/bosses.c` now use the constants (`tools/check_asset_ids.py`
  clean; `bosses.o` byte-identical before/after).

**Where names live** (asset ids are u32 immediates, *not* addresses — they cannot go in
`symbol_addrs.txt`): canonical machine-readable store = `cracked_names.csv`; canonical
code-facing store = `include/Game/asset_ids.h` (linted by `make`'s `check_asset_ids.py`).

## Round 23 (2026-07-02): code-usage trace + suffix-gap prediction — 9 new names, 2 demotions

Full write-up: [`name-usage-trace.md`](../analysis/asset-identification/name-usage-trace.md).
Every cracked name was traced to its call sites (72/177 have direct code refs). Highlights:
`FX_KLAY_DIE_EXPLODE` fires in the death/debris handlers, `SPR_KLOGG_SHOOT` in
`KloggSpawnProjectilesCallback`, `FX_BUTTON_PAUSE`/`_UNPAUSE` in the matching pause functions,
each `FX_PICKUP_*` in its `Collectible*TickCallback`. Where names and function names clash, the
BOSS-namespace ids (hash-exact + single-level) indict the **function** names — a batch of
Ghidra renames is proposed in the write-up (Monkey Mage FSM mislabeled as Klogg/Collectible,
Glenn Yntis FSM mislabeled as Hazard/Collectible). Two **asset** names demoted to candidate as
likely collisions (`FX_PLAYER_SWIM_PRE` — sprite-container id used as clayball debris;
`FX_OBJECT_ELEVATOR` — player-swim/HUD usage). Suffix-gap prediction over the 658-id universe
(per-guess FP ≈ 1.5e-7) added the `FX_BOSS_YNT_*` audio family (5), the cross-corroborated
SHRINK pickup sprite+sound pair, `<PICKUP_PREFIX>UNIVERSE_ENEMA_2`, and candidate
`FX_YNT_FLY_01`. Bonus in-src corroboration: `GlennYntisState_Idle` (really Glenn Yntis)
pairs sprite `YNT_IDLE_1` with sound `FX_BOSS_YNT_IDLE_01` in one function. All touched objects
(`bosses.o`, `pickups.o`) verified byte-identical. **Tally: 177/658 named**
(167 verified + 8 candidate + 2 ScummVM).

## Round 23 (2026-07-02): code-usage trace + suffix-gap prediction — 9 new names, 2 demotions

Full write-up: [`name-usage-trace.md`](../analysis/asset-identification/name-usage-trace.md).
Every cracked name was traced to its call sites (72/177 have direct code refs). Highlights:
`FX_KLAY_DIE_EXPLODE` fires in the death/debris handlers, `SPR_KLOGG_SHOOT` in
`KloggSpawnProjectilesCallback`, `FX_BUTTON_PAUSE`/`_UNPAUSE` in the matching pause functions,
each `FX_PICKUP_*` in its `Collectible*TickCallback`. Where names and function names clash, the
BOSS-namespace ids (hash-exact + single-level) indict the **function** names — a batch of
Ghidra renames is proposed in the write-up (Monkey Mage FSM mislabeled as Klogg/Collectible,
Glenn Yntis FSM mislabeled as Hazard/Collectible). Two **asset** names demoted to candidate as
likely collisions (`FX_PLAYER_SWIM_PRE` — sprite-container id used as clayball debris;
`FX_OBJECT_ELEVATOR` — player-swim/HUD usage). Suffix-gap prediction over the 658-id universe
(per-guess FP ≈ 1.5e-7) added the `FX_BOSS_YNT_*` audio family (5), the cross-corroborated
SHRINK pickup sprite+sound pair, `<PICKUP_PREFIX>UNIVERSE_ENEMA_2`, and candidate
`FX_YNT_FLY_01`. **Tally: 177/658 named** (167 verified + 8 candidate + 2 ScummVM).

## Round 24 (2026-12-14): image-driven vocabularies — 112 new names, 2 promotions

Sprite names are plain `calcHash` of the full `SQ_...` name, so they can be searched directly.
Each family was queried with prefixes that fit its levels and words describing what its frames
show. Hits were kept only if the name also fits the image (sprites) or the level set (audio).

- **Evidence grades.** `verified` = hash-exact and fits the image or level role, usually as part
  of a family. `candidate` = hash-exact with weaker role evidence. Neither proves the original
  spelling: the hash is lossy, and digits 0-9 collide with letters F-O.
- **Search noise.** Curated queries had an expected 0.001-0.15 chance hits each. The broad sweeps
  had about 1-3.4 each, so their hits were filtered by role. The output also contained many
  nonsense names, which were discarded.
- **No image available.** These sprites have no extracted PNG and rest on level and family only:
  `SQ_KLAY_DRIVEY_{RUN_START,RUN_NORMAL,JUMP_NORMAL}`, `SQ_BOSS_WIZARD_SCEPTRE_2`,
  `SQ_BOSS_JOEHEAD_{EYE_ROLL,EYEBALLS,EYEBALLS_FALL}`, `SQ_SKULL_NORM_JUMP_2_A[_2]`, and the
  candidates `SQ_SKULL_NORM_RUN_2_FAST`, `SQ_KLAY_PU_FARTHEAD_SMOKE`,
  `SQ_BOSS_WIZARD_DIE_LIGHTNING_01`.
- **Strongest families.** `SQ_BOSS_YNT_ARM_{HIGH,MID,LOW}`, `SQ_KLAY_IDLE_EXPLODE_{HEAD,BODY,SMOKE}`,
  `SQ_SKULL_NORM_SHOOT_{HIGH_LOWER,LOW_RAISE}`, `SQ_SKULL_NORM_POKE[_IDLE_1/2]`,
  `FX_KLAY_CAR_{DRIVE,SHOOT,CATCH}`, `FX_KLAY_DRIVEY_{RUN,LAND,STOP,DIE}`,
  `FX_BOSS_KLOGG_MISS_{1,2,3}`, `FX_BOSS_WIZARD_FALL_{FRONT,BACK}`.
- **Ambiguous.** `0xe00e989d`/`0xe00e991d` (white monkey silhouettes) fit both
  `SQ_SKULL_NORM_TRAN_1/2` and `SQ_SKULL_NORM_FORM_2/3`; the second reading is in `alts`.

**Tally: 413/658 named** (335 verified + 76 candidate + 2 ScummVM); 245 uncracked (178 sprite,
49 audio, 2 anim, 16 type500/700). Still open: shared-container ids (a different, unknown
convention), purple Ynt, barking bird, Glidey Bird, propeller monkeys, background sun/pipe
textures and the per-level dummy sprites (`0x40ca0c10` family). `asset_ids.h` was not changed.

## Round 25 (2026-12-14): shared prefix states — 83 new names

Three methods did most of the work:

- **Joint state.** For ids that look related, strip plain endings (`SMALL/MEDIUM/LARGE`, `IDLE/UP/DOWN`)
  at each shift. A prefix state `(hash, shift)` reached by three ids is real, and it is a 37-bit target
  instead of a 32-bit one. Solving the state then gives the stem.
- **SQ/FX pairs.** An equal remainder after removing `SQ_` and `FX_` means a sprite and a sound share a name.
- **Repeated suffix.** For a known name N and unknown id u, `rotr(u ^ h(N), shift(N))` repeating over
  several pairs is a real suffix, even when its text is unknown.

Stems solved include `SQ_SHUTTLE_{NORMAL,FALL,ELECTRO}_{SMALL,MEDIUM,LARGE}` (moving platforms),
`SQ_SHUTTLE_EXPLODE[_PIECE_nn]`, `SQ_SHUTTLE_CLOCK_HAND`, `SQ_ELECTRO_BEAM_*`, `SQ_BAD_DOG_*` (homing
skull), `SQ_SUB_TRAVEL_01..16`, `SQ_SMALL_BIRD_*`, `SQ_KLAY_FLIGHTY_*` and `SQ_KLAY_CLIMB_POLE_*`.
Two older labels were corrected: 0x40e0824c is `FX_KLAY_SUB_SWIM` and 0x8b7ce0b2 is
`SQ_OBJECT_FLIGHTY_BIRD_LET_GO`.

**Tally: 496/658 named** (417 verified + 77 candidate + 2 ScummVM); 162 uncracked (108 sprite,
36 audio, 2 anim, 16 type500/700). Audio names rest on hash, level and family; nobody has listened to them.

Structure found, text still unknown:

| What | Evidence |
|---|---|
| Suffix hash `0x01340009`, the "no head" Klay variant | `h(N) ^ rotl(0x01340009, shift(N))` gives all six headless ids in `EntityTick_ShadowMirror` from `SQ_KLAY_CLIMB_POLE_{UP,DOWN,IDLE,BLINK,FALL,LAND}`, and 0x3da80d13 from `SQ_KLAY_CAR_DRIVE` |
| Shared-container ids | Unrelated actors share the low 24 bits (`2c8430`, `ee0118`, `af8200`, `2a8850`, `4ec094`, `3ea110`) and differ only in bit 27, 28 or 29, as a final counter character would |
| Weapon platforms 0xbebce258, 0xb7cce25e, 0xb69c8356 | Solved in Round 26: `SQ_SHUTTLE_ALL_SPIKE_{SMALL,MEDIUM,LARGE}` |
| GLEN 0x0c01c014, 0x4d09d01c, 0x8c29e08c | Weak fit to IDLE/DIE/SHOT_1 on state `(0x0d09c09c, 26)` |
| Counter families | Dummy sprites `(0x40ca0c10, 6)`, suns `(0x08ce0610, 17)` (solved in Round 26: `SQ_FLARE_DISC_N`), pipe textures `(0x081c8300, 9)` |

A last sweep (`tools/analysis/stem_share.c`) tried every dictionary word and two-word stem for pairs of
the remaining ids and returned only chance-level noise. (Round 26 corrects this section on type500/700: type 700 ids are names.) More names will need new evidence (other builds, tools or text), not a wider
word search: wider searches mostly add collisions.

The 236 verified names that had no constant yet were added to `include/Game/asset_ids.h`
(`SPR_<X>` is `SQ_<X>`). Candidates were left out. `src/` still uses raw literals for many of them;
`tools/check_asset_ids.py` lists each one.

## Round 26 (2026-12-14): demo names, the manual, and code-only siblings

**Demo recordings (asset 700) have real names.** Earlier notes called these ids raw data. The header is
`{count, id, size, offset}`, so the id is a name hash. All eight share one prefix state,
`(0x10010000, 28)`, which spells `PL`:

| Level | Id | Name |
|---|---|---|
| BOIL, MENU | 0x50412804 | `PL_BOIL3` |
| WEED | 0x31190002 | `PL_WEEDS` |
| SCIE | 0x1847c001 | `PL_SCIENCE` |
| BRG1 | 0x72000210 | `PL_BRIDGE` |
| CAVE | 0x10050221 | `PL_MINE` |
| TMPL | 0x5024100c | `PL_TEMPLE3` |
| GLID | 0x0101820a | `PL_GLIDE2` |
| FOOD | 0x10031015 | `PL_FOOD2` |

A trailing `2` or `3` hashes the same as `H` or `I`; the digit reading is assumed.

**Asset 500 "ids" are not names.** They are the collision map's `width | height << 16`, read as an id by
mistake. Seven match a map exactly (PHRO stage 0 is 428x55 = 0x003701ac). The zero row is probably
empty tile bytes. All eight are now marked `not_a_name`.

Other methods that worked:

- **Manual wording:** `FX_KLAY_PHOENIX_HANDS`.
- **Code-only siblings.** A guessed stem also predicts ids that the code uses but no level ships.
  `SQ_SHUTTLE_SPIKEY_{MEDIUM,SMALL}` (0x93c9a20f, 0x9ab9a209), `SQ_SHUTTLE_NULL_MEDIUM` (0xdcb92390) and
  `SQ_KLAY_RUN_TRIP` (0x4a298690) were all predicted this way.
- **Stems shared by two or more ids:** `SQ_SHUTTLE_ALL_SPIKE_*`, `SQ_OBJECT_BUBBLE_BOUNCE_{BURST,IDLE,RISE}`,
  `FX_MENU_TOGGLE_{UP_DOWN,LEFT_RIGHT}`.
- **Single hits confirmed by image or code:** `SQ_GUN_SMOKE_01` (spawned at the muzzle with the bullet),
  `SQ_WIZARD_LIGHT`, `SQ_LOADING_SPRITE`, `SQ_SKULL_DRIVEY_RUN_BOMBER`, `SQ_OBJECT_RICOCHET_1`,
  `FX_BOSS_KLOGG_KLAY_DIE`.
- **Known name plus one letter:** the anim ids 0x60a91d9c and 0x60aa1e9c are `SQ_SKULL_NORM_JUMP_2_A_X` and
  `SQ_SKULL_NORM_JUMP_2_B_X`. They were the only hits when every known name was tried with every letter.
  Graded candidate: what `X` means is unknown, and there is no image, level or code use to check.

`SQ_OBJECT_BUBBLE_BOUNCE_RISE` (0xa116220c, HEAD) is the same clay ball; `JoeHeadJoeState_CollisionTick` plays it
and then hands over to the state that plays `_BURST`.

`FX_AMBIENT_LAVA_LAMP` (0x80808846) ships only in SEVN, the 1970s level. It came from trying every known prefix
with every pair of words from a 1,000-word curated list; the other 170 or so hits were chance phrases.

**Sounds used by one function.** `ShrineyGuardSoundUpdateTick` (the name is a wrong guess) plays four EVIL
sounds in a fixed order: on, loop, wind-down, off. The four ids share the state `(0x004ec4c0, 0)`, which spells
`FX_SHUTTLE_HOLOGRAM`: `_ON` (0x204e44c0), `_READY` (0x11eac4c0), `_TIMER` (0x205e40c2) and `_OFF`
(0x086e44c0). The entity's sprite is `SQ_SHUTTLE_SWITCH`.

`FX_SHUTTLE_CASTLE` (0x42464cc8) follows from that prefix. It plays when a path-following platform of type
0x39 is landed on, and `SQ_SHUTTLE_*` sprites are platforms.

**The "suns" are lens flares:** `SQ_FLARE_DISC_1` to `_6`, from the state `(0x08ce0610, 17)`.

**The 23 localized sprite ids are one numbered series, `PREFIX_NN_TAG`, with `NN` = `00` to `22`.** The words are
not known, so the rows stay `uncracked`. Only the tag changes between the English, French and German discs.

- What they are: each of the 23 shares its container with 1-5 ordinary sprites of the
  same level (`container_aliases.csv`), e.g. `0x53af8200` with `SQ_KLAY_LAND_NORMAL`,
  `SQ_KLAY_LAND_FROM_FALL` and `SQ_KLAY_SHOOT_STANDING`. Where frames were extracted (18 of 23)
  the images are identical, so `PREFIX` probably names a combined sprite bank rather than one
  animation. The word itself is still unknown.
- State after `PREFIX`: `(0x422e8010, 21)`.
- Tag hashes: English `0x00181020`, French `0x10614610`, German `0x58601180`.
- These constants generate all 23 English ids exactly, with no gaps and no repeats. Inverting every bit of the
  prefix and tag hashes fits equally well, but would need tags of at least 24 characters.

| NN | Ids in order | Content |
|---|---|---|
| 00-01 | 4a1ea052 4a4ec094 | GLEN boss |
| 02-03 | 4aee0118 4baf8200 | MEGA boss |
| 04-06 | 492c8430 4c2a8850 46269090 | WIZZ boss |
| 07-09 | 523ea110 7a0ec210 2a6e0410 | EGGS, body parts |
| 10-14 | 524ec094 52ee0118 53af8200 512c8430 542a8850 | Klaymen, most levels |
| 15-16 | 5e269090 4a3ea110 | MENU doors |
| 17 | 620ec210 | springy bird, most levels |
| 18-22 | 326e0410 92af8810 62ee0118 63af8200 612c8430 | FOOD, TMPL, BRG1 and SNOW enemies |

The order follows the game, not the pictures, and the art has no text in it. Why these sprites differ per language
is unknown. No prefix was found with a known stem plus three curated words, and no shared wording around
`EN`/`FR`/`DE`-style codes fits all three tags.

**No other series varies in the middle.** A word-free test for `PREFIX + one changing character + fixed ending`
(groups of four or more, odd steps between the first two) over all 650 ids found only this series, the particles
and the pipe textures. It also shows that 0x081c8302 is an ordinary pipe texture: the seven last characters
sit at offsets 0, 1, 2, 3, 4, 6 and 17 from the first.

`0xc9387d8c` and `0xa9387d8c` (spinning and still "1970" text, CLOU) differ only in bits 29 and 30, so their names
probably differ only in the last letter, by one step. No stem was found.

**Tally: 539 of 650 real ids named** (460 verified + 77 candidate + 2 ScummVM); 111 uncracked (87 sprite,
24 audio). The table has 658 rows; the other 8 are the asset 500 rows.

Three- and four-word searches over the remaining ids returned only chance-level phrases.
The bubble-growing sprite 0xe7443a6f belongs with `SQ_OBJECT_BUBBLE_BOUNCE_*`, but its last word is unknown.

Also tried: for the dummy, sun, pipe, GLEN and headless-Klay states, every pair of words from a
149,000-word dictionary, and for all but dummy every shortest letter path that reaches the state. An earlier version
of this note said none gave a credible name. That was wrong for the suns, where `FLARE_DISC` was missed, so
the other states may deserve a second look too.

## Round 27: Klaymen overlays and the Ynt boss

**`TACK_ON` is a plausible reading of `0x01340009`.** The six set bits allow a six-letter
spelling: `TACKON` visits bits 20, 21, 24, 3, 18 and 0. Appending it to each of the seven
Round 25 stems gives the matching sprite id. The extracted first frames explain the term:
the six EGGS pole sprites show isolated hands and feet, and the KLOG car sprite shows a
small dome. These are extra pieces, not copies of the base sprites with the head removed.
The seven matches establish the shared suffix hash, not seven independent votes for its
spelling. Other strings, including `CONTAC`, give the same value.

**`SQ_BOSS_YNT_AGRO_1` (0xc8f90114)** is a weaker candidate. Removing `SQ_BOSS_YNT`
leaves `0x04010302`, which admits `AGROG` (`G` and `1` are equivalent). The GLEN frames
show the boss raising its claws and stamping, unlike `SQ_BOSS_YNT_IDLE_1`. The numbered
form follows that sibling, but no `AGRO_2` appears in the catalogue.

**Tally: 547/650 named** (460 verified, 85 candidate, 2 ScummVM); 103 uncracked
(79 sprite, 24 audio). All eight additions are candidates.

## Round 28: long endings on known stems

`REGEN` accounts for five of the ten set bits left after `SQ_OBJECT_BUBBLE_BOUNCE`
in `0xe7443a6f`. The other five spell `ERATE` at that position. Trying one word from
[words_alpha.txt](https://github.com/dwyl/english-words/blob/master/words_alpha.txt)
after each known stem also found two more sprite names:

| ID | Name | Independent evidence |
|---|---|---|
| `0xe7443a6f` | `SQ_OBJECT_BUBBLE_BOUNCE_REGENERATE` | Four frames grow from a speck to a ball. `BounceClay_DestroyingState` plays `BURST` then queues `BounceClay_HiddenState`, which selects this sprite at frame zero. |
| `0x5a2082f2` | `SQ_KLAY_RUN_TRIP_STUNNED` | Klaymen lies upside down. In `src/playst.c` both this sprite and the code-only `RUN_TRIP` queue the state that plays `RUN_TRIP_GET_UP`. |
| `0x80729081` | `SQ_OBJECT_TEXT_BOX_MESSAGES` | The 15 frames include pickup instructions for clay balls, bullets, Swirly Qs and more. `SQ_OBJECT_TEXT_BOX` has its own ID. |

Four sound matches remain **candidates**. Bank membership and waveform measurements
support the readings but don't identify a sound uniquely:

- `FX_SKULL_RIP` shares exactly the four tileset banks of `FX_SKULL_EAT` (PHRO 0–1 and SCIE 2–3).
- `FX_KLAY_GRUNTING` is a half-second pitched sound in the same 19 levels as `FX_KLAY_FART`.
- `FX_AMBIENT_RATTLESNAKE` is a noisy 0.875-second burst in WEED's shared bank.
- `FX_AMBIENT_RAINSTORM` is sustained noise for 2.114 seconds in CLOU 3 and WEED 1–3.

**Tally: 554/650 named** (463 verified, 89 candidate, 2 ScummVM); 96 uncracked
(76 sprite, 20 audio).

## Round 29: 58 additional matches and the indexed sprite table

**The apparent `_01` to `_13` series is part of a three-digit counter.**
`InitIndexedSpriteEntity` loads a word at `0x8009b430 + 4 * entityDef[0x0c]`
using a 32-bit index (`0x80045694`–`0x800456c4`). Index 181 points to
file offset `0x8bf04`. All **40** consecutive words there match `SQ_FLUFF_181`
through `SQ_FLUFF_220`, including the transition from 199 to 200. The catalogue
contains 181–184 and 186–193. The frames are tiny specks. The name is a candidate:
`SQ_METAL` reaches exactly the same state `(0x00ca0c10, 23)` as `SQ_FLUFF`.

**Pipe textures:** `SQ_POLY_SHORE_1` through `_7` and `_X` match the table at
`0x8bad8`. `_6` (`0x083c8300`) is absent from the catalogue but occurs between
`_5` and `_7` at `0x8bb94`. `_X` is the striped texture `0x081c8302`.
The `SQ_` convention favors this reading over `STAGE_SKIN`, but both have state
`(0x081c8300, 9)`. Neither counter series proves its own spelling.

### Cross-checks for individual names

- The four sprites together at `0x8ba14` fit `SQ_OBJECT_FLAG_CHECK_AGAIN`,
  `_CHECKED`, `_CHECK_ONCE`, `_UNCHECKED` in that order. The two `CHECK_*`
  animations show the flag springing up; the other two are single frames.
- `SQ_OBJECT_LEVEL_EXIT_BALL_IDLE` and `_BURST` show a stationary ball and
  fragments respectively. `_SPLOOSH` is a possible name for the ball closing
  around Klaymen. `SQ_OBJECT_LEVEL_EXIT_NUMBERS` has the digits 1–5;
  `SQ_OBJECT_BALL_COLLECT_5_BALLS` builds up to five red balls.
  `SQ_OBJECT_LEVEL_EXIT_CURLY_TACK_ON` and `_1970_TACK_ON_{1,2}` reuse the
  earlier overlay suffix. The latter two show still and spinning text.
- `SQ_KLAY_IDLE_SWITCH_HEAD_ARM` shows the head and hand trading places.
  `FX_KLAY_IDLE_SUCK_HEAD_IN` and `FX_KLAY_IDLE_BURST_HEAD_OUT` share its
  exact ten-level distribution. `FX_KLAY_IDLE_EXPLODE_FUSE` is in the PHRO
  and SCIE shared banks alongside the exploding idle animation.
- `FX_BOSS_YNT_AGRO_STOMP` and `_SQUEAL` independently support the unusual
  `AGRO` spelling in `SQ_BOSS_YNT_AGRO_1`, now verified. The stomp has two
  low-frequency impacts; the squeal has much higher zero-crossing activity.
- `SQ_BOSS_KLOGG_DROP_BAD` is spiked; `_GOOD` is smooth. Both IDs occur in
  `KloggSpawnProjectilesCallback`. `SQ_BOSS_WIZARD_INVULNERABLE_BUBBLE` is the
  expanding ring initialized by `InitMonkeyMageBoss`.
- `SQ_OPTION_ICON_NOT_SELECTED` precedes `_SELECTED` and `_DANCE` at `0x8d3e8`.
  `InitMenuStage4` positions `SQ_OPTION_SOUND_NEEDLE` from setting-indexed
  coordinates. At `0x8d324` the first five positions have y=107 and x=196–260.
- `FX_SKULL_BOMBER_STICK` plays when a projectile stops at ground height
  and changes to `SQ_SKULL_DRIVEY_RUN_PROJECTILE_2` (`0x80053238`).
  `FX_SKULL_SHOOT_COCKING_01` shares FOOD and SNOW with `FX_SKULL_FIRE_01`
  and the high/low firing animations. `FX_PICKUP_SECRET_AREA` plays once
  per trigger `0x32`–`0x3b` (`0x8005acb4`–`0x8005ad00`).
- `FX_AMBIENT_THERMAL_BLUE` immediately follows `FX_AMBIENT_THERMAL` in the
  ambient table. `FX_AMBIENT_SHUTTLE_STONE` fits `0x8d9f0` but the object
  is uncertain. `FX_BOSS_WIZARD_RESUME` fits a WIZZ animation name, but the
  sound also ships in EVIL and SCIE. These remain candidates.

The compound search used the catalogue vocabulary plus the
[10,000 common words](https://github.com/first20hours/google-10000-english)
and [English subtitle frequencies](https://github.com/hermitdave/FrequencyWords/blob/master/content/2018/en/en_50k.txt).
Matches without supporting evidence were discarded.

### Open IDs

**612/650 named** (488 verified, 122 candidates, 2 ScummVM); **38 uncracked**
(33 sprites, 5 sounds). The 23 localized sprite banks still follow Round 26.
The other 15 are:

| IDs | Evidence |
|---|---|
| `0x0c01c014`, `0x8c29e08c`, `0x4d09d01c` | GLEN gun craft, in table order at `0x8d2dc`. `IDLE`, `SHOT_1`, `DIE` fit `(0x0d09c09c, 26)`. |
| `0x987140d0`, `0x9c6584d2` | BRG1 glowing projectile and fragments, adjacent at `0x8c3fc`. Appending `DISSIPATE` to the first ID at shift 14 gives the second. |
| `0x21842018`, `0x8508000a` | FINN map with a moving dot; curved texture following the numbered pipe table. |
| `0x518b11b2`, `0x52186e1c` | FOOD fork-like sprite and opening toothed plant with tongue. The latter has a 28-frame GIF, not individual PNGs. |
| `0x81100030` | MENU controller layouts, including FAST RUN, SHOOT, JUMP and NOT USED. |
| `0x40e9a362`, `0x9d4dc260`, `0x506e8654` | Widespread sounds; the last shares the level set of `SQ_KLAY_PU_FARTHEAD`. |
| `0x50408b61`, `0x60830860` | The first shares EVIL, GLEN and SCIE with `SQ_OBJECT_RICOCHET_1`; the second is a sustained sound in RUNN and SNOW. |

## Round 30: names from animation frames, 8 more

**Animation frames say which sprite plays each sound.** The first word of a frame's metadata is a
callback id, and for sounds it is the `FX_` id itself. `tools/analysis/frame_events.py` lists them all.
This settled every audio id that was still open:

| Id | Name | Played by |
|---|---|---|
| `0x40e9a362` | `FX_KLAY_HEEL_CLICK` | `SQ_KLAY_BUTT_BOUNCE_3` frames 5 and 10, the two frames where his heels meet. Also reused by two `SQ_YNT_NORM_*` animations |
| `0x506e8654` | `FX_KLAY_SPROING` | `SQ_KLAY_PU_FARTHEAD` frame 20, where he snaps upright |
| `0x50408b61` | `FX_BOSS_YNT_RICHOCHET` | `SQ_OBJECT_RICOCHET_1` frame 0. The misspelling is in the original |
| `0x9d4dc260` | `FX_LEVEL_EXIT_BALL_SPLOOSH` | `SQ_OBJECT_LEVEL_EXIT_BALL_SPLOOSH` frame 1, so both names are now verified |

`docs/systems/sprites.md` called the animation entry's `+0x06` field a frame index. It is a byte offset
(`SQ_KLAY_BUTT_BOUNCE_2` starts at 396 = 11 x 36, after an 11-frame animation).

**The GLEN gun craft is `SQ_KLAYMEN_YNT_SUB_{IDLE,SHOT_1,DIE}`.** The stem reaches the state
`(0x0d09c09c, 26)` found in Round 25, a 37-bit match made only of words that belong to the level. This is
the first id that spells out `KLAYMEN`; every other one uses `KLAY`.

**The `SQ_FLUFF_NNN` specks are ambient sound emitters.** Eight of the twelve in the catalogue play an
`FX_AMBIENT_*` sound from their frames: 181 WIND, 184 CAVERN, 186 CRYSTAL, 188 DRIP, 190 LIGHTNING, 191 MUD,
192 RATTLESNAKE, 193 SPARKS. That favors `FLUFF` over `METAL`, but the hashes cannot separate them.
`0x60830860` (RUNN, SNOW) is `FX_` + the same stem + `_001`. It stays a candidate: the stem is ambiguous,
and no frame or EXE reference to the sound was found.

**Promoted to verified**, because the matching sprite plays them: `FX_OBJECT_SPLASH`, `FX_OBJECT_FIREBALL`,
`FX_OBJECT_FIREBALL_SCREAM`, `FX_OBJECT_FIREWALL`, `FX_OBJECT_REAPPEAR`, `FX_BOSS_MEGA_SPIT`,
`FX_BOSS_MEGA_DIE`, `FX_SKULL_RIP`, `FX_KLAY_GRUNTING`.

**Tried without success**

- Build-tagged banks (called "localized" in earlier rounds, see below): no dictionary word triple, and no common language code plus one shared ending word, fits
  the English, French and German tags together, whatever text comes before them. No credible prefix of up to
  three common words was found either.
- The seven sprites below: known stems plus two words, with and without `_1`, `_2`, `_01` or `_IDLE`.

### Open IDs (replaces the Round 29 list)

**621/650 named** (506 verified, 113 candidates, 2 ScummVM); **29 uncracked**, all sprites: the 23 build-tagged
banks and these six. (`0x21842018` was solved in Round 34.)

| Id | Evidence |
|---|---|
| `0x987140d0`, `0x9c6584d2` | BRG1 glowing ball and its fragments; the second fits the first + `DISSIPATE` |
| `0x8508000a` | Curved pipe texture |
| `0x518b11b2` | FOOD opening and closing claw |
| `0x52186e1c` | FOOD toothed plant; plays `FX_SKULL_LAND_02` as it shuts and `FX_OBJECT_SMOKE` with the tongue |
| `0x81100030` | MENU controller layouts |

**The 23 "localized" banks are probably not localized.** Their names never appear in the game, the images are
the same as the ordinary sprites they share a container with, and the English tag is also used by the US, beta,
demo and Japanese data. The consecutive `00`-`22` numbering also looks machine-made. The likelier reading is a development artifact: a combined bank
named by the build, with a tag that changed when the French and German discs were built. Read "language tag" in
Rounds 6 and 26 as "build tag". This is an inference; the tag text is still unknown.

Build stamps were tried as the tag for 1996-1998: Unix times (decimal and hex), 18 date formats, and 6 date-time
formats to the second. No format gave plausible values for all three tags. Partial hits mean little, because digit
strings collide heavily under this hash. With unknown text allowed before the tag, no three dates in one format and
no three numbers of up to 5 digits fit either.

**Unproven explanation:** the tool may have left `PREFIX_NN` unterminated, so the hash ran on into leftover memory.
That would give every bank in a build the same meaningless tag. A lone null or other junk byte cannot be the cause,
because the hash skips anything that is not a letter or digit. The tags need at least 4 (English), 8 (French) and
8 (German) characters. If this is right there is no real tag to recover, so treat these 23 as closed.

## Round 31: animation event names

Frame callback ids that are not sounds are event names: the same hash, with no `SQ_`/`FX_` prefix. Searching bare
words, ranked by how common they are, named 92 of 102 (82 verified, 10 candidates). Full list with the frames that
send them: `docs/analysis/asset-identification/frame_event_names.csv`.

- **Looping:** `START_LOOP` (0x01084280) and `GOTO_START_LOOP` (0x02421405) sit on the first and last loop frames.
- **Text cards:** the ids on `SQ_OBJECT_TEXT_BOX_MESSAGES` spell the title drawn on each card (`CLAY_BALL`, `SWIRLY_Q`,
  `PHART_HEAD`, `MA_BIRD`, `HALO`), which confirms the method independently. Exit numbers are `ONE` to `FIVE`.
- **Spawning:** `BIRTH_CHILD` (0x10022814) and `BIRTH_CHILD_{ARM,HEAD,SMOKE,NIPPLES,SHOCK,BOLT_n,BEAM_n}`. This solves
  the `..062824` family: `BIRTH_CHILD_BEAM_1` to `_7`.
- **Shooting:** `SHOOT_PROJECTILE`, `GOTO_SHOOT_PROJECTILE`, `START_PROJECTILE`, `LAUNCH_PROJECTILE`, `BIRTH_PROJECTILE`.
- **Bosses:** `VULNERABLE` (0xb0c10420) and `INVULNERABLE` (0x10d86282) bracket attacks. The tokens labelled "glider ON/OFF"
  in earlier notes are these. Also `START_ARM_{HIGH,MID,LOW}`, `START_EXPLOSION`, `SCREEN_SHAKE`, `FLASH_SCREEN_{WHITE,BLACK}`.

The hamster card, titled SLAPPY THE HAMSTER, is `SLAPPY` (0x82090000).

### Round 32: names read off the event handlers

The handler that receives an id says what the name must mean, which gave 18 more:

- **Boss deaths:** `START_YNT_PIECES_01/_02/_03/_HEAD` and `START_KLOGG_PIECE_01/_BIG` drop the matching `SQ_BOSS_*_PIECE_*` sprites.
- **Universe Enema:** `BIRTH_CHILD_ENEMA`, `BIRTH_CHILD_WIPE` and `BIRTH_CHILD_BURST` spawn those effects. `FLASH_KLAY_HALF_WHITE` sets
  Klaymen to C0C0C0; `FLASH_SCREEN_BLACK_KLAY_WHITE` and `FLASH_SCREEN_WHITE_KLAY_NORMAL` pair a full-screen layer with his colour or depth.
- **Shooting:** `RUN_FX_SHOOT_NORMAL` (0x382c92c1) spawns `SQ_FX_SHOOT_NORMAL`, the muzzle effect (earlier notes say "dust puff").
- **Jumping skullmonkey:** `GOTO_JUMP_IDLE_2` and `GOTO_JUMP_IDLE_2_B` lead to the sprites of those names.
- **Sounds not in the shipped list:** `FX_BOSS_WIZARD_SCREAM`; `FX_SKULL_SHOOT_01`, which the handler also uses to launch the head.
- **Candidate:** `SORT` (0x00180104), the renderer-type word on `SQ_POLY_SHORE_*`. Short, so a chance match is possible.

Still open: 0x00784097, 0x10194025, 0x1210cd03, 0x2cca5508, 0x2d09c9e8, 0x50900004, 0x51c3884e, 0x84100084, 0x8b015a51, 0xae25c42a. Every mix of up to four words from the project's
own names (503 words) gave only noise, so these need a word not seen elsewhere.

### Round 33 (2026-12-22): elevator sound restored, enemy functions renamed

`FX_OBJECT_ELEVATOR` (0x06e0a824) is verified again; the 2026-07-02 demotion rested on a
misnamed function. Its only user is now `PlayerStateInit_Elevator`, entered when the player
touches collision tile 0x53, which lifts him until the tile ends. Tile 0x53 occurs in 10 of
the 11 stages that ship the sound (EVIL stage 4 has the sound only) and in no other stage.

Enemy, pickup and boss state functions were renamed after the sprite each one installs, e.g.
the `Collectible*State` functions were the poking skullmonkey (`PokeMonkeyState_*`).

### Round 34 (2026-12-23): a name from a prototype debug string

`0x21842018` = `SQ_TILE_ANIM_001`, verified. The prototype prints `No tile anim seq!!` when this sprite cannot be
loaded, and "seq" is the developers' word for a sprite (`SQ_`). Its only user is `InitAnimatedTileEntities`, which cuts
it into 16x16 tiles; the sheet is 64x112, exactly 4x7 tiles. The search that found it tried 25,984 names, so about
0.000006 chance hits were expected. The hash ignores underscores, so `SQ_TILEANIM_001` fits equally well.

The other debug-string words (master, overlay, resident, hold, event, layer, sublevel, pirate) were tried in names of
up to three words on all 30 open sprites and gave nothing else. Those words describe code, not art.
