-- pc_profiler.lua -- runtime call-frequency profiler for Skullmonkeys (SLES-01090)
--
-- Installs an Exec breakpoint on the entry address of every profiled function
-- and counts how often each fires while a demo / level runs. Because an Exec
-- breakpoint triggers no matter HOW the function was reached, this captures
-- indirect (jalr / vtable / callback-table) dispatch that a static `jal` scan
-- misses -- exactly the per-entity tick/update/event handlers that dominate
-- this engine.
--
-- Companion to the static ranking in docs/analysis/port-priority.md.
--
-- Run:
--   make lua SCRIPT=scripts/pc_profiler.lua            # attract-demo, all syms
--   PROFILE_LIST=game_watcher/profile_targets.txt \
--   PROFILE_FRAMES=3600 make lua SCRIPT=scripts/pc_profiler.lua
--   LEVEL=1 STAGE=0 make lua SCRIPT=scripts/pc_profiler.lua  # boot a level
--
-- Env:
--   PROFILE_FRAMES  auto-stop after N GPU vsyncs (default 3600 = ~1 min PAL)
--   PROFILE_LIST    file of function names (one per line) to restrict to;
--                   unset = profile every symbol in symbol_addrs.txt
--   PROFILE_OUT     output TSV path (default game_watcher/profile.tsv)
--   PROFILE_SYMS    path to symbol_addrs.txt (default ./symbol_addrs.txt)
--   LEVEL / STAGE   optional boot override (else the title attract demo plays)

local function env(name, default)
    local v = os.getenv(name)
    if v == nil or v == "" then return default end
    return v
end

local CONFIG = {
    frames    = tonumber(env("PROFILE_FRAMES", "3600")),
    list      = env("PROFILE_LIST", nil),
    out       = env("PROFILE_OUT", "game_watcher/profile.tsv"),
    syms      = env("PROFILE_SYMS", "symbol_addrs.txt"),
    level     = tonumber(env("LEVEL", "")),
    stage     = tonumber(env("STAGE", "0")),
}

local ADDR = {
    BLB_game_mode    = 0x800AF316,
    BLB_level_index  = 0x800AF372,
    BLB_stage_index  = 0x800AF373,
    LoadLevelFromBLB = 0x8007E474,
}

local mem = PCSX.getMemPtr()
local function off(a) return bit.band(a, 0x1FFFFF) end
local function write_u8(a, v) mem[off(a)] = bit.band(v, 0xFF) end

-- ---------------------------------------------------------------------------
-- Load symbols
-- ---------------------------------------------------------------------------
local allow = nil
if CONFIG.list then
    allow = {}
    local lf = io.open(CONFIG.list, "r")
    if not lf then error("cannot open PROFILE_LIST=" .. CONFIG.list) end
    for line in lf:lines() do
        local name = line:match("^%s*([%w_]+)")
        if name then allow[name] = true end
    end
    lf:close()
end

-- addr(number) -> name ; ordered list of {name=, addr=}
local by_addr = {}       -- key: address number -> name
local targets = {}       -- array of {name, addr}
local count = 0
local sf = io.open(CONFIG.syms, "r")
if not sf then error("cannot open symbols " .. CONFIG.syms) end
for line in sf:lines() do
    local name, hex = line:match("^([%w_]+)%s*=%s*0x(%x+)")
    if name and hex then
        local addr = tonumber(hex, 16)
        -- game RAM range only; skip data/bss symbols outside .text
        if addr and addr >= 0x80010000 and addr < 0x800A0000 then
            if (allow == nil) or allow[name] then
                if not by_addr[addr] then
                    by_addr[addr] = name
                    targets[#targets + 1] = { name = name, addr = addr }
                    count = count + 1
                end
            end
        end
    end
end
sf:close()
print(string.format("[profiler] %d functions to instrument (list=%s)",
    count, CONFIG.list or "ALL"))

-- ---------------------------------------------------------------------------
-- Counters + breakpoints
-- ---------------------------------------------------------------------------
local hits = {}          -- addr -> count
for _, t in ipairs(targets) do hits[t.addr] = 0 end

-- One shared invoker: look the fired address up in the counter table.
-- Return false so the emulator does NOT halt.
local function on_hit(address, width, cause)
    local h = hits[address]
    if h ~= nil then hits[address] = h + 1 end
    return false
end

local bps = {}
for _, t in ipairs(targets) do
    bps[#bps + 1] = PCSX.addBreakpoint(t.addr, "Exec", 4, "prof:" .. t.name, on_hit)
end

-- ---------------------------------------------------------------------------
-- Boot override (optional) -- patch the BLB header like ram_dumper does.
-- ---------------------------------------------------------------------------
local boot_applied = false
local function apply_boot(address, width, cause)
    if not boot_applied and CONFIG.level ~= nil then
        write_u8(ADDR.BLB_game_mode, 3)
        write_u8(ADDR.BLB_level_index, CONFIG.level)
        write_u8(ADDR.BLB_stage_index, CONFIG.stage or 0)
        boot_applied = true
        print(string.format("[profiler] boot override -> level %d stage %d",
            CONFIG.level, CONFIG.stage or 0))
    end
    return false
end
if CONFIG.level ~= nil then
    PCSX.addBreakpoint(ADDR.LoadLevelFromBLB, "Exec", 4, "prof:boot", apply_boot)
end

-- ---------------------------------------------------------------------------
-- Frame counting + finish
-- ---------------------------------------------------------------------------
local state = { frame = 0, finished = false, vsync = nil }

local function write_report()
    -- sort by hits desc
    table.sort(targets, function(a, b)
        return (hits[a.addr] or 0) > (hits[b.addr] or 0)
    end)
    local f = io.open(CONFIG.out, "w")
    f:write(string.format("# runtime call profile -- %d frames, list=%s\n",
        state.frame, CONFIG.list or "ALL"))
    f:write("# hits\tfunction\taddr\n")
    for _, t in ipairs(targets) do
        local h = hits[t.addr] or 0
        if h > 0 then
            f:write(string.format("%d\t%s\t0x%08X\n", h, t.name, t.addr))
        end
    end
    f:close()
end

local function finish()
    if state.finished then return end
    state.finished = true
    if state.vsync then state.vsync:remove(); state.vsync = nil end
    write_report()
    print(string.format("[profiler] %d frames -> %s", state.frame, CONFIG.out))
    if PCSX.quit then PCSX.quit(0) end
end

local function on_frame()
    state.frame = state.frame + 1
    if CONFIG.frames > 0 and state.frame >= CONFIG.frames then
        finish()
    end
end

state.vsync = PCSX.Events.createEventListener("GPU::Vsync", on_frame)
PCSX.Events.createEventListener("Quitting", function()
    if not state.finished then write_report() end
end)

print(string.format("[profiler] running for %d frames -> %s",
    CONFIG.frames, CONFIG.out))
