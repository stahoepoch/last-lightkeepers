# The rack was not see-through. It was not there.

**2026-11-28, correcting myself the same evening.** Chris, shown a camera
apparently standing inside a round clothes rack and seeing the whole shop:

> *"Fill"*

**I did not fill anything, because the rack was already full.** 720 of 720
sight lines out of the middle of one at a nine-year-old's eye are blocked by
cloth. What was actually wrong is that **three of the twenty-one round racks
were invisible in game while still solid**, and the camera I chose for the
screenshot was standing in one of them.

---

## 1. The claim I made, and why it was wrong

`docs/FINDINGS-YOU-CAN-HIDE-IN-A-RACK-BUT-YOU-CAN-SEE-THROUGH-IT.md`
section 4, and commit `846469b`, said:

> *"A 143 cm box is carrying the entire fiction... the first time a player
> stands in one and watches a Sweeper walk past through a gap they can see
> daylight through, the rule stops being believed."*

That was read off a dark screenshot. Two separate things made it wrong.

**`BSW_APPAREL_LOWER_ROUND_RACK_-1250_-1850` is hidden in game.** So are the
racks at (-3150, -1850) and (-2150, -1850). All three sit on the southern
row, all three block the player, and none of them is drawn. The camera was
in the middle of a rack that renders nothing.

**And `BugItGo` moves the pawn, not the camera.** `Tools/shoot_map.ps1`
drives the capture with `ghost, BugItGo X Y Z ...`, which puts the *pawn*
at that point; the view sits an eye height above it. Every "inside the
rack" still I took at z 124 was therefore looking out from roughly z 188 -
**over the top of a rack whose cloth stops at 136.5.** Shooting the same
rack at pawn z 60 fills the frame with cloth, which is what it should have
done the first time.

So: one invisible actor and one wrong camera height, producing a confident
claim about an art defect that does not exist.

## 2. The instrument that settled it

`assets/models/boswells/check_rack_occlusion.py` reads the committed OBJ and
fires 720 rays out of the middle of the rack at **124 cm** - decision row
90's nine-year-old - counting the ones that escape without crossing cloth.
It imports nothing and opens no editor.

```
SM_BSW_RoundRack.obj: 1240 triangles, 576 of them cloth, 156 cm tall
cloth spans z 75.5 to 136.5; the eye is at 124
720 of 720 directions are blocked by cloth (100.0%)
No line of sight leaves the middle of this rack at that height. It is cover.
```

It counts **cloth only**. The post, the base disc and the hanger bars are
not cover and counting them would flatter the answer.

This existed because stills could not answer the question. The map runs at
an emergency light level, the exposure lock is still an open defect, and
four separate screenshots were each dark enough to read either way. The
arithmetic was always there to be done - `round_rack()` places sixteen
garments at a 24 cm pitch that are 68 cm wide, nearly 3x overlap - and I
looked at pictures instead.

## 3. What actually changed

`Tools/unhide_boswells_round_racks.py` makes the three drawn. Nothing else:
no move, no scale, no collision change, no new actor.

```
UNHIDE 3 of 21 round racks are hidden in game
UNHIDE BSW_APPAREL_LOWER_ROUND_RACK_-3150_-1850 at (-3150,-1850) is now drawn
UNHIDE BSW_APPAREL_LOWER_ROUND_RACK_-2150_-1850 at (-2150,-1850) is now drawn
UNHIDE BSW_APPAREL_LOWER_ROUND_RACK_-1250_-1850 at (-1250,-1850) is now drawn
```

This is `HANDOFFS.md` X9's cost in its purest form - *"the keeper catches on
invisible geometry"* - except it was not a measurement being confounded,
it was me.

## 4. The lesson, which this project keeps paying for

The three recent misreads have the same shape and it is not "measure the
wrong variable" this time, it is **trusting a render in a map whose
exposure is a known open defect**. A screenshot of a dark room is not
evidence about geometry. The geometry is a file; it can be asked.

`check_rack_occlusion.py` is the general form of that: when the question is
"does this shape block sight", the OBJ answers it exactly, in a second, with
no editor and no lighting.

## 5. What is still true from the earlier pass

Everything except section 4 of it. All 21 racks block Visibility and Camera
and overlap Pawn; navigation is untouched so a Sweeper paths around them;
the sight-line trace into each rack's middle is blocked, 21 of 21; and body
passage is still **asserted from the Pawn response rather than swept**,
because Pawn is not one of this project's trace channels.

**Nobody has walked into a rack.** That has not changed either.
