# ast-grep clarity checks

This directory contains lightweight, non-blocking C clarity rules for the decompilation cleanup workflow.

Run:

```sh
make lint-clarity
```

Most rules are intentionally `hint` severity because the current codebase still has many known cleanup candidates. They are meant to point at the next readable refactors without breaking normal builds or existing `make lint` usage. The `make lint-clarity` target ends in `|| true`, so nothing here ever fails a build regardless of severity.

Clarity checks (`hint`):

- `no-void-pointer-params`: prefer concrete pointer parameter types over `void *` when layouts are known.
- `no-void-pointer-return`: prefer concrete factory/initializer return types over `void *`.
- `no-byte-pointer-arithmetic`: flag byte-cast offset arithmetic that likely wants struct fields.
- `no-scalar-offset-deref`: like the above but through `u16`/`s32`/etc casts.
- `no-entity-cast-field-access`: flag `((Entity *)x)->field` style access when the value should be typed directly.
- `no-raw-address-symbols`: flag direct `D_800xxxxx` C identifiers so they can become meaningful asm-labeled names.
- `no-volatile-cast`: `*(volatile T *)` reload hacks.
- `no-inline-asm`: any inline asm (broad cleanup lens — "could this be C?").
- `no-raw-address-literal`: bare `0x80[01]xxxxx` RAM-address integer literals escaping into call args/assignments (the literal companion to `no-raw-address-symbols`, which catches the `D_800xxxxx` identifier form). Skips the identifier-embedded form (`EntityDestructor_Vtable0x80010870_A`), which is already a named symbol.
- `magic-struct-size`: numeric size literal as the size arg to `memset`/`memcpy`/`malloc` (e.g. `memset(e, 0, 0x3A8)`) that usually wants `sizeof(...)`. `sizeof` forms are exempt. (Authoring note: bare `malloc($N)` parses as a type-cast, so that alternative uses a `context:`/`selector:` call wrapper.)
- `function-needs-comment`: a non-`static` `function_definition` with no comment on the line directly above. The plate comment is this project's institutional memory; this enforces *presence*, not correctness. `static` helpers are exempt to limit noise. (Currently surfaces the full ~491-function documentation backlog by design — it shrinks as functions are documented.)

Correctness check (`warning`):

- `no-floating-point`: a `float`/`double` `primitive_type` in code. The R3000A has no FPU, so the original is fixed-point — a float is almost always a transcription error, not style. The canonical `typedef float f32; typedef double f64;` aliases (inside a `type_definition`) are exempt; tag a genuine, deliberate float with `// @hack: <why>`.
Reader-pattern checks (`hint`) — turn raw decompiler output into plausible original C (from the soul-re `DECOMPILATION.MD` catalog; see `docs/matching-conventions.md`). Split by codegen risk:

*Codegen-neutral (the rewrite compiles identically — safe readability wins, still fdiff to be sure):*

- `raw-inverse-bitmask`: `flags &= 0xF7FF` style bit-clears that should be `&= ~0x800`/`~FLAG`. Excludes `2^n-1` keep-low-bits truncation masks (`& 0xFF`, `& 0xFFFF`).
- `prefer-abs-macro`: `if (x < 0) x = -x;` → `x = ABS(x)` (the `ABS` macro in common.h; -fno-builtin means no libc call).
- `fixed-point-divide`: `if (x < 0) x += 0xFFF; x >>= 12;` (bias = `2^n - 1`) → `x / 4096`; gcc re-emits the same bias+shift for signed power-of-two division.

*Codegen-affecting (the current form may be load-bearing — re-verify with `make clean && make check`):*

- `manual-loop-reconstruction`: `if (c) { do { ... } while (c); }` → `while`/`for` (same condition enforced via metavar). The if+do-while form sometimes IS the matching one (e.g. hand-rolled libc), so this is a candidate only.

Matching-convention checks (`warning`) — encode `docs/matching-conventions.md`:

- `no-callback-slot-macro`: flags `SLOT_STORE`/`SLOT_CLEAR` usage. Real PSX source (Glover) used simple one-line punning macros, never multi-statement armor blocks hiding barriers — expand these to explicit struct-value writes.
- `untagged-frame-pad`: flags a `volatile` **local** not preceded by an `// @hack`/match comment. `volatile s32 pad;` is the preferred frame-size armor, but it must be tagged so the load-bearing line is obvious. Module-level `volatile` (ISR/MMIO) is not flagged.
- `untagged-asm-barrier`: flags an inline-asm fence/register-barrier statement not preceded by an `// @hack`/match comment. Companion to the broader `no-inline-asm` hint: armor is acceptable scaffolding only if tagged.

The "untagged-*" rules use a `not: { follows: { kind: comment, regex: 'hack|HACK|@|match' } }` clause, so a barrier/pad with a `// @hack: <why>` (or any `@`/`match`/`hack`) comment on the line directly above is treated as compliant and not flagged.

> YAML gotcha when authoring rules: a `message:`/`note:` value containing `: ` (colon-space, e.g. `// @hack: <why>`) **must be quoted**, or ast-grep fails with "mapping values are not allowed in this context."

## The C++ (`cxx/`)

`make lint-names` checks `src/cxx`, and is part of `make lint`. `make lint-names-test` tests the rules.

Errors, which fail the check:

- `placeholder-name`: `p1C`, `unk4`, `field_0x10`, `pad_08`, `unused607C`, `iVar3`. Delete a field that is only alignment; call one that nothing uses `unused`.
- `address-name`, `address-label`, `address-literal`: `D_800A59EA`, `asm("D_800A59EA")`, `0x801FC000`. A variable's address belongs in the last part of `symbol_addrs.txt`. A `#define` may name a number.
- `raw-offset`: `((u8 *)game)[0x19C]`, `*(s32 *)((u8 *)a + 0x10)`.

Hints, which list what is left: `register-pin`, `dummy-loop`, `cell-alias`, `unnamed-asset`.

The parser does not look inside macros, so code in a `#define` is mostly unchecked.
