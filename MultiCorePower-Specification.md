# MultiCore Power — technical development specification

Satisfactory mod · Design 1.0 · 17 December 2026 · Ready for a two-core prototype

## 1. Player experience

Run up to 16 independent electrical circuits through one thick cable. Place identical junction boxes at both ends, connect ordinary lines to numbered terminals, then draw a multicore cable between the boxes. Click existing wall outlets along the way to extend the run. Terminal 07 always reaches 07, even if the far box is rotated or installed first. Either end can supply power.

A useful first installation is a switch room feeding separate production floors. Opening switch 03 should stop floor 03 while floors 01 and 02 keep running. If a player joins circuits elsewhere, the game’s normal grid behaviour applies. The cable provides no generation, storage, automatic switching or protection against external cross-connections.

### Proposed defaults for the first release

| Element | Behaviour |
|---|---|
| Junction box | One large trunk socket and 16 labelled vanilla terminals in four rows. Number left to right, top to bottom when facing the panel. One ordinary wire per terminal. |
| Trunk | One continuous black jacket per span, yellow bands near ends, initial diameter four times the ordinary wire. Keep the hit target and placement preview aligned with the sagging mesh. |
| Wall outlet | Existing outlet serves as a support. One incoming and one outgoing trunk span can share it. Ordinary lines remain available on their own circuit. No separate adapter purchase. |
| Distance | Apply the ordinary power-line reach separately to each span. A long route can exceed the single-span limit. |
| Topology | One unbranched path between two distinct boxes. No splitters, loops, remapping or tiers in v1. |
| Construction | Place and pay for each span separately. An unfinished route stays in the world and carries no power. Allow building from either end and repairing a gap. |
| Cost | For playtesting, charge 16 times the ordinary cable quantity for the same span. Show the quote before placement. Tune box recipe, unlock and cost after the prototype. |

## 2. Electrical design

**Keep the route geometry separate from the power circuit.** A completed path has one electrical bridge per core, regardless of how many outlets it passes. An intermediate outlet never participates electrically. Adding ordinary wires to a support cannot energise a trunk.

The public FactoryGame headers in the SML repository declare that a hidden connection requires at least one hidden endpoint. An ordinary wire cannot attach directly to a hidden component. Keep all player-facing terminals visible and give each box a bank of private hidden power components with stable names. Only one box supplies the active bridge bank per completed route. Choose the box with the lower persistent ID so construction order and reload order have no effect.

For core 07 the complete path is **visible A07 → hidden bridge 07 on the elected box → visible B07**. Use two hidden links. Never share a bridge across core numbers. A full route uses 16 active bridges and 32 links. An unused pair can remain bridged so a player can connect either side later. Derive occupancy from ordinary wires.

The headers establish the API and endpoint rule. They do not prove that a hidden component will join two visible terminals on separate actors across arbitrary distances in every game build. Prove this before creating production assets. If that fails, test a chain of distinct hidden components along supports, one per core per support. A further fallback is a set of native wire actors with rendering and individual dismantling suppressed. Verify connection limits, reach, save behaviour and refunds before adopting that approach.

### First engineering experiment

1. Follow the [SML setup guide](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/index.html). Record the game build, SML revision, matching Unreal version and compiler. Create a C++ plugin named MultiCorePower. Package an empty build with Alpakit and confirm it loads.
2. Create a temporary buildable with two separated visible power sockets and two hidden power components. Use stable component names such as Terminal01 and Bridge01. Call SetIsHidden(true) on bridges during setup. Confirm vanilla wire targeting can select each visible terminal independently.
3. Place two boxes. On the server, select one bridge per core and add its two links after the components register. Inspect both ends after each call. Verify whether one call populates both adjacency lists. Avoid duplicate reciprocal calls.
4. Feed only A01. Check that a real load on B01 runs, B02 stays dead, and A01 still accepts its ordinary line. Feed B02 independently and run a load on A02. Overload only grid 01 and verify grid 02 keeps running.
5. Remove the bridge links, reconnect, save, reload and repeat across a distance greater than a normal span. Record circuit membership, wire counts, fuse states and hidden neighbours. Stop here if independence or disconnection fails.

## 3. Implementation structure

Keep native circuit operations, route validation and persistence in C++. Use Blueprint children for meshes, terminal positions, materials, placement feedback and the inspection widget. All names below are proposed plugin types.

| Type | Responsibility |
|---|---|
| AMulticoreJunctionBox | AFGBuildable subclass owning indexed terminal and bridge components, a trunk snap point, stable ID and panel display. |
| UMulticoreSocketComponent | Trunk-only snap target. Report anchor identity, attachment transform and remaining span capacity. |
| AMulticoreSpan | One paid buildable per segment. Store ID, two anchor references, attachment keys and refundable cost. Render a spline between resolved transforms. |
| AMulticoreHologram | Preview the next span, show cost and invalid reasons, send selected anchors through the supported construction flow. |
| FMulticoreAnchor | Reference a box or vanilla outlet plus a stable attachment key. Resolve world position from the owner. Never identify an outlet by coordinates alone. |
| AMulticoreNetworkSubsystem | Server-side registry of spans and adjacency. Find affected paths, reconcile bridges and handle support removal. |
| FMulticoreCircuitAdapter | Isolate version-specific calls to query, add and remove native links. Record failures with route and core identifiers. |
| WBP_MulticorePanel | Show numbered terminals, ordinary wire presence, destination and circuit state. Use text or icons alongside colours. |

### Circuit adapter contract

The following is pseudocode. EnsureLink, HasLink and RemoveOwnedLink are plugin helpers. Use the native HasHiddenConnection, AddHiddenConnection and RemoveHiddenConnection methods behind them. Adding and removing return void, so check the resulting topology.

```text
Reconcile(path):
    desired = empty set
    if path is complete and valid:
        A, B = endpoints sorted by persistent ID
        for i in 0 .. 15:
            H = A.Bridge[i]
            desired.add(H, A.Terminal[i])
            desired.add(H, B.Terminal[i])

    actual = links found on private bridges of affected boxes
    remove obsolete owned links before making any new connections
    if any obsolete link remains:
        flag fault and abort
    for link in desired:
        if missing, add once and verify
        if verification fails:
            remove all owned links for this path
            verify isolation, flag fault and abort
    publish resulting route state
```

Reconcile both old and new endpoint sets after edits. Never clear every connection on a visible socket. If cleanup fails, show an electrical fault and log the remaining pairs. Never claim the path is isolated until verified. Keep the two-core experiment configurable, then use a fixed 16-core production layout with UI numbers 01–16 mapped to indices 0–15.

## 4. Placement, routing and dismantling

- In multicore build mode, snap only to a trunk socket or a supported vanilla outlet. Preserve the outlet's ordinary placement behaviour in normal wire mode. Use a small offset for the thick jacket to avoid clipping existing cables.
- Index spans by both anchors. A box accepts one span and an outlet accepts two. Reject identical anchors, duplicate spans, full sockets, cycles, unsupported targets and excessive reach. Validate both ends again at construction time.
- Treat single and double wall outlets as separate compatibility tests. For a double outlet, map both faces to one support with two physical snap positions and two total spans. Enable this only after verifying how the game represents the faces.
- Walk the affected connected component after each edit. A valid complete path has exactly two boxes, each of degree one, and every intermediate support has degree two. An incomplete route displays “Open end”. Invalid data stays disconnected.
- Removing a middle span disconnects every core immediately. Preserve the two unfinished halves. Removing a box or outlet disconnects the old path before releasing affected references and dismantles only incident trunk spans. Use normal game handling for ordinary lines.
- Preview dependent removals and refund each paid span exactly once through the standard construction system. Hidden links and supports created internally have no independent refund. Test mass dismantling and outlet upgrades explicitly.
- Recompute topology on edits and restoration. Avoid scanning every box every frame. Rebuild spline geometry only when a span or attachment changes.

## 5. Multiplayer and saved games

**The server decides connectivity.** Clients render the placement preview. Submit anchor references and snap keys through the game's construction workflow. Revalidate permissions, reach, cost, inventory, live actors and socket occupancy on the server. Serialise conflicting edits so only one request can claim the last socket. Reject stale requests without charging the player.

Replicate span endpoints, attachment keys and authoritative route status. Provide a compact per-core state for inspection if native power state is unavailable on clients. Refresh on circuit changes or while a panel is open. A late joiner must be able to reconstruct the jacket and status from current state. Never create electrical links on a client.

| Persist | Rebuild or derive |
|---|---|
| Schema version, stable box and span IDs, endpoint actor references and attachment keys, paid recipe data as needed by the buildable | Adjacency, route membership, elected bridge bank, spline geometry and status display |
| Native saved component links through the game's save lifecycle | Desired links from validated routes, compared with restored native links |

The circuit header marks hidden neighbours SaveGame. Treat existing links as potentially restored. Wait for save restoration and component registration before reconciling. Do not remove links just because a client loses relevancy or an actor is temporarily unloaded. On authoritative restoration, distinguish pending references from confirmed missing actors. Quarantine orphan spans, detach stale owned links and allow manual removal. Never auto-connect to the nearest replacement outlet.

Keep component names stable across releases. Version migrations should preserve numbering and refuse ambiguous remaps. Test with a copied save before upgrading. Log schema version, affected IDs, core number and reason on failure.

## 6. Inspection and usability

Show destination, span count and route state when aiming at a trunk. On the panel, display local and remote ordinary-wire presence separately from energisation. A terminal with no local wire can still be live from the other end. Derive power from the native circuit. Only display “Tripped” if a fuse indication is available. A dead line alone is insufficient evidence of a trip.

| Display | Meaning |
|---|---|
| Grey / unused | Neither end has an ordinary line and the core is unpowered |
| Amber / idle | Wired without power and no confirmed trip |
| Green / live | Energised, including from the far end |
| Red / tripped | Confirmed native fuse trip |
| Open / fault banner | Trunk incomplete or reconciliation failed. Keep local power visible independently. |

## 7. Acceptance tests

Use isolated generators and loads with no external cross-ties unless specified. Record build versions, server logs, expected and observed results. These tests are planned and have not been run.

| ID | Exercise | Pass condition |
|---|---|---|
| 01 | Power A01 only, then reverse the feed on core 02 | Only the matching remote loads run in both directions. |
| 02 | Energise one core at a time for all 16, with the far box rotated | All 16 matching checks pass and all 240 off-diagonal checks remain dark. |
| 03 | Run 16 independent feeds together and overload 06 | Only 06 trips. Resetting it restores 06 without disturbing the other 15. |
| 04 | Use only 01 and 16, then add 08 | Existing circuits keep working with no rebuilding or renumbering. |
| 05 | Route across three outlets with total length beyond one span | All legal spans work. A single overlong span is rejected without charge. |
| 06 | Supply a support outlet from a separate generator and trip it | Trunk remains independent. Removing trunk power cannot energise the outlet. |
| 07 | Cut a middle span and repair it | All remote-only loads stop, both halves remain, and reconnecting restores correct mapping exactly once. |
| 08 | Remove a box, remove a support, then repeat using mass dismantle | No stale powered path, no orphan private links and no duplicate refunds. |
| 09 | Attempt a loop, duplicate, third outlet span and second box span | Each invalid placement shows a reason and consumes no materials. |
| 10 | Save complete, partial and tripped routes. Reload each three times | Topology, numbering and native fuse behaviour match controls. Link counts never grow. |
| 11 | Two clients simultaneously claim one free socket | Exactly one span and one charge. Both clients converge to the server state. |
| 12 | Dedicated server restart, late join and client reconnect | Geometry and power state agree across all peers with no duplicate actors. |
| 13 | Force failure while adding core 09 and restore a missing support reference scenario | No partial live trunk after successful cleanup. Any remaining links produce a visible fault and diagnostic log. |
| 14 | Place an external link between 01 and 02, then remove it | Joined behaviour matches ordinary wiring. Removing the external link restores isolation. |
| 15 | Profile 100 completed routes and edit one | Idle topology work is absent. Only affected routes reconcile. Record frame time, save size and network traffic against a control save. |

## 8. Delivery order

1. **Electrical proof** — pass tests 01 and 03 adapted to two cores, plus save and disconnect checks. Retain the test map.
2. **Direct cable** — add the full panel, thick mesh, placement, cost and dismantling. Pass the 16 × 16 mapping test.
3. **Wall routing** — support existing outlets, partial runs, repair and removal. Verify ordinary wiring remains independent.
4. **Release candidate** — finish accessible indicators, recipes, migration handling, multiplayer and dedicated server testing. Package with Alpakit. Publish a compatibility matrix for the builds actually tested.

Defer named cores, remapping, branch boxes and individual isolators until the straight-through cable passes the suite.

## Engineering references

Reviewed against the public SML master headers on 17 December 2026. These links track a moving branch. Pin the matching game and SML revisions before implementation.

- [Circuit connection header](https://github.com/satisfactorymodding/SatisfactoryModLoader/blob/master/Source/FactoryGame/Public/FGCircuitConnectionComponent.h) — hidden endpoint requirement, neighbour queries, connection counts and persistence.
- [Power connection header](https://github.com/satisfactorymodding/SatisfactoryModLoader/blob/master/Source/FactoryGame/Public/FGPowerConnectionComponent.h) — circuit access and power state.
- [Native wire header](https://github.com/satisfactorymodding/SatisfactoryModLoader/blob/master/Source/FactoryGame/Public/Buildables/FGBuildableWire.h) — Connect and Disconnect for fallback investigation.
- [SML buildable tutorial](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/SimpleMod/index.html) — plugin setup, world module and custom buildings.
- [Wall outlets](https://satisfactory.wiki.gg/wiki/Wall_Outlets) — vanilla mounting and ordinary power-line behaviour.
