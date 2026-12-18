# MultiCore Power (prototype source)

C++ plugin source for the spec in `../MultiCorePower-Specification.md`. **Never compiled or run** — no SML/FactoryGame toolchain was available when written.

## What exists
- Engine-free route validation (`MulticorePathLogic`) — loop, branch, degree, box-election rules.
- `AMulticoreJunctionBox` — 16 visible terminals + 16 hidden bridges, stable names, replicated status.
- `FMulticoreCircuitAdapter` — all native link calls, each verified after the fact.
- `AMulticoreNetworkSubsystem` — server-side registry, reconcile, removal handling.
- `AMulticoreSpan`, `AMulticoreHologram`, `UMulticoreSocketComponent`.

## Next steps
1. Follow the SML setup guide, drop this folder in `Mods/`, build, fix compile errors against your pinned headers (hologram overrides and `Dismantle` signatures are the likeliest).
2. Run the **electrical experiment** (spec section 2) before any art. Set `Multicore::NumCores` to 2 for it.
3. Hologram outlet detection, reach lookup, disqualifier text, the exact length-per-cost and reach values need checking against the game. Costs: trunk 16 Cable per length unit (16x the ordinary line), junction box 200 Cable + 200 Iron Plate, Tier 2 milestone 1,000 Cable.

## Graphics / assets you need to supply (I can't make these)
- Junction box mesh (+ materials), with 16 terminal sockets in a 4x4 grid and a large trunk socket.
- Trunk jacket mesh (black, yellow end bands) for spline mesh.
- Build menu icons for box and trunk; recipes/schematic assets (made in editor).
- `WBP_MulticorePanel` UMG widget (numbered terminals, status colours plus text/icons).
- Blueprint children: BP_MulticoreJunctionBox, BP_MulticoreSpan, hologram class refs.
