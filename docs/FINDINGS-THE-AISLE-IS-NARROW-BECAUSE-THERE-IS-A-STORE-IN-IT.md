# The aisle is narrow because there is a store in it

**2026-11-28.** Chris, after the twelve Boscov's clips:

> *"Narrow the aisle"*

The spine of `LLK_Boswells_OpeningPass` was **2,336 cm of empty floor** at
every apparel row. It is now a run of lanes between 194 and 396 cm, and the
median west-to-east clear span across the apparel rows has gone from
**2,336 cm to 1,360 cm**.

It was narrowed by **adding thirty-one fixtures down the middle**, not by
moving the departments closer together. Section 2 is why, and it is the only
part of this that was a judgement call.

---

## 1. First, three numbers claiming to describe one space

Before touching anything I wrote `Tools/audit_boswells_aisle_width.py`,
because the repository held three different answers and no measurement:

| Source | Says the aisle is |
| --- | --- |
| `floor_boswells_departments.py:62` | 1,800 cm (tile left between carpets) |
| `BoswellsFullStore_Sockets.csv` | 2,300 cm (innermost socket edges) |
| The map | **2,336 cm**, at every apparel row |

The audit walks y slices down the sales floor and reports the nearest solid
either side of x = 0, at waist height, so the answer is what a keeper walks
between rather than what a planner intended. It writes nothing.

It also found the fact that decided the whole approach: **the escalator well
straddles x = 0 from y −600 to +600, rails at x ±139.** The middle of this
store is already occupied for twelve metres of its length.

## 2. Why fixtures went in rather than departments coming inward

Moving the apparel block inward is the other way to narrow a spine. Three
measured reasons it is the wrong one here:

1. **It cannot clear the escalator.** For a 400 cm aisle beside the rails the
   innermost run can come no closer than x ±539, which still leaves a
   1,078 cm void everywhere the escalator is not.
2. **It moves the hole to the walls.** The block is 2,575 cm deep and the
   perimeter lane is 610. Shifting it in by the ~915 cm that would actually
   close the spine leaves a 1,525 cm lane against the wall instead — and the
   keeper's route is the middle of the store, not its edge.
3. **It is not what the reference shows.** In every Boscov's clip the centre
   of a crossing carries merchandise: the giftware end-cap island, the
   jewellery islands, the five-figure mannequin group at the JCPenney
   threshold. A department store's main route is narrow *because there is a
   store in the middle of it.*

So `Tools/narrow_boswells_spine.py` is additive. Every existing fixture,
carpet cell, sign, light and display form is exactly where it was, and the
pass is undone by deleting one prefix.

## 3. What it placed

Two column pairs: **outer at x ±780** the whole length of the spine,
**inner at x ±300** only clear of the escalator (|y| ≥ 750). Rows every
400 cm from y −2200 to +1800. Fixtures in rotation from the kit that already
exists — `FeatureTable_A`, `FourWay`, `FeatureTable_B`, `RoundRack` — each a
visible mesh with no collision plus a conservative hidden cuboid that carries
collision and navigation, which is the pattern `dress_galleria_near_shops.py`
established.

**31 placed, 5 refused**, and all five refusals are correct:

```
refused ( -780, -600): -93 cm from BSW_COURT_ISLAND_JEWELRY_SW_3
refused (  780, -600): -111 cm from BSW_COURT_ISLAND_ACCESSORIES_SE_3
refused ( -780,  600): -95 cm from BSW_COURT_ISLAND_WATCHES_NW_0
refused (  780,  600): -81 cm from BSW_COURT_ISLAND_ACCESSORIES_NE_0
refused ( -780, 1800): -122 cm from BSW_CIRCULATION_ELEVATOR_LOWER_CALL
```

Four of them are the jewellery court, which already *was* an island in the
crossing. The pass declined to stack a second one on it.

## 4. The lanes, measured after

```
y -1850 : 241 | 117 | 132 | 296 | 276 | 396 | 311 | 315 | 143 | 165 | 165 | 480
y  -650 : 304 | 115 | 130 | 325 | 339 | 194 | 278 | 194 | 340 | 326 | 130 | 165 | 165 | 468
y  +650 : 316 | 115 | 130 | 325 | 339 | 194 | 278 | 194 | 340 | 332 | 145 | 136 | 221 | 230 | 468
y +1650 : 304 | 117 | 132 | 2333 | 125 | 120 | 125 | 205 | 210 | 468
```

The 2,333 at y +1650 is not a miss: the island rows are at y 1400 and 1800,
so that slice falls in the cross-gap between them. A store has cross aisles.

## 5. The first version of the measurement was worthless, and it is worth
saying why

The audit also asks how close walkable floor comes to each WindowWalker. The
first version reported **46 cm for all four**, which is true and tells you
nothing: there is free floor immediately beside a figure standing in an
aisle. That is a correct measurement of the wrong variable — the same shape
as the census that searched labels instead of meshes, and the four cameras
aimed at the wrong wall. Fourth time this fortnight.

It now reports two numbers, both of which mean something:

| Walker | Standable floor | Centre line |
| --- | --- | --- |
| `WINDOW_WALKER_01` | 196 cm — **wakes** | none within reach |
| `WINDOW_WALKER_02` | 196 cm — **wakes** | none within reach |
| `WINDOW_WALKER_03` | 209 cm — **wakes** | 1,180 cm — never |
| `WINDOW_WALKER_04` | 244 cm — **wakes** | none within reach |

*Standable* is floor with 100 cm clear in every direction, which a 68 cm
body can occupy. *Centre line* is the same within 250 cm of x = 0.

## 6. **I claimed this would make the WindowWalkers wake. It does not, on its
own, and I did not measure the before.**

In the last findings I wrote that narrowing the spine would fix the walkers.
The measurement above does not support that as stated:

- The **centre line still wakes nobody.** Walker 03 is 1,180 cm from it
  against an 896 cm range; the other three are further than the scan box.
  Narrowing the spine did not move the walkers and did not move x = 0.
- The **standable figures are probably unchanged.** There was free floor
  beside those racks before the islands went in, and I ran the audit for the
  first time *after* the change, so I have no before-value to compare. That
  is a gap in the evidence and not something to argue around.

What the change does do is a design argument, not a measurement: in a 23 m
hall a player walks the middle, and with lanes a player walks a lane — and
every lane beside the apparel wings is 196–244 cm from a display form. The
reason to believe the walkers now matter is that there is now a reason to
walk where they are standing.

**The thing that would actually put this family on the main route is display
forms on the new centre islands**, which is what the JCPenney clip shows: the
mannequin group stands in the middle of the crossing, not at the edge of a
department. That is one run of a tool that already exists, and it is not done
here.

## 7. What else the change cost and confirmed

- **Navigation rebuilt**, +642,828 bytes. The Sweeper still reaches the
  keeper: **11,174 cm of path, 66.5 s at 168 cm/s**, up from 10,965 cm and
  65.3 s. The islands cost it 209 cm and 1.2 s of walking round them, which
  is the point of putting obstacles in an aisle.
- **The department signs render mirrored.** `spine_south.png` shows
  `ELECTRONICS` reading backwards from the spine. This was already known for
  `STOCK / SALES`; it is the whole signage system. The twelve clips say the
  fix is a **second face**, not a flipped one — every double-sided sign in
  Boscov's is printed forwards on both sides.

## What is not done

**Nobody has walked it.** Three editor stills and a nav path are not a
played route, and whether a 194 cm lane between two feature tables feels
like a shop or like a maze is a thing to judge by moving through it.

**The three constants still disagree.** `MAIN_AISLE_HALF_X = 900` in
`floor_boswells_departments.py` and the socket plan's ±1160 both still
describe a spine that no longer exists. Nothing reads them at runtime, so
nothing is broken, but the carpet still stops 900 from the middle and the
islands now stand on tile. Re-running the carpet pass against the new
geometry is open work.

**Four is still an unauthored guess** for the walker count, the forms still
wear two outfits, and the WindowWalkers still have no contact rule.
