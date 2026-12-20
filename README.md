<h1 align="center">HQ Quick Nav</h1>

<p align="center">
  Making GTA VI's hold-D-Pad-Down Quick Navigation actually useful on PS5 — a fast, clutter-free radial wheel for everyday essentials, car services, stores, exploration, and robberies.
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
  <a href="#controls">Controls</a> &middot;
  <a href="#tab-details--examples">Tab Details</a> &middot;
  <a href="#installation">Installation</a> &middot;
  <a href="#configuration">Configuration</a> &middot;
  <a href="#technical--troubleshooting">Technical</a>
</p>

---

## Overview

GTA VI's hold-`D-Pad Down` Quick Navigation was supposed to save you from constantly pausing to check the map — instead it mostly just shows your missions, your house, and random nearby clutter. You still end up opening the pause menu and digging through filters every time you need gas, an ATM, a spray shop, or something to do nearby.

**HQ Quick Nav** turns it into a feature you'll actually use every session. The **Quick** tab is a clean, everyday quality-of-life upgrade with just the essentials right in front of you, while the rest of the wheel changes how you explore the map — letting you spot activities, shops, vehicle spots, and robberies organically right in the world instead of living inside the pause menu.

Built to run cleanly alongside **other GTA VI PS5 mods and payloads** — including **`ps5-fg-ng`**, **`ps5-mvfg`**, **`VI-Patch`**, **`ViceTuner`**, **`LPZ-Framegen`**, **`HQ Cash Control`**, **`HQ Radio`**, mod menus, and future payloads. It allocates its own memory block dynamically (leaving **0 permanent bytes** in `eboot.bin`'s `.text` or `.bss`), chains hooks automatically (`scePadReadState`, `ForEachBlip`, `HAL::Flush`), and works with zero payload ordering.

### The 5 tabs at a glance

- **Quick** — Your clean daily view: story/safehouse icons, your last-driven ride (even stolen grey NPC cars, planes, or boats), plus the closest ATM, gym, and gas station — or an EV charger if you're driving electric. Press `✕` anytime to flip back to the game's default view.
- **Auto & Transit** — Closest Pay 'n' Spray, Mod Shop, and your car's matching specialty shop, plus nearby car washes, transit, and rentals. Press `✕` to keep Jason & Lucia's active personal cars pinned here too.
- **Stores** — Closest food, clothing, and gun shops in one spot (`Top 6 / 10 / 15` via `✕`).
- **Explore** — Closest discoveries and activities right around you, so you can actually roam the city off the pause menu (`Top 6 / 10 / 15` via `✕`).
- **Robberies** — Smart priority pick that surfaces higher-tier jobs first instead of drowning you in corner stores, always keeps your closest unlocked fence handy, and even adds the active vehicle drop-off when one's live (`Top 6 / 10 / 15` via `✕`).

Everything stays strictly limited to what you've already discovered in your save, rendered through a translucent smoked-glass radial wheel with native DualSense prompts, `360°` off-screen arrows, and saved per-tab preferences that stick across restarts.

---

## Preview

<p align="center">
  <img src="docs/demo.webp" width="100%" alt="HQ Quick Nav live PS5 demo — radial wheel filtering and native DualSense prompts">
  <br>
  <sub><b>Live Demo</b> — switching smoothly across Quick, Auto &amp; Transit, Stores, Explore, and Robberies with native DualSense prompts and 360° edge arrows</sub>
</p>

---

## Controls

All bindings activate **only while holding `D-Pad Down`** and leave normal gameplay untouched when you let go.

| Button | Action | Notes |
| :--- | :--- | :--- |
| **`D-Pad Down` *(hold)*** | Open Quick Nav | Always opens on **Quick** *(configurable)* |
| **`L2` / `R2`** | Switch filter tab | Cycles `Quick` ↔ `Auto & Transit` ↔ `Stores` ↔ `Explore` ↔ `Robberies` |
| **`✕` *(Cross)*** | Toggle mode / count | `Enhanced` ↔ `Game Default` (**Quick**) · `CARS ON/OFF` (**Auto**) · `Top 6/10/15` (**Stores/Explore/Robberies**) — *saved permanently* |
| **`Touchpad` *(click)*** | Toggle `360°` edge arrows | Keeps off-screen markers tucked at screen edges (`ON`) or only what's in view (`OFF`) — *saved permanently* |
| **`L1` / `R1`** | Cycle highlighted marker | Native GTA VI control |
| **`R3`** | Set GPS destination | Native GTA VI control — marked targets stay visible across every tab |

---

## Tab Details & Examples

Whenever you hold `D-Pad Down`, **Quick** opens first *(configurable via `always_reset_tab`)*, and any marked GPS destination or waypoint stays visible on every tab.

<details>
<summary><strong>1. Quick — Everyday essentials without the clutter</strong></summary>

<br>

- **Enhanced mode *(default)*:** Main story/safehouse icons **+** your **latest driven vehicle** *(green personal car/plane/boat or grey NPC car)* **+** the single closest **Gas Station** *(or **EV Charger** when you're driving electric — falling back to gas if none is discovered)*, **ATM**, and **Gym**.
- **Game Default mode:** Press `✕` to flip cleanly to the game's untouched Quick Nav anytime.
- *Example:* Finished a chaotic run in a random grey sedan with no cash and low fuel? Hold `D-Pad Down` — your car, the closest ATM, and the closest gas station are right there in one glance.

</details>

<details>
<summary><strong>2. Auto &amp; Transit — Car services, transit &amp; personal rides</strong></summary>

<br>

- **Always shows the 1 closest:** **Pay 'n' Spray**, **Mod Shop**, and **Specialty Mod Shop** matched to your current or last-driven vehicle class *(live Rockstar specialty tag, with a built-in fallback table)*.
- **Also shows nearby (within `300m` by default):** **Car Washes**, **Public Transit** *(Bus, Train, Ferry)*, and **Rentals**.
- **Personal cars toggle (`✕`):** Flip `CARS ON` / `CARS OFF` to keep Jason & Lucia's active out-of-garage personal vehicles visible even after driving an NPC car.
- *Example:* Wrecked your ride downtown? Hold `D-Pad Down`, tap `R2` once, and ping the closest Pay 'n' Spray — or grab the nearest train station or rental nearby.

</details>

<details>
<summary><strong>3. Stores — Food, style &amp; gear in one tap</strong></summary>

<br>

- Combines the pause map's **Food & Drinks** *(excluding gas stations, car washes, and rentals)*, **Style**, and **Ammunition & Guns**.
- Press `✕` to cycle between **`Top 6`**, **`Top 10`**, and **`Top 15`** closest stores.
- *Example:* Stocking up before a job? Tap `R2` twice for the 6 closest spots around you, or bump up to `Top 15` to see the whole block.

</details>

<details>
<summary><strong>4. Explore — Roam the world instead of the map</strong></summary>

<br>

- Combines **Exploration** *(excluding Pawn Shops)* and **Activities** *(races, shooting ranges, and more)*.
- Press `✕` to cycle between **`Top 6`**, **`Top 10`**, and **`Top 15`** closest spots.
- *Example:* Cruising a new neighborhood? Switch to **Explore**, flip `360° ON` with the Touchpad, and head toward whatever nearby landmark or activity catches your eye.

</details>

<details>
<summary><strong>5. Robberies — Priority targets, fences &amp; drop-offs</strong></summary>

<br>

- Press `✕` to cycle **`Top 6`**, **`Top 10`**, and **`Top 15`**:
  1. Guarantees ≥1 closest from each available higher tier: **Purple story/vehicle robberies**, **Yellow illegal ops**, and **Green smash 'n' grabs** *(pawn shops, jewelry stores, etc.)*.
  2. Fills remaining slots with the closest unpicked targets from those top three tiers.
  3. Falls back to **Stick-Ups** *(convenience stores)* only if higher tiers can't fill the count.
  4. Always includes the closest unlocked **Goods Fence** across all chapters (on top of the tier count).
  5. Automatically includes the closest **Vehicle Drop-Off** for `40 minutes` *(configurable)* after marking a purple vehicle robbery mission.
- *Example:* Looking for your next score? You immediately get a balanced mix of high-value jobs plus your nearest fence ready when you're done.

</details>

---

## Installation

> **Target:** Jailbroken PS5 running **GTA VI (`PPSA38500` `01.002.001`)**. Tested on firmware `12.40` (`CFI-1000A`).

1. Download **`hq-quick-nav.elf`** from the [latest release](https://github.com/Amirreza-HQ/hq-quick-nav/releases/latest).
2. Send it to your PS5 using **Payload Manager** (`http://<PS5-IP>:8084` — upload and launch) or any payload sender via **`elfldr`** on port `9021`.
3. Launch it **either before starting GTA VI or while already in-game**. It waits quietly for gameplay to initialize and brings up the wheel HUD and prompts automatically. Sending a newer `.elf` replaces the running instance cleanly without restarting the game.

*Upgrading from an older `v0.10.x` build?* `v1.0.0` automatically restores legacy hooks, clears old `.bss` slots, and migrates into its own dynamic memory block.

---

## Configuration

On first launch the payload creates **`/data/hq_quick_nav/config.txt`**. Edits reload automatically on the next refresh — no restart needed. Your per-tab `✕` and `360°` toggles are stored in **`/data/hq_quick_nav/state.txt`**.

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

## Technical & Troubleshooting

<details>
<summary><strong>Status page &amp; log files</strong></summary>

- Open **`http://<PS5-IP>:9198/`** from any browser on your local network while the payload is running to inspect attachment state, dynamically chosen `own_rva`, active tab/mode, live vehicle class & EV status, `pad_calls`, `foreach_calls`, HUD render metrics (`vp_rej` / `draws`), and session logs.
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

1. **Dynamic 64 KiB RWX own block (`src/cave/own_loader.S`):** Chains a tiny one-shot System V trampoline onto `scePadReadState` GOT for ~16 ms so the game's pad thread probes free slots (`0xE900000`–`0xEF00000`), maps a dedicated 64 KiB block via `libkernel` `mmap(MAP_FIXED|MAP_EXCL)`, and verifies execution before restoring the GOT and zeroing all temporary bytes — leaving **0 permanent bytes** in `eboot.bin`'s `.text` or `.bss`.
2. **Resilient multi-mod hook chaining (`src/cave/pad_hook.S`, `src/main.c`):** Chains cleanly on `scePadReadState` GOT (with cold-boot lazy-stub rejection and a live watchdog), `ForEachBlip` (`0x090DB83D`), and `HAL::Flush` (`0x00913490`), preserving any underlying hooks across ABI upgrades.
3. **Clean Quick Nav blip filtering (`src/cave/qnav_hook.S`):** Intercepts Quick Nav layer `0xC06E0B70` with a 416-byte bitset while always preserving marked destinations and waypoints, skipping the player blip (`0x9671E988`) and internal `p68 == NULL` blips (returning `0` so iteration continues cleanly), and restoring vanilla struct fields untouched.
4. **Native GPU radial HUD (`src/cave/render_hook.S`, `src/ui/hq_ui.c`, `src/ui/hud_draw.c`):** Strict `grc_ctx` viewport/scissor checks with render-thread epoch deduplication (`1.00×` draw per frame), native `RawImage` upload for static `1024×1024` textures, a 125 Hz spring-physics thread, and an async `512×512` hub worker.
5. **DualSense GXT2 prompt patching (`src/main.c`):** Updates the verified `"Markers"` text objects only while holding `D-Pad Down` and restores original string pointers immediately on release or exit.

</details>

---

## License

Released under the [MIT License](LICENSE) — developed by [Amirreza](https://github.com/Amirreza-HQ).
