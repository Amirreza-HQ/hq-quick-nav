# HQ Quick Nav (`v0.2.0`)

Live 3D Quick Navigation (`Hold D-Pad Down`) filter & proximity mod for GTA VI (`PPSA38500` `01.002.001`) on jailbroken PS5.

## Controls (while holding `D-Pad Down`)
- **`L2` / `R2`**: Cycle filter preset (7 presets: `Vanilla`, `All Nearby`, `ATM & Gas`, `Robberies & Heists`, `Shops & Auto`, `Food & Stores`, `Activities & Garages`)
- **`Triangle`**: Cycle range tier (`Closest` -> `600m` -> `1500m`)
  - **`Closest`**: 1 closest location of each unique icon type in the active filter (within `range_max_m`)
  - **`600m` / `1500m`**: Configurable near/max radii (`range_near_m` / `range_max_m` in `config.txt`)
- **`Cross`**: Toggle 360-degree edge arrows (`ON` / `OFF`)
- **`L1` / `R1`**: Cycle markers (vanilla)
- **`R3`**: Set GPS destination (vanilla — marked destinations & waypoints always stay visible across all filters)

## Behavior
- Filtering is gated directly on `QuickNav.state == 4` on the game thread so releasing `D-Pad Down` hides filtered markers instantly with zero lingering icons.
- Marked GPS destinations and waypoints always stay visible in every filter without using your marker cap.

## Configuration & Logs
- Config (auto-reloads on save): `/data/hq_quick_nav/config.txt`
- Status / log HTTP endpoint: `http://<PS5_IP>:9198/`
- Logs: `/data/hq_quick_nav.log` (previous run: `/data/hq_quick_nav.prev.log`)
