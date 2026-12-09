# The opening's navmesh was never built, so the machine has never been able to take a step toward the boy

> **FIXED AND PROVEN 2026-12-09. X11 is closed and the navmesh now survives
> an ordinary map save.** The repair is at the single chokepoint every
> map-saving script goes through, `Tools/run_editor_python.ps1`: it SHA-256
> hashes every `.umap` under `Content/` before the Python script runs and again
> after, and rebuilds navigation for any map whose bytes changed, before the
> process returns. Eighteen tools did not have to be edited and the nineteenth
> is covered too, because the check reads the files rather than the intent.
>
> Measured with `Tools/prove_navmesh_survives_a_save.py`, which loads the
> opening and saves it having changed nothing - the purest form of the bug:
> **6,977,033 bytes committed, 6,336,047 after the no-op save, 6,978,562 after
> the rebuild.** Those 642 KB are the Recast tiles. Then the boot proof, which
> is the only test that counts:
>
> ```
> LLKSweeper_0 can reach the keeper: 11342 cm of path over 4851 cm straight
>   (2.34x), 67.5 s at 168 cm/s.
> ```
>
> **The old guard was worse than nothing and is gone.** It read this script's
> source text for `EditorLoadingAndSavingUtils.save_map`; 79 tools matched, but
> eighteen save through `save_loaded_asset` or `save_dirty_packages` and walked
> past it - including `place_boswells_opening_grille.py`, which saves this very
> map with `save_dirty_packages(True, True)`. And `-AllowUnsafeMapSave`, the
> only way past the guard, did nothing but silence it, so the switch that let
> the work proceed was the switch that destroyed the navmesh.
>
> **One number in this document is now out of date and deliberately kept.**
> The 2026-11-21 reading was 7,145 cm of path over 2,758 cm straight at 2.59x,
> 42.5 s. It is 11,342 over 4,851 at 2.34x, 67.5 s today. The store grew; the
> walk is now 113 m and over a minute. Both readings are real and the change is
> the dressing between them, not a different measurement.
>
> Everything below is the original finding, unedited.

> **REOPENED the same hour, and the status below was wrong when it was
> written.** The navigation build survived about three minutes. Codex wrote
> `Tools/rehabilitate_boswells_emergency_lighting.py` at 15:49:11 and the map
> was saved at 15:49:26, which dropped the navmesh - 2,605,317 bytes back to
> 2,300,902, and the next boot read `0 of 2 navigation data actor(s) carry any
> built tiles` again. A second build at 16:0x was destroyed the same way
> within minutes, by `Tools/build_boswells_service_core.py`.
>
> **This is systemic, not an accident.** A commandlet world holds empty
> navigation data, so ANY tool that loads this map and saves it writes that
> emptiness over the built tiles. Every dressing, lighting and fixture script
> in `Tools/` silently un-navigates the level. Filed as **X11**, which is now
> the row that matters; this document's own "fix" is not durable until that
> one closes.
>
> Rebuilding was abandoned rather than retried a third time: Codex is actively
> authoring and running map tools minute by minute, and a navmesh cannot be
> landed into a map somebody else is saving.

**Status: found, built twice, and destroyed twice on 2026-11-21**, after
Chris asked for the build to be done here. Navigation is now built into
`Content/LLK_Boswells_OpeningPass.umap` and the running game says:

```
LLKSweeper_0 can reach the keeper: 7145 cm of path over 2758 cm straight
  (2.59x), 42.5 s at 168 cm/s.
```

**That line also settles a question this document had filed as separate.** The
machine stands on the upper plate at z=753 and the boy begins on the lower
floor at z=75. A 2.59x detour over 71 m of path means Recast does carry an
agent between the two floors - the escalator ramp is navigable, and the
two-level connection is no longer theoretical.

**The map holding the fix is uncommitted, and it is not only mine.** That blob
also carries another writer's uncommitted dressing from 2026-11-21, which was
already on disk when the navigation went in. Nothing of theirs was overwritten
- a byte-identical backup was taken first, verified by SHA-256, and restored
once - but committing that file lands their work too, which is Chris's call.

---

## What the running game says

Added to the startup report in `ALLKTestGameMode::ReportThreatReachability`
and read out of `/Game/LLK_Boswells_OpeningPass` in a `-game` process:

```
LLKSweeper_0 awake. Speed 168 cm/s, telegraph 1.0s, notices a dark keeper
  at 12 studs and a lit one at 38.
Warning: LLKSweeper_0: path query returned 1, which is neither success nor
  failure. Why: 0 of 2 navigation data actor(s) carry any built tiles,
  machine projects onto the mesh NO, keeper projects NO.
  THE NAVMESH HAS NO BUILT TILES.
Warning:   machine at (-850, -1300, 753), keeper at (1600, -2370, 75)
Warning:   nav data RecastNavMesh-Default covers (0, 0, 0) to (0, 0, 0)
             - EMPTY BOUNDS
Warning:   nav data AbstractNavData-Default covers (0, 0, 0) to (0, 0, 0)
             - EMPTY BOUNDS
Warning:   bounds volume NavMeshBoundsVolume_1 centred (0, -2600, 700)
             extent (4500, 5500, 1800) - keeper is INSIDE it
```

## What that means, in one line

The map has a `NavMeshBoundsVolume` in the right place and a `RecastNavMesh`
actor to hold the result, and **the result was never generated**. Zero tiles.
Nothing in the opening can path anywhere.

## Why nobody noticed

**Every component is correct and every log was clean.** The Sweeper wakes,
reads its family from `DT_Enemies`, sets its speed, and reports its notice
radii. Its brain is a pure state machine with every transition present -
Patrol, Telegraph, Pursue, Search, Stock - and `LLK.Enemies.SweeperBrain`
passes. It can notice the keeper. It can telegraph at him. Then `Move::Keeper`
asks the navigation system to move it, and there is no navmesh, and it stays
where it is.

Nothing in the chapter depends on navigation except the one thing that is
supposed to be frightening. The lantern, the grille, the capture sequence,
the lights and the fixtures all work without a single path query, which is
why the opening reviews as functional.

This is the fourth time this project has shipped a correct system over absent
geometry: the crate in a recess the Sweeper could never reach
(`FINDINGS-SWEEPER-CANNOT-REACH-STOCK.md`), the fixtures whose collision never
imported (`HANDOFFS.md` M16), the lantern 189 cm above a 150 cm reach
(M17), and this.

## The bounds volume is not the problem

Worth stating because it is the obvious suspect and it is innocent. The volume
covers x ∈ [-4500, 4500], y ∈ [-8100, 2900], z ∈ [-1100, 2500]. The keeper at
(1600, -2370, 75) is inside it. The machine at (-850, -1300, 753) is inside it.
Recast was told where to build and did not build.

Note the machine's z of **753** against the keeper's **75**: the Sweeper stands
on the upper plate and the boy begins on the lower floor. So even once tiles
exist, whether a path connects those two levels is a separate question this
finding does not answer - the escalators are presentation over a collision
ramp, and whether Recast will carry an agent up them is unmeasured.

## `IsNavigationBuilt` is a false green, and it caught me first

The first version of this diagnostic reported **"navmesh built YES"** beside
bounds of `(0,0,0)-(0,0,0)`. `UNavigationSystemV1::IsNavigationBuilt` answers
"is anything pending", not "do tiles exist" - and an unbuilt navmesh has
nothing pending precisely because nobody ever asked for it to be built.

The corrected instrument counts navigation data actors whose bounds are valid
and non-empty, and demotes `IsNavigationBuilt` to a logged note. **Anything
that gates on `IsNavigationBuilt` is gating on nothing**, which is worth
knowing beyond this map: `LLKMapReadiness` has a `NavmeshNotBuilt` check, and
if it is implemented on that call it will pass on an empty navmesh.

## Related: the readiness checker has never been run against a real map

`LLKMapReadiness` already has the checks this finding needed -
`NavBoundsMissing`, `NavDataMissing`, `NavmeshNotBuilt`,
`NavBoundsDoesNotCoverSpawn`, `SpawnOffNavmesh`, `EnemySpawnOffNavmesh`,
`NoRouteFromSpawn`, `RouteUnverified` - eighteen check kinds in all, and a
struct deliberately designed so that *"a route that was not queried is not a
route that failed"*.

**That paragraph's original claim was that `Observe` has no callers. It was
wrong, and it is corrected here rather than deleted.** `LLK.CheckMap` is a
registered console command at `LLKMapReadiness.cpp:574` and calls
`Check` -> `Observe`. The grep behind the claim excluded
`LLKMapReadiness.cpp`, which is the file the caller lives in.

**Run on this map, the command finds the problem and then mis-names it:**

```
NoEnemySpawnPoints - no actors tagged LLK.EnemySpawn
SpawnOffNavmesh - the keeper spawn does not project onto navigable space -
  usually a PlayerStart sunk into the floor, floating above it, or on a counter
SightlineTooLong - longest sightline 80.0 studs, limit 34.0
TestLaneOpenMissing - 0 actor(s) tagged LLK.TestLane.Open, need exactly 2
TestLaneBlockedMissing - 0 actor(s) tagged LLK.TestLane.Blocked, need exactly 2
```

`NavmeshNotBuilt` does not fire: two navigation data actors exist and
`IsNavigationBuilt` returns true. So the empty navmesh appears as
`SpawnOffNavmesh`, and that finding's own text sends the reader to move a
PlayerStart. Three of the other four are harness conventions this map never
adopted. Both halves are filed as **M18** and both are `Source/LLK`.

That is filed as its own row rather than fixed here, because pointing it at a
dressed map would also fire its harness-convention checks - tagged enemy
spawns, test lanes - which `LLK_Boswells_OpeningPass` never adopted, and a
diagnostic that reports six irrelevant findings is a diagnostic nobody reads.

## How it was built, and the two things in the way

Both will recur, so they are recorded rather than summarised.

**1. The resave commandlet cannot build an async-loaded map in UE 5.8.** The
first attempt logged:

```
UNavigationSystemV1::Build Navigation NOT building because navigation build
  is locked (flags: 0x20).
```

`0x20` is `ENavigationBuildLock::AsyncLoadLock`. The commandlet async-loads the
map, which takes that lock, and the lock comes off via a core ticker that needs
**sixteen ticks, a time delay, and zero remaining asset compiles**
(`NavigationSystem.cpp:5971`, `RegisterDelayedUnlock`). The commandlet calls
`FNavigationSystem::Build` immediately and never pumps that ticker, so the lock
is still held, the build refuses - and the commandlet still exits **0**.

The lock is taken only when
`bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically` is true. It is
`UPROPERTY(config)`, so it can be overridden on the command line without
editing anyone's ini:

```
-run=ResavePackages -PACKAGE=/Game/LLK_Boswells_OpeningPass -BuildNavigationData
-ini:Engine:[/Script/NavigationSystem.NavigationSystemV1]:bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically=False
```

Safe here because the commandlet already calls
`FStaticMeshCompilingManager::FinishAllCompilation()` before building, so it
does its own waiting for the geometry.

**2. The save failed once on a sharing violation, and the file changed
anyway.** `MoveFile ... (Error Code 32)` six times, then
`LogSavePackage: Error: Error saving`, `0/1 packages were resaved` - and the
map had still grown by 308 KB. The holder was almost certainly a hard-killed
`-game` verification process of mine. The file was restored from the verified
backup rather than trusted, and the build re-run once nothing held the map.

**And `0/1 packages were resaved` is not the test.** It read 0 on the
successful run too. The resave loop and the navigation build's own
`CheckoutAndSavePackage` pass over `ANavigationData` packages are different
code paths, and the second is what writes the map. The boot log is the test.

## What closes this

1. ~~Navigation built and saved into the opening map.~~ **Done twice and
   undone twice.** It builds correctly and does not survive another writer's
   save. **X11 is the real closure condition**: either every map-saving tool
   in `Tools/` rebuilds navigation as its last step, or navigation is built
   once at the end of a dressing session with nothing else touching the map.
2. ~~A `SUCCESS` path query from the machine on the upper plate to the boy on
   the lower floor.~~ **Done:** 7145 cm, 2.59x, 42.5 s at 168 cm/s.
3. **Still open, and now the only thing left: whether being hunted through
   that store is frightening.** No instrument reports on that, and nothing in
   this document is evidence for it.

   Two numbers deserve a human judgment, and both are newly measurable rather
   than newly wrong. **42.5 seconds** is how long the machine takes to arrive
   from where it spawns - which may be exactly right for an opening where the
   player is working out the lantern, or far too slow to ever matter. And the
   route is **2.59x** the straight line, so it arrives the long way round
   rather than from where the player last saw it. Neither is a defect. Both
   are now facts to tune against instead of guesses.

---

## Built a third time, 2026-11-28, and this time there is a tool

Chris, after `docs/FINDINGS-THE-DIM-AND-THE-INSTRUMENT-THAT-COULD-NOT-SEE-IT.md`
reported that the dim pass had saved the map headless five times:

> *"Rebuild nav first"*

**`Tools/build_navigation.ps1`** is the thing the X11 closure condition asked
for: one script that builds navigation and then proves it from a running game
instead of from the commandlet. It encodes the three traps above rather than
leaving them in prose - the `AsyncLoadLock` ini override, the fact that
`0/1 packages were resaved` reads 0 on success, and that `IsNavigationBuilt`
is a false green. It refuses to run while an editor is open, hashes the .umap
before and after, fails if the file comes back byte-identical, and then boots
`-game` and reads `ReportThreatReachability`.

```
build_navigation: delta = 605740 bytes
LogLLK: LLKSweeper_0 can reach the keeper: 10965 cm of path over 4850 cm
  straight (2.26x), 65.3 s at 168 cm/s.
build_navigation: OK - navigation is built and the game can see it.
```

Committed in the same minute it was built, for the reason this document gives.
`LLK automation passed: LLK`, and the route lighting committed earlier that
day was read back out of the saved map afterwards at 3.0 cd, so the nav build
did not disturb it.

**The machine got much slower, and nobody chose that.** Against 2026-11-21:

| | 2026-11-21 | 2026-11-28 |
| --- | --- | --- |
| path | 7,145 cm | **10,965 cm** |
| straight line | 2,758 cm | **4,850 cm** |
| detour | 2.59x | 2.26x |
| time to arrive | 42.5 s | **65.3 s** |

The detour ratio actually improved. What grew is the straight line itself -
from 28 m to 49 m - because the building grew: an exterior, two lots, a second
mall level and a crossing deck went in between those two dates. **The Sweeper
now needs sixty-five seconds to reach the keeper from where it spawns**, and
this document had already filed 42.5 s as possibly *"far too slow to ever
matter"*. It is half again slower now. That is a balance judgment for Chris,
and `docs/FEAR-AND-LIGHT.md` is the relevant reading: a threat that cannot
arrive is not the unpredictable condition, it is the absent one.

**X11 is still open.** This closes its second half - navigation can now be
built and proven in one command - and not its first. Every map-saving tool in
`Tools/` still strips the tiles, nothing yet rebuilds them as its last step,
and `Tools/run_editor_python.ps1` still refuses map-writing scripts without
`-AllowUnsafeMapSave` precisely because of that. The honest discipline remains
what this document said in November: build navigation last, with nothing else
touching the map.
