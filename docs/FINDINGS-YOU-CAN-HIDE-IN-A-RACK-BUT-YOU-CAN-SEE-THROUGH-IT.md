# You can hide in a rack now, and you can also see straight through it

> **CORRECTED the same evening. Section 4 below was wrong.** The rack is not
> see-through: 720 of 720 sight lines out of the middle of one at a
> nine-year-old's eye are blocked by cloth, measured in the geometry rather
> than guessed from a dark still. What was actually wrong is that **three of
> the racks were invisible in game**, and the camera I used for the
> screenshot was standing in one of them. See section 6, added below, and
> `docs/FINDINGS-THE-RACK-WAS-NOT-SEE-THROUGH-IT-WAS-NOT-THERE.md`.

**2026-11-28.** Chris, describing the store he had just walked:

> *"i picture almost hiding in the circular clothes displays to escape
> robots, dodging into a fitting room, or just losing them in the line of
> sight."*

**All twenty-one round racks in the opening map now block sight and pass
bodies.** A machine's trace into the middle of one is stopped at a
nine-year-old's eye height; a keeper walks in. The navmesh keeps its hole, so
a Sweeper paths around the thing the child steps into.

**And the mesh does not support the fiction yet.** Section 4.

---

## 1. What changed

`Tools/make_boswells_racks_hideable.py` finds round racks **by mesh, not by
label** - the census that reported zero mannequins on a floor holding two
searched labels, and these racks carry three different prefixes - and sets
each one's collision proxy to:

| Channel | Response | Why |
| --- | --- | --- |
| Visibility | **Block** | the trace `LLKPerception::Notice` casts |
| Camera | **Block** | so the view does not pop outside the rack |
| Pawn | **Overlap** | a keeper pushes in; so can a WindowWalker |
| navigation | **left on** | a Sweeper still walks round it |

That last row is the asymmetry the chapter wants and it is one boolean: the
machine goes round, the child goes in.

Twenty-one racks: nine authored apparel racks, eight of this week's spine
islands, and four in the Galleria shops.

## 2. The seven that had no proxy, and why that mattered

Seven of the authored racks could not be paired with a collision cuboid.
Two or three *other* hidden solids sat within 120 cm of each - which is
`HANDOFFS.md` X9 and the 184 overlapping prop pairs showing up again, the
apparel lattice having been laid over things already standing there.

Nearest-wins would have picked a neighbour's proxy and quietly made **that**
see-through, so the pass disambiguates by shape: a rack's own proxy is the
cuboid cut to the rack mesh's bounds, and nothing else nearby is that size.
For these seven the answer came back *zero rack-shaped candidates*, which
turned out to mean they carry their own collision rather than farming it out.
The first draft `continue`d at that point and reported "0 of them are
rack-shaped", which was true and hid the actual answer.

## 3. What is proved and what is asserted

**Proved.** A line trace on the Visibility channel from 400 cm out to the
centre of each rack, at **124 cm** - decision row 90's nine-year-old - is
blocked. 21 of 21.

**Asserted, not proved.** That a body can get in. Pawn is not one of this
project's trace channels and `TraceTypeQuery1` is Visibility, so a sweep
would have been cast on the wrong channel, come back blocked, and looked
like a failure while meaning nothing. An earlier draft computed exactly that
sphere trace and threw the result away, which is worse than not testing -
it reads as evidence. The pass now says so in its own log:

```
Body passage is asserted from the Pawn response on 21 proxies, not swept -
Pawn is not a trace channel in this project. Walk one in PIE before
believing it.
```

## 4. ~~The rack is see-through, and the collision box is lying for it~~

**This section is wrong and is kept so the mistake is legible.** Section 6
replaces it.

`rack_outside.png` shows what `SM_BSW_RoundRack` actually is: a cruciform
rail with a handful of garment panels hanging off the arms, 143 cm across.
It is mostly air.

`rack_inside.png` is the camera standing in the middle of one at 124 cm. You
can see the whole department - the tables, the MENS sign, the far wall.
Nothing occludes.

So the state of this mechanic is:

- the **collision proxy** says a sight line into the rack is blocked, and
- the **art** says you are standing in an open cross of coat hangers.

A 143 x 143 box is carrying the entire fiction. That is this project's
recurring failure shape pointed in a new direction: not a correct system
over an absent thing, but a correct system over a thing that *looks* absent.
The first time a player stands in one and watches a Sweeper walk past
through a gap they can see daylight through, the rule stops being believed.

**The fix is merchandise, not collision.** `round_rack()` in
`assets/models/boswells/make_fixture_kit.py` needs a full ring of garments
dense enough that the inside view is cloth - which is also the second half of
what Chris asked for in the same message, *"density of clothing and products
is cool"*. That is a mesh regeneration and a reimport, so it is its own pass.

## 5. What else is unchanged

Navigation rebuilt; the Sweeper still reaches the keeper at **11,174 cm and
66.5 s**, identical to before, because the navmesh hole is still there. 42
tests pass.

**Nobody has walked into a rack.** Everything above is a trace, a property
read back off the map, and two editor stills.

**Clothing runs and four-ways were not touched.** Those are long solid
masses with a back - you hide *behind* them and that already works. Only the
free-standing round racks are things you hide *in*.

**Fitting rooms are still upstairs.** `BSW_REALITY_FITTING_LOBBY_FLOOR` and
the Galleria shell's four cubicles sit above the mezzanine underside, so the
other half of Chris's sentence - *"dodging into a fitting room"* - has
nothing on the opening crossing to dodge into.
