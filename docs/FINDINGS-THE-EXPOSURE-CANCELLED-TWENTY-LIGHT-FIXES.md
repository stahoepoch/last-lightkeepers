# The exposure cancelled twenty light fixes

**2026-11-30.** Chris walked the store and wrote:

> *"the lighting is still so bad, i don't understand? its still bright as all
> hell, and doesn't feel emergency at all, i've said this like 20 times, and
> each time it still stays the same? did grok fix it and not intergrate and
> merge?"*

He was right about all of it, including the last part.

---

## 1. Why twenty fixes changed nothing

Every previous round dimmed lights. The thing that decides how bright the
*image* is was never the lights.

`BSW_EXPOSURE_LOCK` is an unbound `PostProcessVolume` with
`auto_exposure_min_brightness` == `auto_exposure_max_brightness` == **0.5**.
Because `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=0` is pinned
in `DefaultEngine.ini`, that is **legacy luminance**, so:

    L = 0.125 * 2^EV100   ->   0.5 == EV100 2

The light lab's measured optimum, recorded in commit `023f675`, was **EV100
5**. The map was locked **three stops open**. `auto_exposure_bias` was 1.0 with
its override *off*, so the project default opened it further.

Because `min == max`, it is a **lock**. A lock does not care what the lights
do. Halving a fitting from 3 cd to 1.4 cd moves the scene's luminance and the
locked camera maps it to the same pixel values. **That is the whole answer to
"each time it still stays the same."** Twenty fixes were applied to the one
variable the lock removes from the image.

### Where 0.5 came from, and why nobody caught it

`Tools/lock_boswells_exposure.py`, its own docstring:

> *"This script permits a bounded camera sweep in Boswell's itself. Set
> BOSWELLS_TEST_EXPOSURE in the shell; the default 0.5 is the current
> candidate."*

A **test candidate for a sweep**, saved into a shipping map and never
re-measured. And it could not have been re-measured, because that tool and
`audit_boswells_exposure.py` are **both hard-wired to
`/Game/LLK_Boswells_ApparelPass`** — and the map Chris plays is
`LLK_Boswells_OpeningPass`.

**Every exposure measurement this project has ever made was made in a map
nobody walks.** Failure shape (b): a correct measurement of the wrong variable.

## 2. The brightest lights in the store were on no circuit

`ULLKPowerSubsystem::ApplyToLights` iterates actors tagged `LLK_Mains` and
toggles component visibility. All 113 mains lights were correctly hidden. But
**26 lights carry neither `LLK_Mains` nor `LLK_Emergency`**, and nine of those
are interior:

| | |
| --- | --- |
| `LLK_DOCK_CHAPTER_WEST_SERVICE` | **29 cd**, in the service corridor |
| `LLK_DOCK_CHAPTER_DOCK_WITNESS` | **28 cd**, at the dock |
| `LLK_DOCK_CHAPTER_STAFF_TURN` | **27 cd** |
| `LLK_DOCK_CHAPTER_EAST_SERVICE` | **26 cd**, in the service corridor |
| `LLK_DOCK_CHAPTER_FAR_THRESHOLD_POOL` | **26 cd** |
| `LLK_DOCK_CHAPTER_DOCK_APPROACH` | **25 cd**, 214 cm from an emergency light |
| `LLK_DOCK_CHAPTER_STAFF_ENTRY` | **24 cd**, 101 cm from an exit-sign light |
| `LLK_DOCK_CHAPTER_FAR_INSIDE_POOL` | **18 cd** |
| `BSW_CAPTURE_WITNESS_POOL` | **6 cd**, a capture-rig light on the sales floor |

The mains circuit is 26 cd. **These are mains-brightness lights burning inside
a store whose power is off**, and they sit along the dock, the staff entry and
both service corridors — which is the entire opening route. The power system
could not switch them off because it cannot see them.

Each has an emergency light within 1–8 m, so every one of those spaces stays
lit after the change. The true exteriors — lot lamps, wallpacks, the moon, the
skylight — were left alone: a parking lot lamp does not run off the store's
mains.

## 3. Ten emergency lights at 8.0 cd

The emergency circuit runs 1.31–3.0 cd. `GALLERIA_NEAR_ROUTE_LIGHT_*` sat at
**8.0** — nearly three times the top of the band. This is a recurrence of
commit `030d1c5`, *"Forty-one lights are wearing the emergency tag and six
times its brightness."* Brought to 3.0.

## 4. Grok did fix it, and it was never merged — but it would not have helped

`grok/light-lantern-pass1` exists, in a worktree, **ten commits behind master
and never merged**:

| | |
| --- | --- |
| `e19dda1` | Lightning can strike the store, and for the flash the keeper is seen |
| `2577cb3` | The keeper's eyes adjust to the dark, and the measured stills still do not |
| `c2a1b44` | The lantern sputters, and the enemies never see the flicker |
| `7c99ddf` | The lantern has a brightness dial, and brighter is more visible by construction |
| `66f980d` | The keeper is a true nine-year-old, and his eye is a ratio of his height |

1864 insertions. The lightning, the lantern flicker and the lantern dial Chris
has asked for are all sitting on that branch.

**But its exposure commit would not have fixed the brightness.** It widens the
map's pin to a band of **0.25 to 1.0** — centred on the same unvalidated 0.5,
and permitting a stop *brighter* than it. Its own message says so: *"The band
is a starting value, not a tuned one. Nobody has walked the store with it
yet."* Merging it gets the lightning and the lantern; it does not get the dark.

## 5. The third floor was an island in an attic

> *"i walked it, it is exposed to the whole ceiling area then"*

Measured from the keeper's eye at the top of the new stair: **8416 cm of clear
line east**, to `BSW_EXT_WALL_E_B`. Eighty-four metres. From the corridor's
east end, 4630 cm south. The ceiling cap laid this week turned the 431 cm
between it (z1056) and the roof (z1487) into one continuous attic the size of
the store, and the office suite is a 202 m² island in the middle of it, reached
by a catwalk behind a **110 cm parapet** — which a 134 cm child sees straight
over, onto a standable floor.

And `BSW_REALITY_ELEVATOR_SHAFT` has **no collision**: a 7 × 7 m block the eye
reads as solid masonry, which rays and keepers pass straight through. Same
omission as the office slab's, from the same tool.

Fixed: parapets raised to the roof, landings roofed, the stair head's faces
closed, a north wall east of the slab, and the shaft given `BlockAll`.

## 6. The corridor still read as a lit office, for two more reasons

The first still of the finished corridor came back cream and warm at an
exposure three stops darker than the map had:

- its emergency lights carried **no colour**, so they rendered warm white,
  while every other emergency light in the store is (150, 178, 232);
- `MI_LLK_Office_Wall` was **0.56 albedo**. Under Lumen three such walls around
  a 2.2 cd fitting bounce more light into a corridor than the fitting emits.

Both are the exposure mistake in miniature — a number chosen for a lit room and
never re-read in a dark one. Albedo now 0.17 / 0.22, lights now cold.

## 7. What is chosen and what is not

The lock is **kept**, because a lock is right for horror: real auto-exposure is
what makes a dark game look grey when you stare into a corner. The value is
Chris's to pick, from stills rather than from a fourth guess:

| | | |
| --- | --- | --- |
| 0.5 | EV100 2 | what he walked |
| 1.0 | EV100 3 | **left in the map** |
| 2.0 | EV100 4 | floor gone, fittings and exit signs only |
| 4.0 | EV100 5 | the lab's optimum; near black |

    $env:BOSWELLS_EXPOSURE="1.0"
    Tools\run_editor_python.ps1 -Script Tools\fix_boswells_dark_store.py -AllowUnsafeMapSave

**Not verified: nobody has walked any of this.** The stills are a free camera
with no lantern in hand, and the keeper carries a 25 cd light with an 840 cm
reach — so the exposure that looks right in a still is not necessarily the one
that plays right. Trusting a render over a walk is failure shape (c), and this
document is not going to commit it on the last page.

**Not fixed:** the lantern is still a 55° half-angle spot with no mesh, no
flicker and no dial — the placeholder its own header says it is. The flicker
and the dial are on the unmerged branch.
