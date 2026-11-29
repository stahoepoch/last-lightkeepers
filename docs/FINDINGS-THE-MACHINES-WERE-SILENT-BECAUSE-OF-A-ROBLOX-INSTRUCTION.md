# The machines were silent because of an instruction aimed at Roblox

**2026-11-29.** Asked whether the mannequins are staff or something that hunts
you, Chris answered the premise rather than the question:

> *"all robots are hostile, they are programmed to do their job, and save
> humanity. thats what makes all robots scary."*

**That closes one question and opens a sharper one, and it made a month-old
defect urgent enough to fix in the same hour.** For a month, neither of the two
enemies that exist in this engine made any sound when it woke.

---

## 1. What his answer settles

**No seventh enemy family is needed.** Chris's earlier *"mannequins should just
be stockers"* reads as a request for a new type, but `data/enemies.json`
already has **Stockers** - former job *"Shelf stackers"*, health 160, sight
range 70, the tallest thing in the roster. The machine he described is in the
file and has been since the roster was four types.

**It ratifies row 15**, which I proposed on 2026-10-21 - *"enemies are derived
from the job the place did"* - and which has sat PROPOSED for five weeks. Every
one of the six families carries a `formerJob`: floor cleaners, shelf stackers,
maintenance drones, display mannequins, indoor landscaping, mall security.
Chris just said that out loud as the reason they are frightening. Row 93
records it; he can lock row 15 on it.

**The motive is new and is nowhere in the project.** `GAME-THESIS.md` never
says why the machines are hostile. *"Save humanity"* makes them neither broken
nor evil but **correct** - and a nine-year-old loose in a department store at
night is merchandise in the wrong place. That also forecloses the softer
reading I had offered an hour earlier, that a mannequin busy stocking shelves
might be indifferent to the player. It is not indifferent. It is working.

## 2. The question it opens, which is bigger than the answer

**Not one of the six families' `behaviour` strings is its job.**

| Family | Former job | What it actually does |
| --- | --- | --- |
| Sweepers | Floor cleaners | swarm lit players — *and* file misplaced stock, in code |
| Stockers | Shelf stackers | *"Slow, tall, strong line of sight"* — a stat block |
| Glimmers | Maintenance drones | scan for 2 s, then tag |
| WindowWalkers | Display mannequins | stand still, then walk at a light |
| Ficus | Indoor landscaping | stand still, then creep at a light |
| Warden | Mall security | converge on the brightest point |

Four of those are "stand still, then move toward the light" or a sight cone.
**Nothing in this game stacks a shelf**, and the only enemy with work behaviour
in code is the Sweeper, whose job is floors. A roster defined entirely by
former jobs, whose machines do not do those jobs, is the gap Chris's sentence
makes visible. It is also, usefully, free design: the jobs are already written
down.

Only **two of the six have an actor at all** - `ALLKSweeper` and
`ALLKWindowWalker`. Stockers, Glimmers, Ficus and the Warden are data.

## 3. The defect his rule made urgent

`data/enemies.json` opens with:

> *"Every enemy must telegraph with sound before sight - that is an
> accessibility requirement, not polish."*

Row 16 is LOCKED on a stronger version of the same thing. **It was not being
met by either actor.**

- `ALLKWindowWalker::Act` broadcast `OnTelegraph` to **no subscriber**. A
  mannequin woke and walked at the player in total silence.
- `ALLKSweeper` played `/Engine/EngineSounds/1kSineTonePing`, a stock engine
  test tone, through a member named `TemporaryCueSound`.

A machine that is *always* hostile has to announce itself *every* time, so this
stopped being a backlog item the moment he said it.

### The cause was not a missing asset

All seven cues existed. `assets/audio/make_cues.py` renders them from
arithmetic - nothing sampled, nothing downloaded, each built from a **different
mechanism** so the families are tellable apart by ear. They are committed and
owned outright. `window-walker-wake-v1.wav` is described in the manifest as
*"stillness breaking: silence first, then a dry crack and a rigid creak"*,
which is exactly the cue the silent telegraph needed.

**They were never imported, because the instruction for what to do next was
written for Roblox.** `assets/MANIFEST.md` said:

> *"Not yet uploaded. These have no `rbxassetid` because nothing has been
> uploaded — that is an account action and Chris's to take. Upload, then record
> the ids in the Shipping table above and swap them into the rigs."*

There are no rigs and no `rbxassetid` in a UE5 build. Row 1 moved the project
to Steam and PC on 2026-10-27. **The next step after rendering these cues
pointed at a platform the project had already left, so it could never be
taken**, and nobody noticed because the step was written down and looked
finished.

This is a new failure shape for the list, and worth naming: **a correct
instruction aimed at a dead platform.** It is not a missing step, not a wrong
measurement and not a system over an absent thing. It is a complete, confident
next action that cannot be performed, sitting in the document whose job is to
say what to do next.

### What `Content/` ownership actually said

Both delegates carried a comment saying the sound was *"`Content/` and
Chris's alone (row 41), so this is the seam that waits for it."* Row 41 reads:
*"One active writer owns each authored `Content/` asset... `Content/Data/`
remains generated and owned by nobody."* These cues are generated - the master
is the script, the `.wav` is today's render - which puts them in row 41's own
exception, and `make_cues.py` closes with the instruction being followed here:
*"Import into Content/ and record the rows in `assets/MANIFEST.md` before
anything references them."* Four files had already been imported this way.

## 4. What changed

`Tools/import_enemy_cues.py` imported all seven into `/Game/Audio/<Family>/`,
asserting each loads as a **mono** `USoundWave` and refusing a partial import:

```
sweeper-telegraph-v1     -> /Game/Audio/Sweeper/sweeper-telegraph-v1        1.10s, mono
window-walker-wake-v1    -> /Game/Audio/WindowWalker/window-walker-wake-v1  0.82s, mono
stocker-telegraph-v1     -> /Game/Audio/Stocker/stocker-telegraph-v1        1.30s, mono
glimmer-scan-v1          -> /Game/Audio/Glimmer/glimmer-scan-v1             2.14s, mono
ficus-wake-v1            -> /Game/Audio/Ficus/ficus-wake-v1                 1.20s, mono
warden-approach-v1       -> /Game/Audio/Warden/warden-approach-v1           4.40s, mono
extraction-siren-v1      -> /Game/Audio/Run/extraction-siren-v1             4.00s, mono
```

**The Sweeper** now plays `sweeper-telegraph-v1` on telegraph, at pitch 1.0
rather than the fallback's 0.36 - that number existed to drag a 1 kHz test tone
into something that did not sound like a test tone, and re-pitching the real
cue would smear the grain rate that *is* the cue. The ping remains as a
fallback, because a missing content reference must not mute a readable
encounter.

**The WindowWalker** gained `MulticastPlayWakeCue`, spatialised, full volume to
its own 32-stud `wakeRange` and fading over the next 12. Deliberately shorter
than the Sweeper's 38: a body cracking is a local sound, and a mannequin you
can hear from across the floor stops being something you discover by walking
near it. It has **no fallback ping** - its cue exists, so a broken reference
should be a findable hole rather than a tone that makes the encounter look
finished.

`LLK.Enemies.Telegraphs` asserts what the month of silence actually turned on:
both references resolve, neither is the engine ping, neither lives in
`/Engine/`, and the two families do not share one sound. **44 tests pass, up
from 43.** The fix is a string in a `ConstructorHelpers::FObjectFinder`; a typo
yields null silently, with no error and nothing in the log, and that is this
project's oldest failure shape.

## 5. What is still wrong, said plainly

**Nobody has heard any of this.** Every claim above is a resolved asset
reference and an attenuation radius read off a class default. No listening pass
has happened, nothing has been played in PIE, and whether a 0.82 s crack reads
as a warning in a room at emergency light level is unknown.

**`OnStilled` is still silent, and it is the cue that matters most.** It fires
when the player hoods their lantern and the mannequin becomes furniture
mid-stride - the moment they *caused on purpose* - and there is no asset for
it. `make_cues.py` renders seven cues and none of them is a machine stopping.
Pitching the wake cue down is the one shortcut that script refuses on
principle, so this wants a real render. Silence breaking is a crack; silence
returning is not the same event backwards.

**Four families have a cue and no actor**, and one of them is the Stocker Chris
just described.

**Nothing plays a presence loop except the Sweeper.** `LLKSweeperPresence`
exists so a player can hear a machine *approaching* rather than only
announcing; the WindowWalker has no equivalent, so once its 0.82 s crack is
over it crosses the floor in silence. Whether a mannequin should hum at all is
a design question - its whole horror is being indistinguishable from the twenty
beside it - but a hostile machine that is inaudible while moving is the same
hole row 16 was written to close.
