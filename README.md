# HQ Quick Nav (`v0.4.1`)

Live 3D Quick Navigation (`Hold D-Pad Down`) filter & proximity mod for GTA VI (`PPSA38500` `01.002.001`) on jailbroken PS5.

## Tabs (while holding `D-Pad Down` + `L2` / `R2`)
0. **`Quick + Vanilla`** *(always opens first when holding `D-Pad Down`, configurable via `always_reset_tab`)* — **`✕`** toggles between:
   - **`Quick`** *(default)* — Clean view showing ONLY main icons (story missions, safehouses, personal/tracked cars — custom map pins are off by default and can be added to any tab with the `map_markers` token in `config.txt`) **+** 1 closest **Gas Station** *(or **EV Charger** for electric vehicles)*, **ATM**, and **Gym** (no random dim/bright nearby clutter!).
   - **`Vanilla`** — Pure untouched game Quick Nav (no quick items).
1. **`Auto & Transit`** — 1 closest **Pay 'n' Spray**, **Mod Shop**, and **Specialty Mod Shop** (using Rockstar's live blue specialty badge `0x392D5F64`, falling back to `veh_db.h`), plus **Car Washes**, **Public Transit** (Bus, Train, Ferry), and **Rentals** within `auto_nearby_radius_m` (default `300m`).
2. **`Utilities`** — Pause Map Food & Drinks (minus gas/car wash/rentals), Style, and Ammunition & Guns. **`✕`** cycles **`Top 6 / 10 / 15`**.
3. **`Exploration`** — Pause Map Exploration (minus Pawn Shops) + Activities. **`✕`** cycles **`Top 6 / 10 / 15`**.
4. **`Robberies`** — Priority **`Top 6 / 10 / 15`** via **`✕`**: guarantees ≥1 closest **Tier A (Purple)**, **Tier B (Yellow Illegal Ops)**, and **Tier C (Green Smash 'n' Grab)**, fills remaining with closest A+B+C, falls back to **Tier D (Stick-Ups)** only if needed. Always includes the closest **Goods Fence** (all unlocked fences across all chapters), plus the closest **Vehicle Drop-Off** for `veh_dropoff_window_min` (default `40` min) after marking a purple vehicle robbery mission.

## Controls (while holding `D-Pad Down`)
- **`L2` / `R2`**: Cycle tabs
- **`✕` (Cross)**: Cycle tier (`Quick <-> Vanilla` on Tab 0; `Top 6 / 10 / 15` on Tabs 2–4) — **saved permanently across restarts**
- **`Touchpad` (Click)**: Toggle 360° edge arrows (`ON` / `OFF`) — **saved permanently across restarts**
- **`△` (Triangle)**: Free / unmasked
- **`L1` / `R1`**: Cycle markers (vanilla)
- **`R3`**: Set GPS destination (vanilla — marked destinations & waypoints always stay visible across all tabs)

## Configuration, State & Logs
- Config (auto-reloads on save, migrates old config to `config.v3.bak`): `/data/hq_quick_nav/config.txt`
- Persistent tier & 360° choices: `/data/hq_quick_nav/state.txt`
- Status / log HTTP endpoint: `http://<PS5_IP>:9198/`
- Logs: `/data/hq_quick_nav.log` (previous run: `/data/hq_quick_nav.prev.log`)
