# HQ Quick Nav (`v0.3.0`)

Live 3D Quick Navigation (`Hold D-Pad Down`) filter & proximity mod for GTA VI (`PPSA38500` `01.002.001`) on jailbroken PS5.

## Tabs (while holding `D-Pad Down` + `L2` / `R2`)
0. **`Vanilla`** — Default game Quick Nav.
1. **`Quick + Vanilla`** *(default startup tab)* — Overlay ON TOP of vanilla Quick Nav (keeps all vanilla icons untouched) adding the 1 closest **Gas Station** *(or **EV Charger** when driving/last drove an electric vehicle)*, **ATM**, and **Gym**.
2. **`Auto & Transit`** — 1 closest **Pay 'n' Spray**, **Mod Shop**, and **Specialty Mod Shop** matching your current/last-driven vehicle (deduplicated if they match) + **Car Washes**, **Public Transit** (Bus, Train, Ferry), and **Rentals** within `auto_nearby_radius_m` (default `300m`).
3. **`Utilities`** — Mirrors Pause Map Food & Drinks (minus gas/car wash/rentals), Style, and Ammunition & Guns. Top `N` closest via `Triangle` (`6 / 10 / 15`).
4. **`Exploration`** — Mirrors Pause Map Exploration (minus Pawn Shops) + Activities. Top `N` closest via `Triangle` (`6 / 10 / 15`).
5. **`Robberies`** — Priority Top `N` via `Triangle` (`6 / 10 / 15`): guarantees ≥1 closest **Tier A (Purple)**, **Tier B (Yellow Illegal Ops)**, and **Tier C (Green Smash 'n' Grab)**, fills remaining with closest A+B+C, falls back to **Tier D (Stick-Ups)** only if A+B+C cannot fill `N`. Always adds the closest **Goods Fence**, plus the closest **Vehicle Drop-Off** for `veh_dropoff_window_min` (default `40` min) after marking a purple vehicle robbery mission.

## Controls (while holding `D-Pad Down`)
- **`L2` / `R2`**: Cycle tabs
- **`Triangle`**: Cycle count tier (`6 / 10 / 15`) on `Utilities`, `Exploration`, and `Robberies`
- **`Cross`**: Toggle 360° edge arrows (`ON` / `OFF`)
- **`L1` / `R1`**: Cycle markers (vanilla)
- **`R3`**: Set GPS destination (vanilla — marked destinations & waypoints always stay visible across all tabs)

## Configuration & Logs
- Config (auto-reloads on save, v3 auto-migrates older files to `config.v2.bak`): `/data/hq_quick_nav/config.txt`
  - Every threshold (`default_tab`, `tier_counts`, `auto_nearby_radius_m`, `veh_dropoff_window_min`), every tab's include/exclude rule list (named tokens or raw `cat:0x...`/`style:0x...`/`tag:0x...`), and `ev_models` / `gas_models` overrides are editable in `config.txt`.
- Status / log HTTP endpoint: `http://<PS5_IP>:9198/`
- Logs: `/data/hq_quick_nav.log` (previous run: `/data/hq_quick_nav.prev.log`)
