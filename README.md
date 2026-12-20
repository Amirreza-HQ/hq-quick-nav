<h1 align="center">HQ Quick Nav</h1>

<p align="center">
  A complete rework of GTA VI's hold-D-Pad-Down Quick Navigation on PS5 — an interactive radial filter wheel with smart proximity categories, EV &amp; vehicle tracking, and native DualSense prompts.
</p>

<p align="center">
  <a href="https://github.com/Amirreza-HQ/hq-quick-nav/releases/latest"><img src="https://img.shields.io/github/v/release/Amirreza-HQ/hq-quick-nav?style=for-the-badge&color=1f6feb&label=Download" alt="Download Latest Release"></a>
  <img src="https://img.shields.io/badge/PS5-GTA%20VI%20PPSA38500-6e40c9?style=for-the-badge" alt="PS5 GTA VI PPSA38500">
  <img src="https://img.shields.io/badge/Update-01.002.001-2ea043?style=for-the-badge" alt="Update 01.002.001">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-30363D?style=for-the-badge" alt="MIT License"></a>
</p>

<p align="center">
  <a href="#overview">Overview</a> &middot;
  <a href="#preview">Preview</a> &middot;
  <a href="#the-5-filter-tabs">Filter Tabs</a> &middot;
  <a href="#controls">Controls</a> &middot;
  <a href="#installation">Installation</a> &middot;
  <a href="#configuration">Configuration</a> &middot;
  <a href="#compatibility">Compatibility</a> &middot;
  <a href="#technical--troubleshooting">Technical</a>
</p>

---

## Overview

In the base game, holding `D-Pad Down` opens Quick Navigation so you can glance around and set a waypoint without pausing — yet it only highlights your story missions, safehouses, and nearby random clutter. Want the closest ATM, gas station, EV charger, pay 'n' spray, gun shop, pawn shop, or activity? You're sent straight back to the pause map, digging through menus every few minutes.

**HQ Quick Nav** turns that hold-Down slow-motion overlay into a fast, living-world radar designed to keep you exploring instead of opening the map:

- **Five purpose-built radial tabs:** Switch smoothly between **Quick**, **Auto & Transit**, **Stores**, **Explore**, and **Robberies** while holding `D-Pad Down` — without leaving gameplay.
- **Smart electric vehicle detection:** Driving (or last drove) an electric car? **Quick** automatically swaps the nearest **Gas Station** for the nearest **EV Charger** and lights up an `EV` badge on the wheel (falling back to a gas station if no charger is discovered yet).
- **Live specialty mod shop matching:** **Auto & Transit** detects Rockstar's live specialty mod shop badge for your current vehicle class alongside the nearest standard Mod Shop and Pay 'n' Spray.
- **Complete vehicle tracking:** **Quick** tracks your **latest driven vehicle** — whether it's Jason or Lucia's active green personal vehicle, a grey NPC car you just drove, or even a green plane/boat/helicopter. On **Auto & Transit**, press `✕` to toggle Jason & Lucia's active out-of-garage personal cars `ON` or `OFF` anytime.
- **Only shows what you've discovered:** Never spoils hidden or undiscovered map locations — every category dynamically pulls from the blips unlocked in your current save across all chapters.
- **Native-feeling smoked-glass HUD:** Built with a standalone GPU-rendered 1024×1024 translucent radial wheel (`HQ UI`), critically-damped spring animations, crisp vector icons, and native bottom-right DualSense button prompts. Exact `1×` render-pass deduplication keeps it rock-solid with zero flashing or double-blending.
- **Persistent preferences & hot-reload:** Per-tab mode tiers (`Enhanced`/`Game Default`, `Cars ON/OFF`, `Top 6/10/15`) and `360°` edge arrows save automatically across PS5 restarts. Send it before or during gameplay — updating to a newer `.elf` hands over cleanly without restarting GTA VI.
- **Zero `.text` / `.bss` footprint:** Runs inside its own dedicated 64 KiB RWX memory block (`0xE900000`), designed from the ground up to coexist cleanly alongside **`VI-Patch`**, **`ps5-mvfg`**, **`HQ Cash Control`**, **`HQ Radio`**, **`ViceTuner`**, **`LPZ-Framegen`**, and more.

---

## Preview

> *Gameplay demo clip and live PS5 screenshots coming shortly!*

In the meantime, each tagged release on the [Releases page](https://github.com/Amirreza-HQ/hq-quick-nav/releases/latest) includes rendered previews of the 1024×1024 translucent smoked-glass radial wheel (`wheel_quick`, `wheel_auto`, `wheel_stores`, `wheel_explore`, and `wheel_robberies`).

---

## The 5 Filter Tabs

Whenever you hold `D-Pad Down`, **Quick** always opens first *(configurable via `always_reset_tab`)*, and any **marked GPS destination or waypoint** stays visible across every tab.

### 1. **Quick** *(Vice Pink)*
Your clutter-free everyday hub — removes noisy dim/bright background icons and surfaces only what you actually need right now.
- **Enhanced mode *(default)*:** Main story/safehouse icons **+** your **latest driven vehicle** *(green personal car/plane/boat or grey NPC car)* **+** the single closest **Gas Station** *(or **EV Charger** when driving an electric vehicle!)*, **ATM**, and **Gym**.
- **Game Default mode:** Press `✕` on **Quick** to flip cleanly to the game's untouched default Quick Nav behavior anytime.
- *Example:* You just wrapped up a shootout in a stolen grey sedan with low cash and low fuel — hold `D-Pad Down` and immediately ping the nearest ATM, gas station, and see exactly where your car is parked.

### 2. **Auto & Transit** *(Electric Cyan)*
Everything for your ride and getting across the map without opening menus.
- **Always shows the 1 closest:** **Pay 'n' Spray**, **Mod Shop**, and **Specialty Mod Shop** matched to your current or last-driven vehicle class *(via Rockstar's live blue specialty tag, with a built-in fallback table)*.
- **Also shows nearby (within `300m` by default):** **Car Washes**, **Public Transit** *(Bus, Train, Ferry)*, and **Rentals**.
- **Personal cars toggle (`✕`):** Toggle `CARS ON` / `CARS OFF` to keep Jason & Lucia's active out-of-garage green personal vehicles visible even if you've been driving an NPC car.
- *Example:* Wrecked your car downtown? Hold `D-Pad Down`, tap `R2` once, and mark the closest Pay 'n' Spray — or see if a train station or rental spot is within a quick walk.

### 3. **Stores** *(Emerald Mint)*
All everyday shopping & gear in one clean list — combines the pause map's **Food & Drinks** *(excluding gas stations, car washes, and rentals)*, **Style**, and **Ammunition & Guns**.
- Press `✕` to cycle between **`Top 6`**, **`Top 10`**, and **`Top 15`** closest stores.
- *Example:* Need ammo and a quick bite before a heist? Tap `R2` twice to scan the 6 closest spots around you, or bump to `Top 15` to plan a loop across the neighborhood.

### 4. **Explore** *(Warm Gold)*
Turns holding `D-Pad Down` into an organic discovery compass — combines **Exploration** *(excluding Pawn Shops)* and **Activities** *(races, shooting ranges, and more)*.
- Press `✕` to cycle between **`Top 6`**, **`Top 10`**, and **`Top 15`** closest spots.
- *Example:* Cruising a new district with nothing specific planned? Hold `D-Pad Down`, switch to **Explore**, turn `360° ON` with the Touchpad, and follow whatever nearby activity or landmark catches your eye.

### 5. **Robberies** *(Crimson Coral)*
Smart priority scoring instead of drowning you in corner-store stick-ups — press `✕` to cycle **`Top 6`**, **`Top 10`**, and **`Top 15`**:
1. **Guarantees ≥1 closest** from each available higher tier: **Purple story/vehicle robberies**, **Yellow illegal ops**, and **Green smash 'n' grabs** *(pawn shops, jewelry stores, etc.)*.
2. **Fills remaining slots** with the closest unpicked targets from those top three tiers.
3. **Falls back to Stick-Ups** *(convenience stores)* **only** if you haven't discovered enough higher-tier jobs to fill the count.
4. **Always includes the closest Goods Fence** *(works universally with all fences you unlock across every chapter, on top of the tier count)*.
5. **Vehicle Drop-Off:** Automatically adds the closest **Vehicle Drop-Off** for `40 minutes` *(configurable)* after you mark a purple vehicle robbery mission.
- *Example:* Looking for your next score? Switch to **Robberies** — you instantly get a balanced mix of high-value jobs nearby plus your nearest fence ready to offload loot when you're done.

---

## Controls

All controls activate **only while holding `D-Pad Down`** and leave normal gameplay untouched the moment you let go.

| Button | Action | Notes |
| :--- | :--- | :--- |
| **`D-Pad Down` *(hold)*** | Open Quick Nav | Always opens on **Quick** *(configurable)* |
| **`L2` / `R2`** | Switch filter tab | Cycles `Quick` ↔ `Auto & Transit` ↔ `Stores` ↔ `Explore` ↔ `Robberies` |
| **`✕` *(Cross)*** | Toggle mode / count | `Enhanced` ↔ `Game Default` (**Quick**) · `CARS ON/OFF` (**Auto**) · `Top 6/10/15` (**Stores/Explore/Robberies**) — *saved permanently* |
| **`Touchpad` *(click)*** | Toggle `360°` edge arrows | `ON` keeps off-screen markers tucked at screen edges; `OFF` shows only what's in view — *saved permanently* |
| **`L1` / `R1`** | Cycle highlighted marker | Native GTA VI control |
| **`R3`** | Set GPS destination | Native GTA VI control — marked targets remain visible across all tabs |

---

## Installation

> **Target:** Jailbroken PS5 running **GTA VI (`PPSA38500` `01.002.001`)**. Tested on firmware `12.40` (`CFI-1000A`).

1. Download **`hq-quick-nav.elf`** from the [latest release](https://github.com/Amirreza-HQ/hq-quick-nav/releases/latest).
2. Send it to your PS5 using **Payload Manager** (`http://<PS5-IP>:8084` — upload and launch) or any payload sender via **`elfldr`** on port `9021`.
3. Launch it **either before starting GTA VI or while already in-game**. It waits quietly for gameplay to initialize and automatically starts the wheel HUD and native prompts. Sending a newer `.elf` replaces the running instance cleanly with zero game restart required.

---

## Configuration

On first launch the payload creates **`/data/hq_quick_nav/config.txt`**. Edits reload automatically the next time Quick Nav refreshes — no restart needed. Your per-tab `✕` and `360°` toggles are stored separately in **`/data/hq_quick_nav/state.txt`**.

```ini
# HQ Quick Nav v1.0.0 configuration (auto-reloads on save)
config_version=7
default_tab=0
always_reset_tab=1
tier_counts=6,10,15
auto_nearby_radius_m=300
veh_dropoff_window_min=40
show_prompts=1
hud=1
ui_pos=bottom_left
toast=0

# Tab 0: Quick (X toggles Enhanced <-> Game Default)
quick_main_inc=main_icons,last_veh
quick_inc=gas,ev,atm,gym
quick_exc=none

# Tab 1: Auto & Transit (1 closest each + nearby within auto_nearby_radius_m; X toggles personal cars)
auto_closest_inc=pay_n_spray,mod_shop,specialty_mod
auto_nearby_inc=car_wash,transit,rental
auto_cars_inc=personal_cars
auto_exc=none

# Tab 2: Stores (Food, Style & Guns — Top N closest)
util_inc=food,style,guns
util_exc=gas,car_wash,rental

# Tab 3: Explore (Exploration & Activities — Top N closest)
expl_inc=exploration,activities
expl_exc=pawn,atm,ev

# Tab 4: Robberies (Tier A/B/C >=1 each, fill A+B+C, Tier D fallback, always fences)
rob_tier_a=rob_purple
rob_tier_b=illegal_ops
rob_tier_c=smash_grab
rob_tier_d=stickups
rob_always=goods_fence
rob_veh_dropoff=veh_dropoff
rob_exc=none

# Optional vehicle model hash overrides (comma-separated 0xXXXXXXXX)
ev_models=none
gas_models=none
```

<details>
<summary><strong>Available rule tokens &amp; customization tips</strong></summary>

<br>

- **Named rule tokens:** `main_icons`, `map_markers`, `last_veh`, `personal_cars`, `gas`, `ev`, `atm`, `gym`, `pay_n_spray`, `mod_shop`, `specialty_mod`, `car_wash`, `transit`, `rental`, `food`, `style`, `guns`, `exploration`, `activities`, `pawn`, `jewelry`, `smash_grab`, `illegal_ops`, `rob_purple`, `rob_purple_veh`, `stickups`, `goods_fence`, `veh_dropoff`
- **Raw hex filters:** Add any category, style, or tag directly using `cat:0xXXXXXXXX`, `style:0xXXXXXXXX`, or `tag:0xXXXXXXXX`.
- **Custom map pins:** Off by default on **Quick** to keep it clean — add `map_markers` to any tab's `*_inc` list (e.g. `quick_main_inc=main_icons,last_veh,map_markers`) if you want your custom pins included there.
- **Wheel position (`ui_pos`):** Supports `bottom_left` *(default)*, `top_left`, `top_right`, or `bottom_right`.
- **System toast fallback (`toast`):** Leave `0` for the clean GPU wheel HUD, or set `1` if you also want PS5 popup notifications when switching tabs.

</details>

---

## Compatibility

HQ Quick Nav `v1.0.0` is built to run peacefully alongside the rest of the PS5 GTA VI modding ecosystem:

| Mod / Payload | Compatibility | Notes |
| :--- | :---: | :--- |
| **`VI-Patch`** | ✅ Compatible | Zero `.text`/`.bss` overlap — `VI-Patch` uses `0xE800000`, HQ Quick Nav uses `0xE900000` |
| **`ps5-mvfg`** | ✅ Compatible | Automatically detects & waits for `ps5-mvfg` init before chaining `scePadReadState` |
| **`HQ Cash Control`** | ✅ Compatible | Separate ports (`:9198`/`:9199` vs `:9196`/`:9197`), separate GXT2 prompt slots |
| **`HQ Radio`** | ✅ Compatible | Zero shared hooks, memory blocks, or ports |
| **`ViceTuner` / `LPZ-Framegen` / `vice-mod-menu-ps5`** | ✅ Compatible | Zero permanent bytes left inside the crowded `0x8F69300..0x8F6C000` `.text` cave tail |

*Upgrading from an older `v0.10.x` build?* HQ Quick Nav `v1.0.0` automatically detects legacy `.bss` hooks via its magic signature, restores them cleanly, clears old slots, and migrates to `0xE900000`.

---

## Technical & Troubleshooting

<details>
<summary><strong>Status page &amp; log files</strong></summary>

- Open **`http://<PS5-IP>:9198/`** from any browser on your local network while the payload is running to inspect attachment state, `own_rva=0xE900000`, active tab/mode, live vehicle class & EV status, `pad_calls`, `foreach_calls`, HUD render metrics (`vp_rej` / `draws`), and session logs.
- Logs are written to **`/data/hq_quick_nav.log`**, with the previous run rotated to **`/data/hq_quick_nav.prev.log`**.

</details>

<details>
<summary><strong>Building from source</strong></summary>

Host unit tests, live x86-64 hook tests, and HUD preview rendering run locally with `clang` or `gcc` and `python3`. Cross-compiling the PS5 payload requires [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) (`v0.50`).

```bash
make test
make preview

export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
make
```

</details>

<details>
<summary><strong>Under the hood</strong></summary>

1. **Dedicated 64 KiB RWX own block (`src/cave/own_loader.S`, `0xE900000`):** Chains a tiny one-shot System V trampoline onto `scePadReadState` GOT for ~16 ms so the game's own pad thread maps `0xE900000..0xE910000` via `libkernel` `mmap(MAP_FIXED|MAP_EXCL)` and runs a 6-byte exec verification stub. Restores GOT and zeroes all temporary bytes immediately, leaving **0 permanent bytes** in `eboot.bin`'s `.text` or `.bss`.
2. **Self-healing GOT chaining (`src/cave/pad_hook.S`):** Waits for resolved `.sprx` or valid cave/own-block pointers (ignoring unresolved PLT lazy-binding stubs) and runs a live watchdog in case `rtld` refreshes the GOT slot during cold boot.
3. **Quick Nav blip interception (`src/cave/qnav_hook.S`):** Hooks `0x090DB83D` (`ForEachBlip` Quick Nav layer) to swap in the live 416-byte bitset while preserving marked destinations, waypoints, and vanilla struct fields on restore.
4. **Native GPU radial HUD (`src/cave/render_hook.S`, `src/ui/hq_ui.c`, `src/ui/hud_draw.c`):** Hooks `HAL::Flush` (`0x00913490`) with strict viewport/scissor checks on `grc_ctx` and render-thread epoch deduplication (`1.00×` draw per frame). Static `1024×1024` wheel/atlas textures upload natively via `RawImage`, while a 125 Hz spring-physics thread and async `512×512` hub worker keep tab switching lag-free.
5. **DualSense GXT2 prompt patching (`src/main.c`):** Updates the verified `"Markers"` text objects only while holding `D-Pad Down` and restores original string pointers immediately on release or exit.

</details>

---

## License

Released under the [MIT License](LICENSE) — developed by [Amirreza](https://github.com/Amirreza-HQ).
