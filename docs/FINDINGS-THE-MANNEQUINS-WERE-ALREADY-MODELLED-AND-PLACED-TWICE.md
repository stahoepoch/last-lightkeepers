# The mannequins were already modelled, already imported, and placed twice

**2026-11-28.** Chris, shown that the enemy roster he asked for already
exists and that five of its six families have no actor:

> *"Mannequins first"*

Boswell's apparel floor now has **twenty-seven display forms**, and not one
of them is a new asset. The masters were authored weeks ago, imported,
and then used **twice in a building with thirty-six designed apparel
fixtures.**

---

## 1. A correction to yesterday's census, which I got wrong

`docs/FINDINGS-THE-ROSTER-ALREADY-EXISTS-AND-HAS-NO-BODIES.md` section 3
reported **0 mannequins in 3,465 actors**. That number was wrong, and the
way it was wrong is the same way the dimmed circuit was judged from four
cameras pointed at the wrong wall: **a correct measurement of the wrong
variable.** It searched actor *labels* for "mannequin", "dummy", "display
form", "bust" and "torso". The two that exist are labelled
`BSW_JUNIORS_DRESS_FIGURE_1` and `_4`, and none of those words appears in
either name.

Searching by **mesh** instead of by label found them at once. The corrected
figure is **2**, not 0, and the argument the wrong number was supporting is
unchanged, because two figures in a store this size is the same defect at a
different decimal place.

## 2. What already existed

`assets/models/boswells/make_juniors_merchandise.py` contains a full
`mannequin()` function - a lofted, dressed figure with torso, neck, head,
arms, legs and shoes, built out of the same `Mesh` primitives as the rest of
the fixture kit. It writes two variants, and both are imported:

| | |
| --- | --- |
| `SM_BSW_Juniors_DisplayA` | 80.2 x 35.5 x 177.0 cm, floor at local z 0.0, collision built, palette slots brass, burgundy, cream, dark_wood, navy, oat, rose |
| `SM_BSW_Juniors_DisplayB` | the same shell in denim, navy and charcoal |

Both sit on their own origin, which is why no vertical fudge factor appears
anywhere in the placement tool.

**So nothing was modelled, imported, or added to `Content/` today.** The work
was placement.

## 3. The shape, again

While counting mesh usage, eight more masters turned up that were generated,
imported, and **never placed in the level even once**:

`SM_BSW_Department_AppliancePod_A`, `BedVignette_B`, `FeatureTable_B`,
`ShoeBench_Long_B`, `ShoeBench_Short_A`, `ShoeDisplay_Long_B`,
`SofaVignette_B`, and the A/B pair above used once each.

Every one of them is an authored A/B pair where **only one variant reached
the floor**, so the store repeats a single model where it was built to
alternate two. That is the project's recurring failure shape in the art
pipeline: the asset is correct, the import is correct, the log is clean, and
the thing is not in the building. It is recorded here and **not fixed**,
because fixing it is a dressing pass of its own and nobody asked for one.

## 4. How the twenty-seven stands were chosen

`Tools/dress_boswells_display_forms.py`. Traced, not typed.

For each of the **36** `BSW_APPAREL_LOWER_*` fixtures the tool reads that
fixture's own world bounds, and offsets 125 cm past its long end toward the
store's central crossing - where a shopper stands, and therefore the side a
form faces. Each candidate then has to survive three tests:

1. a downward trace, **started below the sales floor's ceiling**, finds floor
   within 14 cm of zero;
2. no actor's bounds intrude on the form's 177 cm volume;
3. five visibility traces through that volume find nothing.

Test 2 is a bounds test and not only a trace, because
`make_department_fixtures.py` records that *"the map's existing structural
cubes remain as hidden collision proxies"* - and **a visibility trace cannot
see a hidden actor**, so a trace-only check would have stood a figure inside
a wall and logged a success.

**27 placed, 9 refused.** Every refusal is a real obstruction and is named in
the log: four stands are inside `BSW_CIRCULATION_LOWER_STOCK_*` rails, one is
inside `BSW_LEFTDAY_APPAREL_RACK_05`, and four report floor at **169 cm**,
which is the top of a rack - the trace finding a fixture where a floor should
be is the test working, not failing.

**One bug of mine, caught by reading the output.** The first pass rejected
three good stands for standing in `ANCHOR_FULL_FLOOR_LOWER`. That actor is
the sales floor slab, spanning z -30 to **exactly 0**, and the overlap test
compared its top against a traced floor of 0.0 with a `<` where the slab
needed excluding. Three forms - 02, 22 and 26 - exist because that was
found and fixed rather than accepted as a 24.

## 5. What it looks like

Four stills from a booted game, at 165 cm standing eye height, after the
emergency dim of `f80e3fb`:

- **`forms_west_aisle`** - the crossing at Ladies, figures receding into the
  dark on both sides of the aisle.
- **`forms_close_pair`** - a figure standing in the aisle under the LADIES
  sign with its back to the camera, more behind it. This one is the result:
  at 165 cm, in 3 cd of emergency light, it reads as a person before it reads
  as a fixture.
- **`forms_fourway_zone`** - a single figure alone in a dark aisle under a
  department sign.

**A defect seen while looking, and not fixed:** in `forms_fourway_zone` the
`STOCK / SALES` sign reads mirrored. That sign's facing is wrong and
predates this work.

## 6. Navigation was rebuilt, because this changes collision

Twenty-seven 80 cm solids now stand on the sales floor, and the save stripped
the navmesh as every map-saving tool does (X11). `Tools/build_navigation.ps1`
rebuilt it: **616,651 bytes**, and the booted game reports the Sweeper's path
to the keeper at **10,965 cm over 4,850 straight - identical to before.** The
forms did not block the machine's route.

## What is measured and deliberately not fixed

**Two outfits across twenty-seven figures.** `mannequin()` takes one boolean,
so the floor alternates A and B with a deterministic few degrees of yaw so it
does not read as a parade. More variants means extending the generator and a
new import, and that is a separate change.

**These are scenery and nothing else.** They carry a marker tag
`LLK.DisplayForm` that **no C++ reads**. There is no wake radius, no
perception, no `ALLKWindowWalker`. `data/enemies.json` describes
WindowWalkers as *"department-store display mannequins"* that stand still
until an active lantern catches them - that behaviour is not built, and the
figures standing in Boswell's tonight will not move whatever the player does.

**The Sweeper's 65.3 s is untouched**, and so is the deck's single descent.

**The eight never-placed fixture variants in section 3 are still unplaced.**

**Nobody has played any of this.**
