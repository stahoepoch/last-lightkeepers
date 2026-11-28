# Why it feels fake: the building is lit to be walked, not to be dark

**2026-11-28.** Chris, after playing the opening map:

> *"its very dark in the mall, lol. thats the darkness i wanted in some areas
> of boswells. but boswells is still too bright. idk why, it just doesn't have
> the fear aspect. i'm not scared"*

and then:

> *"just do some research, it all feels fake"*

This document is the research. **Nothing in the map was changed to write it.**
It is one census of the saved level, what the real world does at night in a
closed store, what the craft literature claims, and the one engine setting
nobody in this project had ever looked at.

---

## 1. The census: 149 lights are burning when the player arrives

`NIGHT_CIRCUIT`, run against the saved map, over every `PointLight`,
`SpotLight`, `RectLight` and `DirectionalLight` in it — 253 lights:

| circuit | count | lit at boot | total candela lit |
| --- | --- | --- | --- |
| `LLK_Mains` | 104 | **0** | 0 |
| `LLK_Emergency` | 123 | 123 | 1,044 |
| no tag at all | 26 | 26 | 266 |
| | | **149** | **1,310** |

The breaker works. 104 mains lights are dark and stay dark until somebody
throws it. That part of `docs/FINDINGS-EMERGENCY-POWER-IS-THE-VIBE.md` is
intact and it is not the problem.

**The problem is inside the emergency circuit.** That document specifies the
emergency band as **1.0-3.0 cd**, "shapes, not contents". What is actually on
it:

| family | n | cd each | cd total |
| --- | --- | --- | --- |
| `BSW_EGRESS_LOWER_MAIN` | 7 | **34.0** | 238 |
| `BSW_EGRESS_LOWER_WING` | 10 | **17.0** | 170 |
| `BSW_EGRESS_UPPER_WING` | 10 | **17.0** | 170 |
| `BSW_EGRESS_UPPER_LINK` | 4 | **34.0** | 136 |
| `GALLERIA_NEAR_ROUTE_LIGHT_*` | 10 | **19.0** | 190 |
| - route subtotal | **41** | | **904** |
| `BSW_EMERGENCY_FILL_*`, `BSW_EASTFILL_*` | 44 | 1.6-2.5 | 89 |
| exit signs, stair, breaker egress | 18 | 2.8 | 50 |

**41 fixtures carry 69% of all the light in the building, at six to eleven
times the band this project wrote down for itself.** The 44 lights that are
actually in the band carry 6.8% of it.

Those five families are the exact five that
`docs/FINDINGS-FIFTY-LIGHTS-ON-NO-CIRCUIT.md` identified by their intensities
as `Tools/rehabilitate_boswells_emergency_lighting.py`'s output - 34, 17/34,
19 - and that document's finding was that they *carried no circuit tag*. They
carry one now. **The circuit defect was fixed and the brightness defect was
laundered.** 34 cd on an emergency circuit is still 34 cd; it just passes
every audit this project owns, because every audit asks about tags.

Two smaller things the same census found:

**27 lights emit nothing.** `ANCHOR_EMERGENCY_LOWER` x12,
`ANCHOR_EMERGENCY_UPPER` x8, `BSW_KIDS_CEILING_FILL` x6 and
`BSW_CAPTURE_STORM_FLASH` are all at **0.0 cd**. They exist, they are counted
as lit by anything that counts actors, and they light nothing. That is this
project's recurring failure shape - *a correct system over an absent thing,
with a clean log* - in its purest form yet.

**10 interior lights answer to no breaker.** The eight `LLK_DOCK_CHAPTER_*`
lights at 18-29 cd, plus `BSW_CAPTURE_WITNESS_POOL`, carry **209 cd between
them, more than every emergency fill in the building combined**, and no
circuit tag, so they burn in both power states. The five lot lamps and four
wallpacks are also untagged and that is correct and deliberate -
`docs/FINDINGS-THE-STORE-HAD-NO-OUTSIDE.md` asserts it, because a car park
light is not on the store's breaker.

## 2. What a real closed store looks like, and why ours is not one

The research question worth asking is not "is this dark enough" but "is this
the lighting a shut building actually has". Three facts from the codes:

- **Emergency egress illumination** is specified at not less than **1
  footcandle (11 lux)** initially at the walking surface, with a minimum of
  **0.1 fc at any point**, and a permitted **maximum-to-minimum ratio of up to
  40:1**. It is required for **90 minutes**, after which it may have declined
  to 0.6 fc average and 0.06 fc minimum.
- **Energy code (ASHRAE/IES 90.1)** requires **automatic OFF for all
  luminaires** after hours. Entrances and exits are the one special case, held
  at **50% at night** rather than off.
- Nothing in any of it says a sales floor keeps a share of its fixtures lit.
  That is left to the operator.

Two consequences, and they both cut against what we built.

**A closed store is not on emergency power.** Emergency lighting is a
ninety-minute battery event. A store at 2am with nothing wrong is a store
whose mains went off on a timeclock, leaving self-illuminated exit signs, a
sparse security set, and whatever gets in through the glass. Our building is
running a *permanent* emergency state, which is a fine fiction for this
chapter, but we then lit it like a corridor rather than like a floor whose
power is out.

**Code's own permitted ratio is 40:1, and we are at 7:1.** Rendering the two
spaces at matched poses and reading the luminance distribution rather than the
mean:

| frame | mean | p10 | median | p90 | p90/p10 | % below 8/255 |
| --- | --- | --- | --- | --- | --- | --- |
| the mall, which Chris says is right | 22.9 | 0.00 | 2.9 | 65.0 | **unbounded** | **60.6%** |
| Boswell's ground, pose 2 | 14.3 | 0.72 | 4.5 | 38.2 | 53:1 | 54.6% |
| Boswell's ground, pose 1 | 28.9 | 1.79 | 23.2 | 59.9 | 33:1 | 29.8% |
| Boswell's deck, pose 2 | 32.0 | 2.79 | 23.4 | 68.5 | 25:1 | 23.7% |
| **Boswell's deck, pose 1** | 42.4 | **10.52** | 29.0 | 75.6 | **7:1** | **7.0%** |

**The mean was the wrong number all along** - the mall and the deck are 22.9
and 42.4, less than a factor of two apart, and they do not feel remotely
alike. What separates them is the bottom of the distribution. The upper deck's
darkest tenth still reads at 10 of 255. **It is lit five times more evenly
than the building code's own minimum standard for an emergency egress path
permits.** There is nowhere on that floor a thing could be standing that you
would not see.

And the ground floor is already in the real range at its darker poses. **This
is not "Boswell's is too bright". It is one floor and one circuit.**

## 3. What the craft literature says, honestly reported

Most of what is published on this is blog-grade and I am not going to dress it
up as research. What there is agrees on four things, and they are consistent
with the measurements above:

- **Pools, not a wash.** Use few lights, so the player moves between lit
  points and the gaps carry the tension. A dark baseline, and light only what
  the player needs to read or to fear.
- **Vagueness beats legibility.** Frictional's own retrospective argues horror
  wants the *opposite* of a fully legible scene, comparing a good vague system
  to a creepy photograph: enough to get an idea, with room left for the
  imagination. Their writer's version - the player's imagination is the best
  graphics card we have.
- **Fear is anticipation, and it needs spacing.** The same source reports that
  spacing scares further apart made players more frightened, not less. One
  academic attempt at this - a thesis that built a horror level in Half-Life 2
  - found that layout alone could induce tension, and that measured fear
  responses stayed low for most of the level. Tension is not continuous fear.
- **Don't go to pure black.** Keep a little bounce so the layout stays
  readable. Our 1.6-2.5 cd fill is exactly this and it is the right idea; it
  is simply being drowned by the 904 cd of route lighting on the same circuit.

One claim I could not verify and am recording as unverified: a widely repeated
"70% of fear is sound, 30% visual", attributed to Frictional. I could not find
it in their own material. It points at something true regardless -
`docs/FINDINGS-NOTHING-CAN-HEAR-THE-PLAYER.md` and
`docs/FINDINGS-THE-SWEEPER-IS-SILENT-WHILE-IT-MOVES.md` are both still open.

## 4. The thing nobody had looked at: there is no dark adaptation

`Tools/lock_boswells_exposure.py` sets, on the level's post-process volume:

```
override_auto_exposure_min_brightness = True
override_auto_exposure_max_brightness = True
auto_exposure_min_brightness = 0.5
auto_exposure_max_brightness = 0.5
```

Min equals max. Per Epic's own documentation that is **how you disable auto
exposure entirely**. So:

- **Walking out of a 34 cd egress pool into a dark department changes nothing
  about how that dark reads.** A real eye would be near-blind for several
  seconds and then recover. Ours is not, so the dark is never *more* than its
  pixel value, and the bright pool never costs the player anything to have
  stood in.
- **The lantern can never dazzle and a dark corner can never slowly resolve.**
  Both of those are free fear and we have disabled the system that provides
  them.
- It is also, probably, part of why the emissive pass felt like it did
  nothing: a seventeenfold cut at the fitting moved the lit ceiling by 0.04 of
  255, and with exposure pinned there was no second-order effect to pick it
  up.

**The lock exists for a good reason** and it must not simply be deleted: every
number in every findings document in this repository is comparable only
because exposure does not move between renders. The honest change is to put
the lock where the measurement happens - `Tools/shoot_map.ps1` - and give the
*level* a bounded range with slow adaptation, which Epic's docs and the
modding community both describe (a widened EV100 range plus a lengthened
transition). That is a real change with a real risk and it should be its own
pass, measured the same way.

## 5. What this says to do, in order

1. **Bring the 41 route lights into the band this project already wrote
   down.** 34 to 3, 19/17 to 2.5, or kill most of them outright and leave
   pools. This is one tool over five named families and it is reversible.
2. **Darken the deck ceiling.** It reads ~52 flat across the top third of
   every frame up there. In the mall the overhead is black with one bright
   strip. The 400 cm ceiling Chris asked for and the 78 fittings re-hung 26 cm
   under it are each correct and together make a lit lid.
3. **Tag or delete the 10 untagged interior lights**, so the breaker is the
   only thing that decides what is lit.
4. **Delete or restore the 27 lights at 0.0 cd.** Either is defensible. Both
   are better than a light that is counted and emits nothing.
5. **Then, separately, exposure** - because it changes every measurement in
   the repo and deserves its own before-and-after.

Light will buy the dread. It will not buy the scare, and I am not going to
pretend otherwise: there is one Sweeper on that floor with three patrol
points, leaving roughly 77% of it unwatched, and nothing in the building can
hear the player at all. **Nothing is hidden and nothing is hunting.** This
document is about the first half.

## Sources

- [The Art of Fear: Secrets of Horror Game Level Design](https://www.algoryte.com/blogs/the-art-of-fear-secrets-of-horror-games-level-design/)
- [How to Make a Horror Game Look Convincing on a Small Budget](https://www.itechguides.com/how-to-make-a-horror-game-look-convincing-on-a-small-budget-a-practical-visual-recipe/)
- [How Game Artists Can Guide Players Through Darkness](https://ohmypuns.com/blog/how-game-artists-can-guide-players-through-darkness-without-breaking-immersion/)
- [Frictional Games: 9 Years, 9 Lessons on Horror](https://frictionalgames.blogspot.com/2019/10/9-years-9-lessons-on-horror.html)
- [Four ways to design for horror, from Amnesia dev Frictional Games](https://www.gamedeveloper.com/design/four-ways-to-design-for-horror-from-i-amnesia-i-dev-frictional-games)
- [Interview: How Frictional Games Does Frightening Without Fighting](https://www.gamedeveloper.com/game-platforms/interview-how-frictional-games-does-frightening-without-fighting)
- [Horror Game Level Design: Technical Drawing To Trigger Fear](https://drwedge.uk/horror-game-level-design/)
- [Lost in terror: designing a playable horror level (thesis)](https://www.theseus.fi/bitstream/handle/10024/921913/Nyman_Joni.pdf?sequence=2&isAllowed=y)
- [Illumination Level Under Emergency Power](https://up.codes/s/illumination-level-under-emergency-power)
- [Illuminating the means of egress - Consulting-Specifying Engineer](https://www.csemag.com/illuminating-the-means-of-egress/)
- [Emergency Lighting Requirements: NFPA 101, UL 924, and More](https://www.industrialcommerciallighting.com/blog/emergency-lighting-requirements.html)
- [Planning Emergency Lighting Paths in Narrow Aisle Racking](https://hi-hyperlite.com/blogs/comprehensive-guides/emergency-lighting-narrow-aisle-racking-guide) (the 40:1 figure)
- [ASHRAE 90.1-2019: Application Summary (Lutron)](https://assets.lutron.com/a/documents/3672891_ashrae_2019_application_summary.pdf)
- [Auto Exposure in Unreal Engine (Epic)](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine)
- [Eye Adaptation - UE content examples](https://docs.unrealengine.com/4.27/en-US/Resources/PostProcessing/1_6)
- [Everything Must Go: Brian Ulrich's Photographs of Dark Stores and Dead Malls](https://www.architectmagazine.com/?p=89920)
- [Eerie photos of abandoned malls and retail stores (CBS)](https://www.cbsnews.com/pictures/erie-photos-abandoned-malls-and-stores)

## What is measured and deliberately not fixed

**Nothing was changed.** This is a census, three renders already taken, and
reading.

**The 40:1 figure is from a vendor guide, not from the standard.** The 1 fc /
0.1 fc / 90 minute figures appear consistently across code summaries; the
ratio appeared in one secondary source and I have not read IES or NFPA 101
directly. It is directionally safe - nobody's egress standard demands 7:1 -
but it is not a citation.

**The candela-to-footcandle comparison is not apples to apples.** This
document compares our authored intensities in candela against code figures in
footcandles at the walking surface, and those are different quantities. The
ratio argument does not depend on the conversion; the "1 fc" argument would,
and it is not made here.

**No real reference photograph of a moonlit closed department store was
found.** The dead-mall photography that exists is overwhelmingly daylight
through broken roofs. The night work that exists - Ulrich's dark stores - is
shot from the car park. If Chris has a memory of Boscov's at night that is
better evidence than anything I found, and it should go in `docs/` as a note.

**Nobody has played the fix**, because there is no fix yet.

---

**Answered 2026-11-28: Chris said "Dim the 41."** Step 1 is done and measured
in `docs/FINDINGS-THE-DIM-AND-THE-INSTRUMENT-THAT-COULD-NOT-SEE-IT.md`. Three
corrections this document needs:

- **It was 31 emitting fixtures, not 41.** The WING runs alternate live and
  dead and the family averages hid it, so the building's dead-light count is
  **37**, not 27.
- **The four poses in section 2 could not see the change.** The main egress
  run lies along x = 0 and both ground poses stand 12 to 21 m off that axis.
  Measured from inside the aisle the dim is real: mean −19%, p90 −26%.
- **The sky light was missing from the census here too**, because its
  intensity is not in candela. Directly tested, it contributes nothing to the
  interior - but no audit in this project had ever counted it.
