# Twelve minutes of Boscov's, and the aisle is three times too wide

**2026-11-28.** Chris:

> *"i added 12 videos of boscov's for reference in the reference folder in the
> repo. you should have a lot of good information from that."*

Twelve clips, 11 min 40 s, 1920×1080, 1.7 GB, in
`docs/reference/boswells/`. I pulled one frame every five seconds with local
ffmpeg — 140 stills — and read them. Nothing left the machine.

This is the first moving reference this project has had. Every earlier
reference was a still photograph or a remembered plan, and stills cannot show
you how far apart two things are when you walk between them. **The single
most useful thing in the footage is a measurement, and it says the opening
map's main aisle is three to four times too wide.**

---

## What the twelve clips actually are

| | Length | Where |
| --- | --- | --- |
| `PXL_…212314779` | 1:12 | Boscov's sleepwear and outerwear, walking the aisle |
| `PXL_…213451401` | 1:39 | **Entrance vestibule** → sales floor → up the escalator |
| `PXL_…213639563` | 0:56 | Giftware, the wrap desk, back corridor to furniture |
| `PXL_…213757243` | 0:21 | Furniture field, wide |
| `PXL_…213858883` | 1:55 | Curtains, lamps, jewellery island, **juniors**, kids |
| `PXL_…214123632` | 1:00 | Menswear from above, handbags, misses sportswear |
| `PXL_…214258721` | 1:13 | Out to the mall, then into **a second anchor (JCPenney)** |
| `PXL_…214515659` | 0:32 | **Back-of-house lobby and the service elevator** |
| `PXL_…214748068` | 1:23 | Mall concourse, upper level, skylights |
| `PXL_…214957083` | 0:46 | Mall centre court, escalators, terrazzo |
| `PXL_…215110294` | 0:19 | **A dead mall corridor, empty** |
| `PXL_…221617259` | 0:25 | Centre court at closing, dark storefronts |

Five of the twelve are not Boscov's at all. That is not a defect — the mall,
the dead corridor and the second anchor are three things this project has
open work on and no reference for.

---

## 1. The measurement: our main aisle is 18 m and the real one is about 4

`Tools/floor_boswells_departments.py` lines 62–63:

```python
MAIN_AISLE_HALF_X = 900.0      # up the middle, 18 m across
CROSS_AISLE_HALF_Y = 500.0     # through the centre, 10 m across
```

`Tools/verify_boswells_ground_cells.py` checks the same 900, so the number is
not a leftover — it is enforced.

In the footage the main customer route through a department is **about two
adults plus a shopping cart wide**, which puts it at roughly 3 to 4 m. The
widest hard-floor run in any clip is the entrance crossing in front of the
EAS pedestals, which is maybe 5 to 6 m. Nothing anywhere in Boscov's is
18 m of empty floor. The merchandise comes up to the aisle on both sides and
stays there.

This is an eyeball estimate off a phone camera, not a survey, and I am not
proposing a number to replace 900 with. But 900 is not within range of
anything in the footage, and three separate things this project has already
measured fall out of it:

- **Chris read the aisle as a black trench.** `LLKTestGameMode.h` records
  that the suspended tile fields roofed the two wings and stopped either side
  of the 18 m aisle. An 18 m gap in a ceiling is a trench. A 4 m gap is a
  slot between two tile fields, which is what every clip shows.
- **The WindowWalkers never wake.** I reported yesterday that a keeper
  walking the x = 0 spine passes 1,250 cm from the nearest walker against an
  896 cm wake range, and said it was a level-design question I could not
  answer. **The footage answers it.** At a real aisle width the nearest
  display form is one to two metres from your shoulder, not twelve. The four
  walkers are not badly placed; the aisle they are placed beside is too wide
  for the family's own authored range to reach across.
- **The departments do not read as departments.** Half the floor is aisle.

I have not changed the constant. It is a plan dimension that touches the
nav build, the ceiling fields, the carpet cells and the fixture sockets, and
narrowing it is a map decision, not a tuning value.

## 2. Mannequins stand on something, and ours do not

Three clips show display figures and all three agree on the thing our master
is missing.

- Boscov's women's: a full figure on **a light oak veneer platform riser**,
  roughly 15 cm high, set flush into the tile, with a dark mirrored disc
  under the feet. The rack beside it stands on the same riser.
- Boscov's outerwear: a **bust form in a hat and shawl, mounted above head
  height on top of the rack**, not on the floor.
- JCPenney's entrance: **five figures in a group on bare tile** — two adult
  men, a woman, a youth and a child, staggered in height, each on a small
  round disc base.

`assets/models/boswells/make_juniors_merchandise.py`'s `mannequin()` builds a
cream body with a featureless tapered head, which is right, and finishes the
legs with an `oat` pad and a `dark_wood` shoe at z 0–10. **There is no base
and no riser.** Twenty-seven of them stand with their shoes directly on the
carpet. In the footage not one figure does that: it is on a disc, on a
platform, or on top of a fixture.

This matters more for this project than it would for most, because the
WindowWalker's whole trick is that four of the twenty-seven are pawns. A
disc base under every figure is a shared silhouette element that the pawn
has to carry too, and `ALLKWindowWalker` currently loads the mesh and sets
the capsule offset from the half-height. It would inherit a base for free.

Second thing the group of five says: **the real ones are not all the same
figure.** They are a man, a woman, a youth and a child at four different
heights. Ours are twenty-seven copies of two masters in two outfits. One
height is easier to hide a mover in; four heights is what a store looks like.

## 3. The floor is two materials and a seam, and the seam is the department line

Every clip shows the same construction: **hard tile for the route, carpet
island under the merchandise, butt joint with a thin metal strip between
them, carpet sitting a centimetre proud.** You feel the department change
through your feet before you read the sign. That is exactly what
`floor_boswells_departments.py` is doing, and the idea is right.

What the footage disagrees with is the palette. `PALETTE` holds five colours
between 0.11 and 0.19, all within two hundredths of each other and all
near-neutral:

```python
"LADIES":      (0.19, 0.13, 0.17),
"SHOES":       (0.17, 0.15, 0.13),
"JUNIORS":     (0.12, 0.16, 0.18),
"MENS":        (0.11, 0.12, 0.16),
"ELECTRONICS": (0.13, 0.13, 0.15),
```

What is on the floor at Boscov's, by department:

| Department in the footage | Carpet |
| --- | --- |
| Children's | **maroon / burgundy**, clearly red |
| Juniors | mid **grey**, lighter than the tile is dark |
| Women's outerwear | **olive / khaki**, warm and quite light |
| Home, furniture | **tan / sand**, nearly the colour of cardboard |
| Back-of-house, cash wrap | beige, visibly dirt-tracked |

They are muted, but they are muted *different hues at different values*,
not five shades of the same near-black. Two of them are **lighter than the
tile aisle beside them**, which none of ours is. The comment above `PALETTE`
says "dark enough to hide traffic" — the real floors do not hide traffic,
they show it, and the dirt tracking in the wrap-desk clip is one of the most
convincingly lived-in things in the whole twelve minutes.

The values are `data`-adjacent tuning and row 55 keeps that sort of thing
yours, so I have not retuned them. The note is that the footage supports a
wider spread than we have, including at least one department lighter than its
aisle.

Also worth recording: **`M_BSW_KidsSageCarpet` at (.21, .25, .15) is green,
and the children's department in the footage is red.** That material is
loaded by six separate tools — the service core, the dock opening, both
Galleria builders and the children's department — so it has quietly become
the project's generic carpet while still being named and coloured for kids.

## 4. Department signage is four different systems, and ours is one

The footage shows all of these in one store:

1. **Printed straight onto the column face**, vertical, lowercase, thin —
   `sleepwear`.
2. **A flat white panel bracketed off the column**, vertical lowercase inside
   a keyline box, **repeated on two perpendicular faces so it reads from both
   aisles** — `juniors`, the exact department we have.
3. **A flat blade hung from the ceiling on two rods**, printed on both faces —
   `furniture`, `dresses`.
4. **A solid bronze-brown panel with white caps** — `MISSES SPORTSWEAR`.

Plus the non-department layer: red `clearance` banners on wires, yellow
promotional price cards on tall poles above the racks, white `30% OFF` card
toppers clipped to rack rails, blue `sales desk` and `WOMEN'S OUTLET` panels
high on the back wall, and a small wooden `restrooms` sign over a corridor.

**This bears directly on the mirrored `STOCK / SALES` sign.** A sign that
reads correctly from one side and backwards from the other is not a texture
bug to be fixed by flipping a UV — the real ones are *two faces*, printed
separately, both forwards. Every double-sided sign in the footage works that
way: the bracketed `juniors` panel shows `juniors` from both aisles, and the
hanging `furniture` blade shows `furniture` from both. The fix is a second
quad facing the other way, not a mirrored one.

## 5. The ceiling is denser than any plan we have drawn

Continuous suspended acoustic tile on an exposed grid, and set into it a
**field of recessed flat-panel troffers at roughly 2.5 to 3 m centres in both
directions, across the entire floor** — not a lane over each aisle. Looking
down the furniture department you can count dozens in one view. Mixed in:
sprinkler heads on drops, smoke detectors, linear slot diffusers, red `EXIT`
signs, and black or white track runs with adjustable spot heads washing the
perimeter walls and the apparel.

Two departures from a flat grid, both of which we could use:

- A **lower plaster soffit band** runs along one side of the women's
  department at roughly 3.2 m, with its own troffers, against the open grid
  at roughly 3.6 m. A ceiling that steps is how a department gets a room.
- **Black drum pendants on rods** hang over the women's fashion floor,
  which is the only warm light in the building.

And one detail I am keeping because it is free horror and it is true: in two
clips **a ceiling tile is missing**, leaving a black rectangle in the grid.

## 6. The service core: it is a fire shutter and the floors are named

The back-of-house clip is 32 seconds and is worth more than that to us.

- The opening between the sales floor and back-of-house has a **stainless
  head box with a continuous slot above it** — an overhead coiling fire
  shutter, held open, that drops across the whole opening. This is
  `ALLKOpeningGrille`'s real-world article, and it is a rolling curtain in a
  box, not a gate on hinges.
- Beyond it: painted block walls, the same ceiling grid, a wall-mounted
  stainless drinking fountain, a red vinyl bench on a black steel frame, a
  dark walk-off mat, a full-height mirror, and **vinyl plank underfoot where
  the sales floor had tile.**
- The **service elevator** is brushed stainless with a single red segment
  indicator, a `CAPACITY 3500 LBS` plate, a lockable service panel, an
  emergency phone cabinet, and call buttons marked **`UL` and `LL`**.

That last one is a name, not a number. **This store's floors are Upper Level
and Lower Level.** Our deck's single descent and the `BSW_EMERGENCY_FILL_*`
count both live on a two-level building, and the building in the footage
labels its two levels exactly the way ours should.

Handprints all over the stainless. The whole back-of-house is scuffed in a
way no sales floor in the footage is.

## 7. The mall, which we had no reference for at all

Five clips. `verify_galleria_near_concourse.py` has been failing at line 56
and the concourse has been a guess; it does not have to be one now.

- **Teal-painted steel space-frame trusses** under a long glazed skylight
  ridge, two storeys up, with globe uplights on posts and bowl pendants.
- Floor: **cream terrazzo tile with a black-green terrazzo banding pattern**
  laid as borders and scattered accent squares, very reflective.
- Upper level galleried on both sides behind a **glass-and-teal-steel
  balustrade**; paired escalators in the centre court; a hanging analogue
  clock; planters, wooden slat benches, a Christmas tree with wrapped boxes.
- Shopfronts: one with a **glass-block pier and a teal frame**, several
  behind **rolled-down security grilles**, one dark recessed unit with a
  black polished stone surround and `Boutique` in script on the glass.
- **The dead corridor clip is the mood piece.** Nineteen seconds of an empty
  mall leg: cream tile, a black terrazzo band at the wall line, flat plaster
  ceiling with flush downlights, a shuttered anchor entrance at the end, one
  exit sign, nobody in it. If the Galleria at night needs one image to be
  built from, it is that one.

## 8. The entrance, which is the opening crossing

- **Dark green or bronze anodised storefront framing**, full-height glazing,
  with a **horizontal stainless push rail at about a metre across every
  pane** — which is the thing that makes a glass wall read as a shopfront
  rather than a window.
- **Several metres of charcoal diamond-weave walk-off matting** inside the
  doors before the tile starts, with a brass threshold strip.
- Outside: a flat lot, bare winter trees, low sun. The glass is scratched and
  fingerprinted.

Our exterior doors do not open and our trees are cones. This clip is what the
first ten seconds of the chapter is supposed to look like from the inside.

## 9. Fixtures: what is actually holding the clothes

Nothing in the footage is a box. Worth the count:

- **Rolling racks on casters** — straight rail, four-way, round — in chrome
  for women's, matte black for juniors, white for children's, and
  **blond-oak-legged with a solid oak base platform for menswear**. Every one
  of them has visible wheels and a visible base frame, and they are all
  slightly out of line with each other.
- **Gondolas** with folded goods stacked in single-colour blocks, on a
  laminate plinth with a black toe kick.
- **Nesting tables in light oak**, two or three heights, with folded stacks.
- **Glass-top jewellery islands** about 1.05 m high with sliding doors on the
  staff side.
- **Wall standards**: white horizontal slatwall with chrome brackets, rails
  and glass shelves, full height.
- **White wire-basket bins on casters** in bedding.
- A **canvas laundry-cart hamper on a wooden frame with casters**, Boscov's
  printed on the side, parked at the wrap desk. The best single prop in the
  footage and exactly the thing a stockroom chapter wants.

Menswear seen from the escalator is the density note: **four-ways and
straight racks packed almost shoulder to shoulder with about a metre between
them**, red sale flags clipped along the rails. That is the
"department-store density" from the 2026-10-29 authorisation, and we do not
have it anywhere.

---

## What I did not do

**I did not change the aisle, the palette, the mannequin master or any map.**
Every item above is an observation against a measured or quoted current
state, and each one is a separate decision with a separate owner — the aisle
is a plan dimension, the carpet colours are tuning, `Content/` and the sounds
are yours, and `.gitattributes` is Codex's.

**The twelve videos are not committed.** `*.mp4` is already LFS-tracked in
`.gitattributes`, so they would go in cleanly, but 1.7 GB against an LFS quota
is a cost and it is yours to spend. They are untracked in
`docs/reference/boswells/` and will stay there either way.

**Nobody has played anything.** This is a reading of a reference, not a
change to the game, and the frames are in a scratch folder that will be
cleared.
