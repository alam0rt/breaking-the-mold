// Splat config source for Skullmonkeys PAL (SLES-01090).
//
// This file is the editable source of truth. Run `make config` to render the
// generated YAML consumed by splat.

local Project = 'SLES_010.90';
local Hex(value) = std.parseHex(value);

local subsegment(start, kind, name=null) =
  if name == null then [Hex(start), kind] else [Hex(start), kind, name];

local asm(start, name) = subsegment(start, 'asm', name);
// Handwritten assembly, kept by us at src/<name>.s.
local hasm(start, name) = subsegment(start, 'hasm', name);
local c(start, name) = subsegment(start, 'c', name);
local rodata(start, name) = subsegment(start, 'rodata', name);
local sdata(start, name) = subsegment(start, 'sdata', name);
local dotsdata(start, name) = subsegment(start, '.sdata', name);
local data(start, kind) = subsegment(start, kind);
local dotdata(start, name) = subsegment(start, '.data', name);
local bss(start, kind, vram) = {
  start: Hex(start),
  type: kind,
  vram: Hex(vram),
};

{
  name: Project,
  sha1: '5a14b65cb44813bfed1ee53c6a3f4456bc230f97',

  options: {
    basename: Project,
    target_path: 'bin/' + Project,
    elf_path: 'build/' + Project + '.elf',
    base_path: '.',
    platform: 'psx',
    compiler: 'PSYQ',
    migrate_rodata_to_functions: false,

    asm_path: 'asm',
    src_path: 'src',
    nonmatchings_path: 'nonmatchings',
    build_path: 'build',
    hasm_in_src_path: true,

    ld_script_path: Project + '.ld',
    ld_dependencies: true,

    find_file_boundaries: true,
    create_c_files: false,               // whole C++ units have no .c file
    gp_value: Hex('800A5954'),

    o_as_suffix: true,
    use_legacy_include_asm: false,

    // Generate the maspsx-keep INCLUDE_ASM macro so matched C and INCLUDE_ASM
    // can interleave anywhere in a file (lifts the cc1 tail-only constraint;
    // see docs/compiler-quirks.md Quirk 1). Without this, splat regenerates
    // include/include_asm.h as the classic top-level-asm macro on every
    // extract, which floats included asm above compiled C and breaks the match.
    include_asm_macro_style: 'maspsx_hack',

    section_order: ['.rodata', '.text', '.data', '.sdata', '.sbss', '.bss'],
    auto_link_sections: ['.data', '.rodata', '.sdata', '.sbss', '.bss'],

    // Follow YAML order exactly; do not reorder by section type.
    ld_legacy_generation: true,

    // Disable section alignment to match original binary layout.
    ld_align_section_vram_end: false,
    ld_align_segment_vram_end: false,

    symbol_addrs_path: ['symbol_addrs.txt'],
    reloc_addrs_path: ['reloc_addrs.txt'],

    undefined_funcs_auto_path: 'undefined_funcs.txt',
    undefined_syms_auto_path: 'undefined_syms.txt',

    extensions_path: 'tools/splat_ext',

    subalign: 2,

    string_encoding: 'ASCII',
    data_string_encoding: 'ASCII',
    rodata_string_guesser_level: 2,
    data_string_guesser_level: 2,
  },

  segments: [
    {
      name: 'header',
      type: 'header',
      start: Hex('0'),
    },

    {
      name: 'main',
      type: 'code',
      start: Hex('800'),
      vram: Hex('80010000'),
      bss_size: Hex('8278'),

      subsegments: [
        // =================================================================
        // Flat lowercase TU layout (Glover / 1990s PSY-Q convention).
        // Each rodata segment anchors the .obj boundary of the text segment
        // that shares its name (rodata order == text order == link order).
        //
        // Evidence tags (see docs/architecture/compilation-units.md):
        //   [R] rodata-anchored (hard)  [L] PSY-Q *_OBJ_* marker (hard)
        //   [N] subsystem name-cluster (strong)  [g] inter-function gap
        //   [A] addressing-mode boundary (strong — same symbol referenced via
        //       both gp_rel and lui+lo within the segment; see
        //       tools/find-tu-boundaries.py and docs/compiler-quirks.md).
        // =================================================================

        hasm('800', 'crt0'),                   // memset, RLE decode: src/crt0.s
        subsegment('B24', '.rodata', 'drawable'),
        subsegment('BAC', '.rodata', 'entity'),
        subsegment('CCC', '.rodata', 'world'),
        subsegment('D0C', '.rodata', 'hud'),
        subsegment('E50', '.rodata', 'pickups'),
        subsegment('10B0', '.rodata', 'effects'),
        subsegment('13E8', '.rodata', 'cd'),
        subsegment('1444', '.rodata', 'enemies'),
        subsegment('1848', '.rodata', 'objects'),
        subsegment('19E8', '.rodata', 'platforms'),
        subsegment('1A68', '.rodata', 'bosses'),
        subsegment('1BC8', '.rodata', 'shots'),
        subsegment('1E28', '.rodata', 'clayball'),
        subsegment('1F74', '.rodata', 'player'),
        subsegment('24F4', '.rodata', 'glide'),
        subsegment('2534', '.rodata', 'soar'),
        subsegment('25B4', '.rodata', 'runn'),
        subsegment('2614', '.rodata', 'finn'),
        subsegment('2654', '.rodata', 'menu'),
        subsegment('28EC', '.rodata', 'level_data'),
        subsegment('2900', '.rodata', 'gamestate'),
        subsegment('2F58', '.rodata', 'main'),
        rodata('2F78', 'libs/libcd'),
        subsegment('34F4', '.rodata', 'libs/libgpu'),
        subsegment('387C', '.rodata', 'libs/libpress'),
        subsegment('3928', '.rodata', 'libs/libspu'),
        rodata('3970', 'libs/libspu_tables'),  // switches of SpuSetCommonAttr and SpuRSetVoiceAttr

        // --- .text ---

        hasm('39F0', 'free_memory'),           // start of free memory: src/free_memory.s
        c('39FC', 'screen'),          // 0x800131FC buffers, texture memory, palettes, heap     [T]
        c('5C3C', 'drawable'),        // 0x8001543C sprites, tile grids, lists of shapes        [T]
        c('9554', 'resident_seqs'),    // 0x80018D54 sprites kept in video memory                [T]
        c('9F48', 'entity'),          // 0x80019748 the classes entities are built on           [T]
        // [T] = original C++ source-file boundary (hard): the compiler's private
        // copies of inline functions end here. See tools/analysis/tu_boundaries.py.
        c('11048', 'world'),          // 0x80020848 world: entity lists, collision, camera       [T]
        c('16194', 'pad'),            // 0x80025994 the two controllers
        c('1647C', 'hud'),            // 0x80025C7C counters, pause menu, passwords
        c('1D008', 'pickups'),        // 0x8002C808 path/decor entities, pickups                 [T]
        c('2150C', 'effects'),        // 0x80030D0C particles/grid/ripple/beam FX                [T]
        c('291DC', 'cd'),         // 0x800389DC game CD/BLB I/O + audio track                [T]
        c('29950', 'movie'),          // 0x80039150 STR movie streaming/decode                   [N]
        c('2AB94', 'enemies'),        // 0x8003A394 enemies (END2 copy shows a cut here)         [N]
        c('31C98', 'objects'),        // 0x80041498 text boxes, triggers, switches, fire hazards [T]
        c('366E4', 'platforms'),      // 0x80045EE4 floating platforms, flying bird              [T]
        c('37558', 'bosses'),         // 0x80046D58 bosses and their particles                   [T]
        c('3F898', 'shots'),          // 0x8004F098 sine helpers, projectiles, Joe's balls       [T]
        c('45F90', 'clayball'),       // 0x80055790 path followers, clayballs, circular platform [T]
        c('49EA4', 'player'),         // 0x800596A4 CreatePlayerEntity + collision               [T]
        c('5F5B8', 'glide'),          // 0x8006EDB8 Glide                                        [T]
        c('60D78', 'soar'),           // 0x80070578 Soar                                         [T]
        c('63B38', 'runn'),           // 0x80073338 Runn                                         [T]
        c('64900', 'finn'),           // 0x80074100 Finn                                         [T]
        c('65798', 'menu'),                              // 0x80074F98 cursor/buttons/options/level-select [T]
        c('6A950', 'level_data'),      // 0x8007A150 what GAME.BLB says
        c('6C300', 'sprite_lookup'),   // 0x8007BB00 finding a sprite by its number
        c('6C3C0', 'sprite_ref'),      // 0x8007BBC0 one sprite, and unpacking it
        c('6C7B8', 'sound'),                             // 0x8007BFB8 SPU upload, SFX, voice, CD audio
        c('6D4FC', 'gamestate'),                         // 0x8007CCFC level start, loading, object types, cheats
        c('730B0', 'main'),                       // 0x800828B0 main(), debug menu                  [T]
        hasm('73754', 'bios_calls'),           // strcmp, memcpy, rand, srand: src/bios_calls.s
        c('73794', 'memmove'),

        // =====================================================================
        // PSY-Q: Sony's libraries, compiled with -G0
        // =====================================================================
        c('73800', 'libs/libcd'),
        c('79AE4', 'libs/libgpu'),     // 0x800892E4 drawing, and the debug font's printing
        c('7D67C', 'libs/libgte'),     // 0x8008CE7C sines and square roots
        hasm('7DCFC', 'libs/gte'),     // 0x8008D4FC the geometry chip: src/libs/gte.s
        c('7E25C', 'libs/libpress'),   // 0x8008DA5C the film decoder
        hasm('7E9BC', 'libs/vlc'),     // 0x8008E1BC unpacking the film's codes: src/libs/vlc.s
        c('7ED50', 'libs/vlc_build'),  // 0x8008E550
        hasm('7EE38', 'libs/startup'), // 0x8008E638 what runs before main(): src/libs/startup.s
        c('7EFB8', 'libs/heap'),       // 0x8008E7B8
        c('7EFFC', 'libs/libspu'),     // 0x8008E7FC
        c('80F24', 'libs/libvoice'),
        c('80FD0', 'libs/libspu2'),

        // =====================================================================
        // .data section: 0x80090FEC - 0x800A5953
        // =====================================================================
        dotdata('80FEC', 'screen'),       // 0x800907EC the Screen, 0xA654 bytes
        dotdata('8B658', 'resident_seqs'), // 0x8009AE58
        dotdata('8B838', 'world'),        // 0x8009B038 camera tables
        dotdata('8B94C', 'pad'), // 0x8009B14C
        dotdata('8B974', 'hud'), // 0x8009B174
        dotdata('8B9F8', 'pickups'), // 0x8009B1F8
        dotdata('8BAD8', 'effects'),   // 0x8009B3A0 (56B)  -> build/src/effects.o(.data)
        dotdata('8BBD8', 'cd'),        // 0x8009B3D8 where the music is on the disc
        dotdata('8BCCC', 'movie'),     // 0x8009B4CC
        dotdata('8BCDC', 'enemies'), // 0x8009B4DC
        dotdata('8BE84', 'objects'),   // 0x8009B684
        dotdata('8BFA4', 'platforms'), // 0x8009B7A4
        dotdata('8C060', 'bosses'), // 0x8009B860
        dotdata('8C3C8', 'shots'), // 0x8009BBC8
        dotdata('8C8F4', 'clayball'), // 0x8009C0F4
        dotdata('8C974', 'player'), // 0x8009C174
        dotdata('8D234', 'glide'),     // 0x8009CA34 (136B: sprite list, then heading lookup)
        dotdata('8D2BC', 'soar'),      // 0x8009CABC (32B: sprite list)
        dotdata('8D2DC', 'runn'),      // 0x8009CADC (16B: sprite list)
        dotdata('8D2EC', 'finn'),      // 0x8009CAEC (20B: sprite list)
        dotdata('8D300', 'menu'), // 0x8009CB00
        dotdata('8D418', 'sound'),     // 0x8009CC18 (1552B: sound bank/voice tables grouped, D_8009CC2F..D_8009D224 aliased) -> build/src/sound.o(.data)
        dotdata('8DA38', 'gamestate'), // 0x8009D238
        dotdata('8E440', 'main'),      // 0x8009DC40
        data('8E680', 'data'),         // 0x8009DE80 libcd tables (asm)
        dotdata('8E9C4', 'libs/libcd'), // 0x8009E1C4 (28B: libcd table) -> build/src/libs/libcd.o(.data)
        data('8E9E0', 'data'),         // 0x8009E1E0 remainder of .data (asm)
        dotdata('95DF4', 'libs/libvoice'), // 0x800A55F4 (864B: SPU voice reg tables) -> build/src/libs/libvoice.o(.data)

        // =====================================================================
        // .sdata section: 0x800A5954 - 0x800A611F (GP-relative small data)
        // Phase 1 (sdata-under-split): the pooled blob is split into per-TU
        // NAMED asm subsegments at the single-owner boundaries found by
        // tools/map_sdata_ownership.py. Still asm, still byte-neutral — this is
        // a pure relabel that gives every future data migration a clean per-TU
        // target. Boundaries verified contiguous & symbol-aligned; the leading
        // engine-globals block and the interleaved ending..main tail stay in
        // unnamed shared pieces (cannot be attributed to a single TU).
        // =====================================================================
        dotsdata('96154', 'screen'),       // 0x800A5954
        dotsdata('9615C', 'resident_seqs'), // 0x800A595C
        dotsdata('96160', 'world'),        // 0x800A5960
        dotsdata('96164', 'pad'),          // 0x800A5964
        // Each original file from the HUD on starts with its own copy of the
        // string "END2" (from an inline function in a shared header).
        dotsdata('96174', 'hud'),      // 0x800A5974
        dotsdata('961A0', 'pickups'),  // 0x800A59A0
        dotsdata('961E0', 'effects'),  // 0x800A59E0 END2 only
        dotsdata('961E8', 'cd'),      // 0x800A59E8
        dotsdata('96210', 'movie'),       // 0x800A5A10
        dotsdata('96248', 'enemies'),  // 0x800A5A48
        dotsdata('962D8', 'objects'),  // 0x800A5AD8
        dotsdata('96330', 'platforms'), // 0x800A5B30
        dotsdata('96358', 'bosses'),   // 0x800A5B58
        dotsdata('96470', 'shots'),    // 0x800A5C70
        dotsdata('964E0', 'clayball'), // 0x800A5CE0
        dotsdata('96508', 'player'),   // 0x800A5D08
        dotsdata('9677C', 'glide'),    // 0x800A5F7C
        dotsdata('9679C', 'soar'),     // 0x800A5F9C
        dotsdata('967F4', 'runn'),     // 0x800A5FF4
        dotsdata('96814', 'finn'),     // 0x800A6014
        dotsdata('9683C', 'menu'),     // 0x800A603C
        dotsdata('96858', 'level_data'),    // 0x800A6058
        dotsdata('96860', 'sprite_lookup'), // 0x800A6060
        dotsdata('96874', 'sound'),    // 0x800A6074
        dotsdata('9688C', 'gamestate'), // 0x800A608C
        dotsdata('968A8', 'main'),     // 0x800A60A8

        // =====================================================================
        // .sbss section: 0x800A6120 - 0x800AD953 (GP-relative uninitialized data)
        // .bss section: 0x800AD954 - 0x800AE397 (regular uninitialized data)
        // Total bss_size: 0x8278
        // =====================================================================
        bss('96924', 'sbss', '800A6124'),
        bss('96924', 'bss', '800AD954'),
      ],
    },

    [Hex('97000')],  // End of file (618496 bytes)
  ],
}
