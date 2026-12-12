# Decision log

Every binding call on this project, who made it, and where the reasoning lives.

Three agents and one human have made dozens of these across commit messages,
notes files and chat. They were becoming unfindable, which is how a guardrail
gets deleted by someone who never knew it was one.

**Status means:** `LOCKED` — do not change without Chris. `PROPOSED` — written
down, not yet ratified. `OPEN` — named, undecided, waiting on someone.
`SUPERSEDED` — kept for provenance, no longer directs current work. A later
explicit Chris ruling controls when it conflicts with an earlier row.

## Current product direction

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 92 | **Build a solo, first-person, story-led horror RPG with stealth and environmental puzzles in Unreal.** The journey through the store and mall is the product; a co-op raid, extraction payout, and Roblox release are not its organizing loop. Existing systems may be reused where they serve this game. The player must be able to move through a believable store, hide, flee, use the lantern for a real purpose, and advance toward family and home. | LOCKED | Chris, 2026-11-14 | Chris: *"it's not 2 players, it's not extraction per se, it's not roblox.... it's kind of a horror RPG stealth puzzle"* and *"walk through aisles, duck behind counters, run away from robots, with really nice assets, textures and lighting."* This sets product direction; it does not ratify every mechanic in proposed rows 84–91. Current implementation proof is `docs/ROADMAP.md`. |
| 105 | **Lightning flashes make the keeper visible; WindowWalkers stay put in the dark between flashes** | LOCKED | **Chris, 2026-11-28** | Chris: *"lightning flashes DO make the player visible to enemies"* and *"WindowWalkers stay put in the dark between flashes."* This amends `FIXTURE-LIGHT-CONTRACT.md` narrowly and does not touch row 5: light still attracts danger and never repels it. Limits, each guarded by `tests/light-authority.test.mjs`: the flash window only (not the surge, stutter or brownout); detectability only, at intensity 0, so a flash never makes a relic legible or gives the Warden a target; and no fixture joins the light field. The skeleton is `ULLKLightningSubsystem` with states dark, flash, surge, intermittent and brownout over `LLK_Circuit_<Name>` tags on mains lights. Auto strikes are off until tuned. **Renumbered 2026-12-01, was row 93.** `DECISIONS.md` carried two rows numbered 93 and two numbered 94, in the Current product direction and Content tables, with different content in each. Rows 95 and 96 and `docs/PROPOSAL-LIGHT-IS-THEIR-POWER.md` cite 93 and 94 meaning the Content pair, so the Content pair kept the numbers and this row moved. Nothing about the decision changed. |
| 106 | **The lantern has a brightness dial and a sputter; perception reads the authored level, never the flicker** | PROPOSED | Chris, 2026-11-28 (the dial and sputter); mechanics by Grok Bot for review | Chris: *"the Lantern gets a brightness dial and a sputter."* The dial is row 80's named levels made playable: a server-authoritative, replicated level index on `ULLKLanternComponent`, mouse wheel or Q/R, clamped rather than wrapped. Brighter is more visible because each level authors its own detectability. The seeds are Chris's from `HANDOFF-CODEX-LANTERN-LEVELS.md` (Hooded, Working, Open; default Working), which makes the default reach 20 studs once `DA_Lantern` is reimported. The sputter scales only the visible intensity and deepens with low charge; charge is infinite today, so it is a faint breathing for now. **Renumbered 2026-12-01, was row 94.** `DECISIONS.md` carried two rows numbered 93 and two numbered 94, in the Current product direction and Content tables, with different content in each. Rows 95 and 96 and `docs/PROPOSAL-LIGHT-IS-THEIR-POWER.md` cite 93 and 94 meaning the Content pair, so the Content pair kept the numbers and this row moved. Nothing about the decision changed. |
| 104 | **The lantern's look is the Inspection Wand (H1): a short sealed-cell barrel with an iris, and a glass cube that faces the child who carries it.** About 28 cm, held like a flashlight. The iris is the Hooded / Working / Open dial. A mid-barrel lattice window shows the sealed glass cube so the carrier can see that the lantern is lit even when the aperture points down or away (the finding in commit `d81030d`). The cube's glow is cosmetic and is not a `LLKLightField` source. A glyph wheel with three original glyphs is the detent and the sputter tell (the cube cools toward a red ember). A slim ring collar is the only armillary leftover on this housing; how much more ring belongs is still open. The shutter is a separate sleeve; whether it also covers the lattice window is still open. 2700 K amber. No verbatim fraternal emblems (`PREMISE.md`). The shape maps onto existing `llk.Lantern.Form` 1 (lens head); it is not yet built, and Form 4 (the armillary in commit `8ed1cb7`) is an exploration, not this choice. Also still open: whether the glyphs are a learnable alphabet, and the stowed pose. | LOCKED | **Chris, 2026-12-01** | Chris, choosing among look concepts: *"i like a combination of somehow C, D, E. mostly the wand with the iris eye."* Then, approving H1 and a local docs commit: *"commit the docs, i like the choice."* Recorded in `docs/LANTERN-LOOKDEV.md`. The concept page is [Lantern look: the Iris wand hybrid](https://cursor.com/canvas/store-cd8a541e-9f52-44c9-8a64-77b5e5547bac/dc74394b-0396-44ab-b602-0c137579513c). |

Rows 36, 50, 51 and 52 are superseded by row 92 and Chris's earlier *"no co
op"* ruling. Row 89 records the solo decision. Rows 3, 28 and 43 were
amended for the current chapter: they keep scope discipline and the store's
teaching role without restoring banking, a sealed-store scope cap, or a co-op
extraction curriculum. Row 85's absolute *no extraction* and its camp-failure rule remain
proposed: Chris said *"not extraction per se"*, which rules out a raid payout
as the product loop without forbidding every future leave or return mechanic.

---

## Platform and scope

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 1 | **Steam, PC-first.** Last Lightkeepers is a desktop game. There is no parallel Roblox version | LOCKED | Chris, 2026-10-27 | "Choose Steam. PC-first. No parallel Roblox version." Reverses the handoff's sequencing rather than advancing it. The authored thing this design asks for - a dense department store, serious lighting, sound, animation, private expeditions - is a small Steam game, not an experience that must also hold up on a phone at low graphics, where shadow quality degrades and dense lights are the headline performance cost. Nothing in `src/` ports. `docs/PLATFORM.md` |
| 2 | No PvP in this game. Adding it would replace the design, not extend it | LOCKED | Chris, handoff; re-scoped 2026-10-27 | Handoff, "Resolved design decisions". The supporting evidence in `reports/` - PvE is the million-CCU tier on Roblox - went with row 1; **the rule did not.** On 2026-10-27 Chris named "Counterstrike style multiplayer or something way later" as a thing to consider. That is logged as **O6**, undecided, and a later competitive mode would be a different product sharing a setting - it does not unlock this row for Last Lightkeepers |
| 3 | Do not expand scope before the opening chapter passes its playtest question | LOCKED | Chris, handoff; amended 2026-11-14 | The old bank-and-repeat-raid question was superseded by row 92. Current gate: can a fresh player orient, use the lantern for a reason, answer a machine cue, escape, solve a route and reach the chapter end wanting to continue? `docs/ROADMAP.md` |
| 4 | One mall, and it is the Galleria | LOCKED | Chris, 2026-10-21 | "Whatever mall u built is our mall… let's unify and stop having 8 malls." `NOTES-FOR-CODEX.md` |
| 28 | **Build one dense, furnished department store first.** The opening chapter crosses from Boswell's through the Galleria toward Sayers; later places are earned, not cut | LOCKED | Chris, 2026-10-26; amended 2026-11-14 | Originally: "the game begins with one sealed department store and earns its expansion." The store-first density rule survives. Chris later named Boswell's-to-Sayers as the crossing; row 92 makes the campaign, not a sealed extraction store, the product. `docs/THE-STORE.md`, `docs/ROADMAP.md` |
| 29 | Progression is a ladder of **practical recovery jobs**. Each one changes something visible, opens a route or a tool, and wakes a new threat. Never "collect ten glowing widgets" | LOCKED | Chris, 2026-10-26 | The opening five rungs are his. `docs/QUESTS.md` |
| 33 | The Roblox project is a **design reference and prototype archive**. Not a second product, not maintained, not shipped | LOCKED | Chris, 2026-10-27 | "Keep the Roblox project only as a design reference and prototype archive - not a second product to maintain." Nothing is deleted; nothing is advanced either. Lanes, tag contracts and worklists in this repo describe a frozen prototype from here on |
| 34 | The first thing **built** is one department store, vertical slice. A build order, **not** a scope cut - see row 38 | LOCKED | Chris, 2026-10-27 | "Build one PC-quality department-store vertical slice. Do not try to recreate the whole mall yet." Carries row 28 across the platform change unaltered - the sealed store was always the shape of version one, and the rest is earned rather than cut. The word doing the work here is *first*: this row says where the shovel goes, and says nothing about how big the game is |
| 38 | **The whole world is the game.** All the levels, the whole mall included, reached by progression - and each expansion arrives as **more danger**, not just more floor | LOCKED | Chris, 2026-10-27 | "We will have all the levels, including the whole mall. It starts off small, progressesion. Danger." Settles any reading of rows 28 and 34 as a trim. The ladder in `docs/QUESTS.md` and the zones in `docs/ZONES.md` are the shape, and they already carry the rule that makes expansion mean something: danger is a function of how close to the city you get, and each zone inverts the previous one's core constraint. **A new level that is not more dangerous than the last one is wallpaper** - that is the test every future zone has to pass, and it is why the store comes first rather than the mall: the first building has to teach the fear that the second one escalates |
| 35 | Engine: **Unreal Engine 5** | LOCKED | Chris, 2026-10-27 | "The next real decision is engine, not platform. My recommendation is Unreal Engine 5." The reasoning is his: the strongest path to wet, decayed department-store lighting, dense interiors, cinematic sound and believable enemies - "the right kind of hard, because we would be building the actual game once." Ratified the same day: "We use unreal." **This is the choice that cost the most to reverse, and it is now the floor the project is built on** - every art, lighting, audio and animation decision from here assumes it, and reversing it later discards more work than the Roblox freeze did. Written down as his, on his words, rather than inherited by default |
| 36 | Solo, or private co-op for 1-4 friends. No public matchmaking | SUPERSEDED | Chris, 2026-10-26, restated 2026-10-27 | **O5** decided this before the platform did, and PC makes it cheaper rather than harder: no server browser, no strangers, no persistent world. "Definitely single player or co op" |
| 37 | Wider testing uses a **Steam Playtest child app**, not main-game beta keys | LOCKED | Chris, 2026-10-27 | Steam's own recommendation, and a Playtest can be opened or closed without touching the main game's store or review state. The reserved packages have roles now: Developer Comp for us, Beta Testing for a few trusted players, Playtest for anything wider. `docs/PLATFORM.md` |

## The core rules

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 5 | Light reveals value and attracts danger. There is **no** "light repels enemies" exception | LOCKED | Chris, handoff | Handoff, "Important simplification". Softening this deletes the game's only decision |
| 6 | Storm Charge only ever rises. Darkness slows it; nothing reverses it | LOCKED | Chris, handoff | Handoff |
| 7 | The Warden is unkillable and drops nothing | LOCKED | Chris, handoff | It is the meter with a body. If it can be killed, the meter stops meaning anything |
| 8 | ~~Banked loot survives a wipe entirely; carried loot is halved~~ **SUPERSEDED 2026-10-26.** Only extraction secures loot; a wipe or an expired timer loses the whole carried haul. Disconnect uses the same rule | LOCKED | Chris, 2026-10-26 | O3 below. The handoff's banking rule was retired with the bank itself |
| 9 | The Anchor Revive is **solo-only** — one per run, paid for with a Storm Charge spike | LOCKED | Handoff; enforced by Claude 2026-10-20 | Commit `2bb8b84`. Granting it to a crew silently breaks the whole-crew-down wipe |
| 10 | Lantern charge is unlimited — the cost of light is the meter, not a fuel gauge | LOCKED | Chris, 2026-10-20 | "i don't think the lantern should ever run out… the risk is always having it on." `data/lantern.json` |
| 11 | A downed Lightkeeper keeps the crate | LOCKED | Chris, 2026-10-20 | `data/lantern.json`. The old flag only cleared the carry slot, so the drop was cosmetic |
| 12 | The lantern multiplier uses the **`diminishing`** curve. No keeper's light is ever free | LOCKED | Chris, 2026-10-27 | "Switch storm-charge.json to the diminishing curve so no keeper's light is free." Proposed by Claude 2026-10-20 as `b4b1813` and left off for a week. The clamp made a fourth lantern cost the crew nothing, so a four-player run was always the shortest one; diminishing self-limits at 4.75x and keeps the 2.5x one-lantern anchor exactly. `maxMultiplier` is now inert. Closes the open call in `docs/VERTICAL-SLICE.md` |
| 44 | **First person. Always.** Third person is not a fallback camera and not an accessibility option | LOCKED | Chris, 2026-10-28 | "First person. Lock it." His reasoning, and it is the strongest statement of row 5 the project has: *"the lantern rule is stronger in first person: you cannot peek around a corner your light does not reach, you feel the darkness close in, and holding/carrying/reviving all become physical actions instead of animations you watch from behind."* Third person would quietly refund sight the lantern did not buy, which is the mechanic's only currency - "it creates a different, less frightening game." Three build consequences, his: the lantern, hands, carry states, tools and the downed crawl are **first-person systems from day one**, not a camera setting applied later; there is no third-person fallback to keep working; and the first slice needs **no full-body player animation beyond what co-op players see of each other**, which is a real saving for a team of one. Settles the contradiction logged in `docs/PLAN-RECONCILIATION.md` item 1 - `ROADMAP.md` M1.1 was right, and Chris corrected `STEAM-PRODUCTION-PLAN.md` himself |
| 30 | Keepers **can** fight back, earned at ladder rung 2 and bounded by one rule: you win the fights you start. Nothing carried kills an enemy that has already seen you | PROPOSED | Chris + Claude, 2026-10-26 | "We might need to fight them." `docs/COMBAT.md`. Settles a contradiction the handoff shipped: five enemies have health, the code writes it, nothing could ever reduce it |
| 31 | The lantern and a tool compete for the same hand. Never both | PROPOSED | Claude, 2026-10-26 | `docs/COMBAT.md`. Makes combat cost light instead of costing a new resource, and gives a crew two jobs |
| 32 | The hall's four rooms cost **1 / 3 / 6 / 10** crates - a first-session door, then a widening gap | LOCKED | Chris, 2026-10-27 | "Keep the 1/3/6/10 room costs for now." Claude's proposal of 2026-10-26, read and kept rather than ratified by default. "For now" is his: a playtest may move them, and only he moves them. `data/ledger.json` |
| 80 | **A lantern has named levels. Detectability is authored per level, enemy reach is continuous in it, and gameplay resolves to the named state while the visuals lerp between them** | LOCKED | Chris, before 2026-11-04; transcribed 2026-11-04 | *"Transitions smoothly lerp visually, while gameplay resolves to the named state."* **This row was reconstructed, not written.** Twelve places in `Source/` cited "row 80" while `DECISIONS.md` ended at 79, so the rule the code has obeyed for weeks had no row; `LLKPerception.cpp:97` calls continuous detectability *"the whole of row 80"*, which is what fixes its content. Three consequences, all already built and tested. `FLLKKeeperSenses::Detectability` replaced `Brightness` in candelas, because a threshold derived from intensity cancels and a keeper's own lantern sits at distance zero, so every lit keeper cleared the bar at any brightness and a hooded setting could not mean anything. A Sweeper's authored `aggroRadiusDark` 12 and `aggroRadiusLit` 38 became the ends of a range, `Lerp(Dark, Lit, Detectability)`, with the ends unchanged. And `GetLitLightSources` reads `GetGameplayRadiusCm()` rather than `AttenuationRadius`, because the attenuation radius is a value a cosmetic crossfade is allowed to move - the reason `GetGameplayRadiusCm()` exists at all. `LLKLanternLevelTest.cpp:287-292` proves the seam by shoving the attenuation radius to a quarter and asserting the gameplay reach does not follow. **Row 82 is the same principle, stated for position instead of reach** |
| 81 | **Physical honesty over authored feel.** If a thing would move in reality, it moves — the keeper's hand, and so the lantern, and so what the lantern lights. A number that exists only because it felt right is a worse answer than the real one | LOCKED | Chris, 2026-11-04; renumbered from 80 on 2026-11-04 | *"We're going for realism so if a lantern moves and it's supposed to move then it moves. We ought to find out what the real physics is of these things. I mean I don't want it to be all fake. Looking like if you get knocked down a little bit your hand moves your lantern moves. Everything moves you kind of shift around. That's the name of the game."* Ratifies the look-pitch travel in the gameplay light anchor (`FINDINGS-LANTERN-ANCHOR-ORIGIN.md`) rather than fencing it out - about **88 cm**, being the 42 cm forward offset of `LanternAnchor` swinging through UE's default pitch clamp of +/-89.9 (nothing in `Source/` or `Config/` authors a narrower one) - **corrected back from 84 on 2026-11-04, and the 84 was a real arithmetic slip rather than a different reading.** World Z is `152 + 42*sin(p) - 19*cos(p)`, which is **not monotonic in pitch**: 84.00 is exactly the difference between the two endpoints, `z(+89.9) = 193.97` minus `z(-89.9) = 109.97`, and it misses the interior minimum at `p = -atan(42/19) = -65.66` where z is **105.90**. 193.97 - 105.90 = **88.06**, which is also what `FINDINGS-LANTERN-ANCHOR-ORIGIN.md`'s table has listed throughout, both endpoints included. Genuinely unclamped would be 2*sqrt(42^2+19^2) = **92.20**, so the label and the number disagreed with each other too. The diagnosis attached to the 84 - that 88 was the capsule half-height surviving from the retracted 240 cm finding - is the coincidence that file explicitly warns about: 88.06 equals the capsule's 88 by accident, and the retraction did not leave it behind - and sets the standard the feel model is now measured against. `FINDINGS-LANTERN-PHYSICS.md` does the measuring: the real numbers disagree with five of the current ones. **This row is a licence to derive, not a licence to invent.** Authored values stay Chris's; what this row changes is that a derived physical number now beats a hand-picked one, provided its derivation is written down beside it |
| 82 | **The pendulum is cosmetic; the stable mount is gameplay.** The visual arc drives mesh, visible source, cone, trail and landing ring. The mount drives gameplay radius, detection, relic inspection and infrastructure interactions. The pitch/aim arm drives gameplay direction | LOCKED | Chris, 2026-11-04 | *"Keep pendulum sway cosmetic. Use the lantern's stable hand/mount anchor for gameplay origin and aim, but never let its 1 Hz visual arc pulse relic reach or enemy notice. A player shouldn't become detectable - or lose a valid 'Present' interaction - because the bail happened to be at one end of a swing."* Bounds row 81: physical honesty governs what the player sees, never what the game adjudicates. `FINDINGS-COSMETIC-GAMEPLAY-SPLIT.md` audits the code against it. **Mostly already true, and structurally rather than by convention:** cosmetic sway is written to the light component's relative offset, one level BELOW `LanternAnchor`, so the attachment order is what prevents it reaching `GetGameplayLightLocation()`. Detection is queried at the keeper's position, not the lantern's; relic legibility adds a visibility trace and a two-sample debounce; "Present" consults no light at all. Two gaps the audit found, one now closed. `LLKInteractorComponent.cpp` built the Anchor Revive's distress pulse from `Light->AttenuationRadius`, the cosmetic value - the same defect row 80 fixed in `GetLitLightSources` and missed here, and it mattered because the pulse enters the field at `Detectability` 1.0 to wake the room; fixed 2026-11-04 at `:467` and guarded by two checks in section 7 of `tests/light-authority.test.mjs`. **Re-confirmed the same day against a measurement that invited the opposite** (O10): a physically honest sway in the gameplay light would have moved detectability by 0.21%, worth 1.5 cm of a Sweeper's 12-to-38 stud aggro radius, and Chris declined it on cost rather than physics - *"it buys 1.5 cm of invisible behavior while creating two meanings for 'lantern position'. That's not worth another seam or exception."* So this row is not a cautious default; it is the cheaper of two measured options. Still open: `FLLKLightSource` carries **no direction**, so the aim clause governs a mechanism that does not exist yet: gameplay light is a sphere while the visible cone is 110 degrees, which means a keeper is detectable, and can read relics, in directions they cannot see |
| 83 | **The narrative set is Grok's lane. Quests, story and progression are owned where they are written, and a story that needs a rule files a note rather than a number** | LOCKED | Chris, 2026-11-05 | *"Ratify the lane."* Ratifies the proposal that had been standing in `HANDOFFS.md` since 2026-11-02, raised after Chris's *"grok is basically musing with quests, and story and progression."* Six files leave `docs/**` for Grok: `QUESTS.md`, `CAMPAIGN-SHAPE.md`, `PROGRESSION-GAP.md`, `REWARDS.md`, `SPINE.md`, `THE-WORK.md`. Claude keeps the systems docs, the findings, the traps, `ADVERSARY.md`, `DECISIONS.md` and `HANDOFFS.md`. One owner per file, unchanged. **The constraint is what makes a fourth writer safe, and it is rows 27 and 41 applied to prose:** the story may ask for a mechanic, it does not get to specify one. A quest or a reward that needs a *rule* is a handoff row in `HANDOFFS.md`, never a number and never a C++ change; values stay in `data/*.json`, Chris's. **What this row does not do is ratify any content.** A lane grants a writer, not an authority - the same distinction that keeps `docs/**` from being a place Claude decides balance - so nothing already written in those six files becomes a decision by being handed over, and the hard-run section of `WORLD-SYSTEMS-BOARD.md` stays proposed. **One seam is left open on purpose:** that board is Claude's file and holds Grok's research, which is two writers in one file, the thing the table exists to forbid. It was not resolved here because resolving it either moves a section out of a Claude file or moves Grok's findings to handoff rows, and both are Chris's call. `HANDOFFS.md` carried it as **G3**. **Resolved the same day, and the resolution was the more expensive of the two:** Chris chose *"Move the section"*, so the board's hard-run section became `docs/THE-HARD-RUN.md`, Grok's, moved byte-identical. The cost he accepted with it is the correction channel — the numbers in that file are Grok's to maintain, and a finding against them is a row in `HANDOFFS.md` rather than an edit, the same rule that governs `Tools/**`. **The reason the cheaper option lost is worth recording, because it was not a preference:** `FLEET.md` already made the board *"append-only, anyone; never rewrite another's entry"*, so keeping Grok's research inside a Claude file left two live rules pointing opposite ways — the lane table said Claude maintains it, the board rule said Claude may not rewrite it, and `35d73c2` had already done the thing both readings disagreed about. A seam that can be argued either way after the fact is the one worth paying to remove. The first question pointed at the new lane is `PROGRESSION-GAP.md`, open since 2026-10-26: a finished run pays out and there is nothing to spend it on |

## Content

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 13 | Six enemy types: Sweepers, Stockers, Glimmers, Window Walkers, Ficus, Warden | LOCKED | Chris, 2026-10-20 | Was four. Window Walker approved ("Keep the window walker, I want it"), Ficus approved ("Codex did it, I like the ficus"). `data/enemies.json` |
| 14 | Glimmers: 2-second scan, 20-second tag, all robots learn the position. No Storm Charge tax, no permanent Warden waypoint | LOCKED | Chris, 2026-10-19 | Handoff, "Resolved design decisions" |
| 15 | Enemies are derived from the job the place did. Staples everywhere, locals per zone | PROPOSED | Claude, 2026-10-21 | `docs/ZONES.md`. Already true of the roster; makes future enemies derived rather than invented |
| 16 | **Every enemy telegraphs before sight through at least two distinguishable channels, one of which may be sound** | LOCKED | Chris, handoff; **rewritten 2026-10-28** | An accessibility requirement, not polish - and the original form was failing at it. The old rule said *sound before sight*, which made audio the only warning channel. Microsoft's Xbox accessibility guidelines require key information on two or more channels and name audio-only danger cues as an anti-pattern; in co-op, voice chat is already occupying the audio channel, so a crew talking over a cue is a crew that never got one. Chris's rewrite keeps sound as the **primary** warning "because it is scary and directional" and pairs it with readable physical evidence: moving shadows, flickering fixtures, disturbed merchandise, footprints, silhouette changes, and UI-safe visual or haptic indicators where appropriate. His line is the test: **"Voice chat must never be the reason someone misses a threat."** This also repairs the curriculum in `docs/THE-STORE.md`, which taught through darkness, light and monster audio - exactly the two single channels the guidance warns against. **That repair landed 2026-10-29, and it was a day late:** for a day the curriculum carried an amendment stating that each lesson "needs a physical tell as well as a sound" without supplying any, which is a note about a fix rather than a fix. The curriculum table now has a second-channel column filled in per floor. The sharpest find was lesson four, whose exam read *"sound stops arriving from a direction you can use"* - a lesson taught by taking the audio channel away, so for a deaf or hard-of-hearing player it was not a hard floor but a floor with no lesson on it, which is the exact failure this row exists to prevent. The Third floor now takes **sightlines** instead, which its own art direction already said it did ("showroom walls cut the floor into rooms"), so nothing in the building moved. `tests/curriculum.test.mjs` now fails if any lesson loses its second channel or if that sentence returns, and was verified against the original violation. `docs/SOUND.md` |
| 43 | **The department store is the tutorial.** There is no separate training level or tutorial mode. The first building teaches the game by being played | LOCKED | Chris, 2026-10-27; curriculum amended 2026-11-14 | Chris: "The department store is the tutorial." It teaches solo movement, cover, machine cues, lantern value and cost, environmental puzzles, and the first story destination through its space. The former loot/burden/meter/extraction lesson for four friends belonged to the raid product and is retired by row 92. The store's ruin gradient remains useful research: `docs/THE-STORE.md`. A floor is judged by whether a fresh player learns through play, not by route connectivity alone. |
| 93 | **Every machine is hostile, always, and the horror is that each one is doing its old job correctly. They believe they are saving humanity** | PROPOSED | Chris's own words, 2026-11-29 | Chris: *"all robots are hostile, they are programmed to do their job, and save humanity. thats what makes all robots scary."* **This mostly ratifies row 15**, which I proposed on 2026-10-21 - *"enemies are derived from the job the place did"* - and which has sat PROPOSED since. `data/enemies.json` already encodes it: every one of the six carries a `formerJob`, from floor cleaning to indoor landscaping. Chris can lock row 15 on this. **What is new is the motive, and it is nowhere in the project.** `GAME-THESIS.md` does not say why the machines are hostile; this says they are not malfunctioning and not malevolent, they are *correct*, and a child in a department store at night is merchandise in the wrong place. That is also what forecloses the reading I offered on 2026-11-29 - that mannequins which stock clothes might be indifferent to the player. **It closes one question and opens a sharper one.** Closed: the mannequins stay hostile, so no seventh enemy family is needed and the Stocker family already in the roster is the shelf-stacking machine Chris described. Open: not one of the six families' `behaviour` strings is its job. The Stocker's is *"Slow, tall, strong line of sight"* - a stat block. Nothing in the game stacks a shelf, and only the Sweeper has stock behaviour in code. A roster defined by former jobs, whose machines do not do those jobs, is the gap this row makes visible |
| 94 | **The chapter's exit is the building's own logistics: restore the power, hide in something the machines read as stock, and be shipped out** | PROPOSED | Chris's own words, 2026-11-29 | Chris, immediately after row 93: *"And that just made the entire mall click for me. It's about restoring its power, and hiding in stock, like a box, that gets treated as stock, So I can trojan horse out of the mall."* **It is the mechanical consequence of row 93**: if every machine is always hostile *and* correctly doing its old job, then its job is the exploit, and being filed is how an indifferent building removes something that is in the wrong place. **Two of the three verbs are already built** - `ALLKBreakerPanel` with 104 `LLK_Mains` lights and `ULLKPowerSubsystem` (power on is the loudest act in the game at 70 studs of noise), and `ELLKSweeperState::Stock` with `FindMisplacedItem`, `NearestStockBay`, an approach timer and three cues. The destinations already sit together: `ANCHOR_STOCK_BAY_RECEIVING` (3300, 2100), `ANCHOR_LOADING_DOCK_EXIT` (0, 2475) and the breaker (-3650, 2124) are one corner of the map, because that is where a real store's receiving area is. **What is missing is one mechanic**: there is no container a player can get inside, and filing is a relocation rather than a carry - the whole value is the ride, and a teleport at the end of a timer is the same state machine with none of the experience. **And the filing has never run.** The notice gate is 12 studs; the nearest relic comes 41.3 studs from the patrol route, which is three points on the mezzanine while the bay and three relics are on the ground floor. **Cites the conflict with row 85**, which proposes no extraction: this is a leave with no haul, payout, timer or hold, which row 92's note already permits - but it means `ANCHOR_LOADING_DOCK_EXIT` should stop being an `ALLKExtractionZone` rather than be revived as one. Open and Chris's: whether the ride can be refused once it starts, and what happens if a machine opens the crate. `docs/PROPOSAL-THE-TROJAN-HORSE.md` |
| 95 | **Light is what the machines run on. Each family has a charge that fills from light received at its own position, and it keeps going for a while after the light stops** | PROPOSED | Chris's own words, 2026-11-29 | Chris: *"the robots are always on a path and doing something, the lightning turns them on, and they can see keep moving on a charge for a little bit after the lightning. Some more intense light burst charge them faster, seeing your light charges them, they'll all need a light power variable to charge depending on receipt of light."* **This is the first thing to change what the lantern IS.** Row 5 prices light by making it the sense that finds you; this keeps that and adds that the same light is their fuel, so an open lantern pays for the thing that comes to look. Row 5 is strengthened, not amended. **The input already exists**: `LLKLightField::DetectabilityAt(Sources, Point)` is called today with the keeper's position to ask how marked they are, and called with a machine's position it asks how fast that machine charges - one function, one falloff curve, two questions. Modelled in `LLKCharge` as a reservoir measured in **seconds of running time**, so *"a little bit after the lightning"* is the unit itself; hysteresis is structural (starts at a threshold, stops only when empty) rather than tuned, and *"more intense light charges faster"* falls out of the rate scaling with received light rather than needing a second rule. 46 tests. **Wired to nothing**, because it supersedes four authored things that are Chris's to retire: `wakeRequiresActiveLantern` (a boolean becomes a rate), `wakeRange` (a radius becomes a consequence of the curve), `scanRequiresActiveLantern`, and the WindowWalkers' *"remain still until a nearby active lantern catches them"* - under charge a mannequin is not waiting for you, it is flat. **It makes row 93 literally true**: standing still stops being a behaviour and becomes an absence of power, which frees the behaviour column to be the job. **And it gives the breaker a real price** - 104 mains lights coming on would charge every machine in the building at once, so the power puzzle of row 94 becomes a trade rather than a noise cost. **Occlusion is settled, same day.** Asked whether charge should be blocked by walls before anything was wired to it, Chris said *"Blocked yes"*, and `LLKLightField::DetectabilityAtVisible` is the occluded form - the same falloff with a line of sight asked **per source**, so one wall cannot switch off every lantern, and `Unknown` contributing nothing means an unbuilt map charges nothing rather than charging through every wall. Binary occlusion is only safe because the reservoir consumes it: stepping behind a pillar stops *feeding* a machine rather than switching it off, so the discontinuity never reaches the behaviour. 47 tests. **Still open and Chris's**: the per-family values (row 55), and the hearing half of the same gap - `LLKHearing::NoiseReaching` is a bare radius test, which is why the service bell of row 94's chain carries through the mezzanine deck slab. Light through walls is decided; sound through floors is not. **No lightning exists** anywhere in `Source/`; the storm is a pressure clock, not weather. `docs/PROPOSAL-LIGHT-IS-THEIR-POWER.md` |
| 96 | **Leaving Boswell's must be locked behind the building's own power, and the store must have destinations rather than more floor area** | PROPOSED | Chris's own words, 2026-11-30 | Chris, after walking the store: *"I can walk up to that gate and then just turn my flashlight on and leave the whole store, so what's the point?"* and *"Leaving the store should not be as easy as it is right now... There's going to have to be a lot more going on, I mean a lot, lot, lot more."* **The measurement is worse than the complaint.** The way out is the south grille, **221 studs - 62 metres - from the player start**, and it costs exactly one lit lantern (`ALLKOpeningGrille::CanRelease`); nothing else in those 62 metres asks the keeper a question. The second exit, `ANCHOR_LOADING_DOCK_EXIT`, is **34 studs from the spawn** and is an `ALLKExtractionZone` - a volume, which cannot refuse anybody. **This is row 94's power step made load-bearing**, and it is the fifth instance of the project's failure shape (e): `ULLKPowerSubsystem` has moved 104 mains lights since 2026-11-22 and `grep` finds **one** caller in `Source/`, the breaker that sets it. Nothing in the building reads it. Built: `LLKShutter` and `ALLKDockShutter`, a door that is shut, refuses without the mains, **says why it refused** (the refusal is the chapter's goal stated in the first thirty seconds), is 48 studs loud while its motor runs, and **never closes again** - because a door that re-locks when a machine kills the lights is a trap with no tell, against row 5. 48 tests. **It is placed nowhere, and the reason is a measurement**: the sales-floor boundary at y2700 is solid except for one opening at x -400..400, that opening is the only way in from the spawn, and the only mains switch is 576 cm behind it - so shutting it seals the keeper in receiving with the switch on the wrong side. **Chris's own next sentence is therefore structurally required, not flavour:** *"or get the emergency generator on. That would be the key."* A locked first door needs a power source on the keeper's side of it. **Corrects one instinct with a number**: he proposed making the store *"wide and big enough... that you can get lost in it"*, and it is already 4698 m2 on the lower floor plus about 2916 m2 of upper decks - roughly **7614 m2, 82,000 sq ft**. Area is not the problem; the store asks the keeper to stand in exactly two places and both are on the straight line to the exit. **Also his, and separate**: that the second-floor ceiling drops to one level with a tiny office third floor above it - the measurements say this is nearly free, because `BSW_UPPER_CEILING_*` already sits at z1050 and the roof underside is z1488, leaving **402 cm of clear office height** once a 30 cm slab goes on the ceiling that exists; what breaks "one level" today is only the uncapped atrium well, through which the chandelier hangs at z1107..1456, above the ceiling beside it. `docs/PROPOSAL-THE-STORE-IS-NOT-A-LOCK.md` |
| 97 | **The third floor already existed; what was missing was the way onto it** | PROPOSED | Chris, 2026-11-30, asked generator-or-third-floor | Chris answered **"Third floor"**. A tool was written to build an office storey on top of the z1050 ceiling and its pre-flight check refused to save: *"the roof over the suite is at 1120, not the 1487 this file is built against."* `Tools/repair_boswells_store_infrastructure.py` lines 91-95 had already built `BSW_REALITY_OFFICE_LEVEL` - a carpeted slab, x -4200..-1500, y 1850..2600, floor top z **1142**, **202 m2**, **345 cm clear** - plus a shaft to 1488 and an elevator door labelled OFFICE at z 1144, under a comment reading *"a real third, office-only level: it is not a third mall floor"*, written before Chris said it. **Nothing reached it**: no stair, four unguarded edges, `ALLKStoreElevator` carries exactly two stops (`LowerStop` 0, `UpperStop` 660) so the OFFICE door is geometry the C++ cannot reach, it was built `solid=False` so it has no collision, and the slab stops 1020 cm short of it on the far side of a solid shaft. **Sixth instance of failure shape (e)**, third this week. **This corrects row 96**, which called the third floor "nearly free" at 402 cm on a 30 cm slab over the z1050 ceiling: the arithmetic was right and the premise was wrong - the floor is at 1142 and was paid for in full, not nearly. Built instead: the atrium hole capped (measured at exactly x -450..450, y -900..900, 18 tiles - the only thing breaking *"all one level"*), the chandelier re-hung 412 cm lower over the void rather than shortened, **a 116 cm staff stair** because a probe found the widest clear column on the whole upper deck is 158 cm (stock racking on a 500 cm pitch with a display vignette in every aisle), a 310 cm landing over the service hall's roof because its ceiling is one 6600 cm actor that cannot be punched, four 27 m2 offices off a 300 cm corridor, the 1020 cm of floor the elevator door has never had, and 19 lights on the circuits that exist. **The elevator is NOT given a third stop** - unspecified behaviour, no basement, and AGENTS.md forbids extending a mechanic because a field for it exists. Nothing interactive: no key, no generator, no basement. Navigation rebuilt and proved from a running game. **Nobody has walked it.** `docs/FINDINGS-THE-THIRD-FLOOR-WAS-ALREADY-THERE.md` |

## Setting

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 17 | The hub is called **Lanternhold** | LOCKED | Chris, 2026-10-20 | Chose it over "Light Haven" |
| 18 | Do not name Johnstown, or any real fraternal order. Keep the texture, invent the names | LOCKED | Chris, 2026-10-20 | `docs/PREMISE.md`. Real places and real dead stay out of the game |
| 19 | No real trademarks in the mall. The anchors are Boswell's, Sayers, Penhurst, Bellevue | LOCKED | Gameplay session, 2026-10-21 | Commit `262dffa`. A department store name is the most protected thing in a mall |
| 20 | The machines run on light — fed in daylight, on reserve at night | PROPOSED | Claude + Chris, 2026-10-20 | `docs/PREMISE.md`. Answers "why only in the dark". Changes no mechanic |
| 21 | The Lightkeepers are an order, not a job | PROPOSED | Claude + Chris, 2026-10-20 | `docs/PREMISE.md`. Explains the credited ledger, the vault, and the title |
| 22 | Lanternhold is rural, out past the farms — not underground | PROPOSED | Chris, 2026-10-21 | Corrected twice. Coal seams there are small; danger scaling with distance to the city is legible without explanation |
| 45 | **The storm comes every night, and the night is the window.** The earth is ravaged by nightly storms that wake the machines; a crew gets in and out before the storm gets too bad | LOCKED | Chris, 2026-10-28 | "The storm comes every night, we need to get in and out of wherever before the storm gets too bad. The earth is ravaged by storms at night that wake up the machines, we have a limited window to get in and out." **This supplies the fiction Storm Charge never had.** The meter rose, never fell, and meant nothing; it is now how much of tonight's storm has arrived, and "only ever rises" (row 6) stops being a balance rule and becomes a fact about weather. It completes row 20 rather than contradicting it: `PREMISE.md` answered *why not daytime* - in daylight they are fed and all awake - and this answers *why not all night*, which nobody had asked. Dusk is the gap; the storm is the gap closing. `docs/THE-NIGHT.md` |
| 46 | **The end goal is to rebuild civilization by reclaiming what was known** - the downtown library, the museum, the history | LOCKED | Chris, 2026-10-28 | "End goal, rebuild civilization. Find the library downtown, recover information, museum, history. Reclaim the past." Raises the ladder's ceiling: `ZONES.md` ended with the old hall relit, and that is now a step rather than the summit. It also turns the order's founding fact into the game's purpose - the Lightkeepers have kept records since the first flood, and the city kept its records in a library, so **reclaiming the library is the Keeping Room at civic scale.** Completes the relic pairing: relics recover *who we were*, the library and museum recover *what we knew*. One guardrail, because `REWARDS.md` forbids a fifth currency - recovered knowledge is **capability, never currency**: it does not stack, is not spent, and has no counter. `docs/THE-NIGHT.md` |
| 47 | **The machines never stopped working. They do not hate or need people.** The storm wakes broken infrastructure, and **every place tries to finish the last job it was built to do** | LOCKED | Core: Claude, 2026-10-28, answering Chris's question. **Scope corrected and locked by Chris the same day** | Chris asked "what do the machines want humans for, why do they hate us?" The answer is that they want nothing and hate nothing: they are executing degraded maintenance, safety, stocking and loss-prevention instructions in a building that never received a shutdown order. **Chris corrected the rule's scope, and the correction is the better rule** - my version was *a person removing merchandise from a store at night*, which "only explains the mall." His generalises: a Lightkeeper is dangerous because they are **an unrecognized person inside an active system** - carrying equipment away, entering restricted areas, turning on power, or disrupting an emergency protocol. The machines are not malicious; *"their idea of 'correcting' you is just often lethal in a ruined world."* **The boundary, his:** no murder motive. They contain, remove, restrain, reroute, retrieve and lock down - and the flood, the storm, the dark, the collapsing infrastructure and the inability to extract are what make those actions dangerous. **Two writing rules.** "Shoplifter" is internal shorthand only, never a joke and never player-facing. And it stays a discovery, not a tooltip: the Lightkeepers may believe the machines hate them, while the player earns the more unsettling answer by watching the building work around them. Supersedes and deepens row 15. `docs/THE-NIGHT.md`, `docs/STEAM-PRODUCTION-PLAN.md` |
| 48 | **One raid is one night** - a single dusk-to-storm window, one deployment, one extraction-or-wipe outcome | LOCKED for the first build | Chris, 2026-10-28 | "I'd make each raid a separate night in the first build: one dusk-to-storm window, one deployment, one extraction-or-wipe outcome. That keeps the fiction, pacing, and multiplayer session structure clean." Answers the first question `THE-NIGHT.md` left open. It also settles **O1** by making run length one thing rather than two: the night's window *is* the run, so the target and the ceiling are a single number to tune, not a design question. The scope is his - *in the first build* - so a later game may let a crew go back out, which would start the second run with the meter already high |
| 49 | **Contained keepers.** People the machines processed rather than killed - *"held until an authority arrives that never will"* - recovered by a three-beat contract | LOCKED as a direction; **staged after the first slice** | Chris, 2026-10-28 | "I would call them contained keepers, not hostages. The machines are not bargaining or taking people for leverage." Row 47's natural consequence: once machines contain rather than kill, containment is what happens to people who lose, and the world should have people in it who lost. The containment is each building's own idea - a loss-prevention office behind shutters, an isolation room, emergency platform gates, a utility chamber shut by flood control. The contract is **find them, override the system holding them, then get them to extraction *or* restore a route so they can escape themselves** - and that *or* is load-bearing, because it is what stops the feature becoming the escort mission this project would otherwise build by accident. Payment is presence at the hall, a practical capability or route, and something they saw deeper in: **no new currency, no "save ten NPCs" checklist.** It also solves a problem row 43 could not: a rescued keeper is the first character in the game with the standing to speak a sentence, and it is earned by definition. Staging is his - prove loot and extraction are fun first, "then the first contained keeper becomes the moment the world stops feeling empty." `docs/CONTAINED-KEEPERS.md` |
| 50 | **Co-op is never gated behind progression.** Rescued keepers are the *fiction* for why a crew exists; they are never the unlock that permits one | SUPERSEDED | Chris, 2026-10-28 | "Immediately if a group wants to play together, there should be a way. U know?" Written as its own row because the opposite is a tidy progression design that someone would otherwise build: *keepers rescued → party slots unlocked*, which would mean three friends who bought the game together cannot play together until somebody grinds them out. Row 36 is 1-4 private co-op with no prerequisite, and the research puts a price on getting this wrong - a player who launches a co-op game and cannot play it with the people they bought it with has two hours to ask for a refund, which arrives long before any progression system gets to be clever. **Four friends who buy this tonight play together tonight, with nothing rescued and nothing restored.** The fiction explains the crew retroactively and never licenses it |
| 51 | **Mixed crews, cap four, humans first.** Friends join immediately as visiting Lightkeepers; rescued keepers fill **empty** seats only, at the host's option | SUPERSEDED | Chris, 2026-10-28 | "Make the crew itself part of progression - but never gate real friends behind progression." A crew is any of: you alone; you plus up to three friends; you plus one or two rescued keepers; you, a friend and a recruited keeper. **The slot arithmetic does the balancing by itself** - an NPC takes a seat and humans take priority, so a full human crew gains nothing from the roster and a solo keeper gains most. That makes it a solo and partial-crew system without being declared one, and it can never make a four-friend raid easier or harder, so there is no balance coupling to re-tune as the roster grows. **The constraint on what they do is the rule to keep:** help that creates choices, not help that removes danger - a navigator names *one* safer route, a maintenance keeper holds *one* damaged door or *briefly* runs a pump, a field keeper carries the heavy objective but needs protecting, and a radio keeper warns of a threat **but the transmission can draw attention.** That last one is the pattern every future keeper must pass: a warning that is itself a signal, which is the lantern rule moved from light to information. Claude's proposed corollary: **NPC keepers never carry a lantern** - it deletes the hardest AI problem in the project, keeps every lighting decision the player's per rows 5 and 44, and is fictionally obvious, since they just came out of a locked room. Staged at M5: friend co-op is immediate in the first slice, and the first rescued keeper is the first post-slice addition. `docs/CONTAINED-KEEPERS.md` |
| 52 | **NPC keepers never carry or operate a lantern.** Human players own every lantern in a mixed crew | SUPERSEDED | Chris, 2026-10-28 | "Light is the player's central decision. An AI lantern would either make the run easier for free or force us to teach an NPC the hardest behavior in the game." Promoted from a corollary of row 51 to a rule of its own because it is load-bearing in two places at once. **What a deployed field keeper can do:** stay close to the player's light; stop, hide, panic or call out when left in darkness; help carry or operate a specific objective; and be contained, downed or require rescue. **What they never do:** independently illuminate rooms, reveal loot, wake enemies, or touch Storm Charge. **What this protects mechanically:** lantern count equals *human* count, so the diminishing curve in `data/storm-charge.json` keeps the inputs it was tuned for (row 12), and the roster can never perturb the meter however large it grows - no re-tuning, and `tests/pacing.mjs` stays valid. **What it adds for free:** a keeper who panics in the dark is a *signal*, which is the radio keeper's pattern again - so abandoning your companion has the same shape of cost as every other piece of help in row 51. And a field keeper who can be re-contained makes the rescue contract recursive: it can happen inside a run, to someone you brought. Deepens row 5 rather than adding a system - going dark now costs you vision *and* frightens the person following you. `docs/CONTAINED-KEEPERS.md` |
| 53 | **Relics are visible but unreadable in darkness.** Light gates the *value*, never the object's existence | LOCKED | Chris, 2026-10-28 | "I'd make the department store's first relic deliberately visible-but-unreadable in darkness, so players learn this in their first few minutes instead of from a loading-screen tip." **This repairs the central mechanic rather than decorating it.** `data/loot.json` has said since the handoff that relics are *"Invisible without an active lantern"* - and an invisible reward **cannot tempt you**. A dark crew was not refusing a relic; it never knew one was there, which makes the signature decision a hidden-object pass instead of a choice. Visible-but-unreadable creates the *question* with no words at all: there is clearly something on that shelf, and the only way to learn what it is costs amber. That is `HOW-THE-PLAYER-LEARNS.md` channel one doing the work a tooltip was going to do. **The distinction that must not be lost in implementation: light gates legibility, not existence.** Row 5 is unchanged and so is the single lantern-only tier - `tests/balance.test.mjs:101` asserts exactly one and that it is Relics, and that stays true. See the reasoning on crates and route clues in `docs/REWARDS.md` |
| 54 | **The Warden is split from the generic thresholds and gets its own arrival rule**, dampened against crew light usage | LOCKED | Chris, 2026-10-28 | "The Warden is an unkillable, late-night escalation - not the normal consequence of using a lantern. If a reasonably lit crew meets it at 4-8 minutes, the game teaches the wrong lesson: light means *activate the unavoidable chase phase early*. **Players will correctly optimize toward darkness.**" Caught by `tests/pacing.mjs` after row 48 set the 10-12 minute band: every crew lighting up even a quarter of the night met the Warden in the first half of it, and a lit four-crew met it at 4:15. **His constraint on the fix is the clever part** - do not simply raise all thresholds, because that pushes dark crews past the end of the raid again, which is the failure O1 spent a week on. So the two early stages are untouched at 270/480 and keep the building active throughout, and the Warden moved out of the array into `storm-charge.json` `warden` with its own meter: `wardenMultiplier = 1 + lightSensitivity * (lanternMultiplier - 1)`. **`lightSensitivity` is 0.3, derived to hit his stated targets rather than chosen** - first pressure 3-4 min, serious pursuit 5-7, Warden 9-11 for a normally lit crew, 11-12 fully dark, four players somewhat earlier than solo but never minute four. Verified: every crew at 25% duty lands 9:21-10:27, dark is 11:39 at every crew size, worst case anywhere is 5:53. Row 7 is untouched - this changes **when** the Warden arrives, never what it is. The split also exposed a test that had been measuring the Warden under the name "serious pursuit", conflated in the suite exactly as it was in the data |
| 55 | **Three named duty profiles, each with its own contract.** `normal` 25%, `bright` 50%, `panic` 100% - and only `normal` is held to the Warden's 9-11 band | LOCKED | Chris, 2026-10-28 | His warning on row 54's table, and it was right: *"the table does not satisfy the target for every reasonable interpretation of 'normally lit'"* - at 50% duty a crew of two, three or four met the Warden at 8:32 / 8:04 / 7:44, which is not the late-night phase we had just defined. The risk he named is the real one: *"someone later will read 'normally lit crew' as 50%, see a seven-minute Warden, and correctly think the system drifted again."* **The fix is wording, held as data.** `storm-charge.json` `_dutyProfiles` names all three with the contract each must satisfy: **normal** (25%, *normal coordinated use*) is the baseline every minute target in the file is written against and must land in the band at every crew size; **bright** (50%, *deliberately bright, risky play*) may arrive earlier because light always costs, but must stay survivable and never arrive before `run.earlyExitSeconds`, so a bright crew still gets a complete early-exit raid before the closing act; **panic** (100%) is *an explicit escalation state, not regular play*, and owes only his minute-four floor. Underscore-prefixed, so they are analysis profiles for tuning and never import into the engine. Both suites now assert and print the **names** rather than bare decimals - 13 of the 119 assertions carry a profile label in their own text, so a failure says which playstyle broke |
| 56 | **The importer strips underscore keys explicitly, reports what it stripped, and treats one reaching runtime as a hard error** | LOCKED | Chris, 2026-10-28 | "The Unreal importer should explicitly strip or reject underscore-prefixed analysis fields, not merely happen to ignore them. `_dutyProfiles` belongs to tests and tuning reports; runtime should only receive actual gameplay values. That prevents an engine-side reader from accidentally treating profile metadata as configuration later." An M0 guardrail on **M0.5**, Codex's importer. `DATA-PIPELINE.md` rule 1 said *never import* - which is "happens to ignore," and that does not survive somebody later writing a generic `JsonObjectToUStruct` call. Three obligations now: strip every `_` key in a deliberate pass **before** struct conversion, or rule 2 fails the build on the project's own documentation; **log the strip count per file**, because a silent strip cannot be audited; and declare no `USTRUCT` field whose JSON name begins with `_`, so one reaching runtime is an error rather than data to coerce. `_dutyProfiles` is the exact hazard - it holds `duty` numbers that look like gameplay values and are not. Guarded from the data side by four assertions that fail if an analysis structure ever loses its underscore |
| 57 | **The Valley is Johnstown-shaped, not Johnstown.** Real public elevation data for the shape; fictional everything else; a tiny first exterior; the rest as unlocked districts, never one open world | LOCKED | Chris, 2026-10-28, answering `VALLEY-TERRAIN.md` open 1 | His four rules: *"Make it 'Johnstown-shaped,' not a literal reconstruction. Use real public elevation data for the valley, hills, river grades, and distant skyline. Keep the first playable exterior tiny: Lanternhold, the department-store approach, and a few visible-but-unreachable landmarks. Build the larger Valley later as unlocked districts, not one enormous open-world map."* **The reason it is one row and not a terrain note:** the fiction's progression is already topographic - Lanternhold high and far, the store on a hilltop, the solar farm the next hill over, the rail yard where the hills give out, the works on the valley floor, the city down where the water went. Height is safety and depth is danger, so row 38's rule that expansion must be *more danger* is delivered by the gradient itself with no words. Real elevation makes that legible; a literal reconstruction would only add liability and a scale problem. **USGS 3DEP is public domain and OpenStreetMap is not imported at all** - ODbL share-alike attaches to a derived database, and a road network baked into a game we sell is an argument nobody wants. Looking at OSM while authoring creates no derived database and is fine. **"Visible-but-unreachable" is row 53 at world scale**, and that is the third place this project uses the same teaching move: the relic you can see but cannot read, the zone you can see but cannot reach, the district you can see but have not opened. Each creates the want before it sells the means, which is `HOW-THE-PLAYER-LEARNS.md` channel one doing the work a tooltip would do badly. **Two things this row does NOT settle, and they are tracked rather than assumed:** the district unlock's interaction with row 50 (see `VALLEY-TERRAIN.md` open 1 - if unlock state is per-player, a friend cannot join a district they have not opened, which is row 50's banned failure in a different costume), and the compression factor, which still waits on M4. **Timing is unchanged:** the first slice is a sealed interior, so the store's *exterior approach* is not first-slice work - the backdrop is M6, the small Lanternhold exterior follows M4's gate, and a playable Landscape is M7+. `docs/VALLEY-TERRAIN.md` |
| 58 | **District unlock is per-host. Everything else stays personal.** The host's Lanternhold decides where the party can raid; a guest plays it without inheriting the unlock | LOCKED | Chris, 2026-10-28, closing `VALLEY-TERRAIN.md` open 1 | *"The host's Lanternhold decides which districts the party can raid. Friends can always join, even if they have not personally opened that district. Guests keep their own loot, relics, workshop progress, and personal restoration contributions - but they do not permanently inherit the host's district unlock just by visiting. They can experience the rail yard with a friend tonight, then later open it in their own Lanternhold."* **This is the answer that satisfies row 50 without hollowing out row 38.** Access is the host's, progress is yours - so nobody is ever told they cannot play with their friends, a veteran can take a newcomer somewhere dangerous, and the newcomer's own hub stays their own story rather than a copy of the host's. The danger curve survives because what transfers is the *night*, not the *standing*: you have seen the rail yard, and you still have to open it. **The implementation rule that follows:** unlock state is host-scoped session data, never granted to a joining client, and a guest's save records what they earned and not where they were allowed to go. **What this row does NOT settle - see O8:** whether an extracted restoration crate credits every surviving member's ledger or only the player who carried it. `data/loot.json` has `restorationCratesArePocketable: false`, so a crate is one physical object in one person's hands, and nothing in the repo has ever decided who it pays. `docs/VALLEY-TERRAIN.md` |
| 59 | **An extracted restoration crate credits every keeper who extracts.** A wipe pays nobody; a downed keeper is paid only if they reach extraction; visiting never unlocks the district | LOCKED | Chris, 2026-10-28, closing **O8** | *"A restoration crate is a crew job: one person carries it, everyone protects the carrier, routes the team, manages light, and survives the extract. Paying only the carrier would create awful 'my crate' behavior in a game built around helping each other."* And on the cost: *"Yes, co-op restores hubs faster. That is good: friends are taking more shared risk and making the game social. We can tune crate frequency or landmark thresholds later if four-player progress proves too fast; we should not build competition into the basic carry loop."* **The data already enforces this rule, and nobody designed that on purpose.** `lantern.json` has `downedWalkSpeed: 0` and `dropsCarriedCrate: false`, so a downed carrier **cannot move and keeps the crate** - the crate is pinned to their body. You physically cannot bank a crate while its carrier is on the floor. So *"everyone protects the carrier"* is not merely what the payout rule encourages; it is what the knockdown rules already require, and row 59 and that flag now hold each other up. **If `dropsCarriedCrate` is ever set to true, that enforcement disappears** - a crew could abandon the carrier and still extract the crate - so the flag is now load-bearing for a progression rule as well as for the `state.haul.carried` bug its own note warns about. **`bleedOutSeconds: 0` makes clause 3 bite without being fatal:** a downed keeper waits indefinitely and cannot self-rescue, so reviving is now a restoration decision and not only a survival one - leaving someone down costs them the whole night's credit while never killing them. **The consequence lands on the abandoned player and the choice was the crew's**, which is the same asymmetry `THE-STORE.md` flags for lanterns; it is acceptable here because row 36 is private 1-4 co-op, where *"we left Dave"* is obvious to everyone and self-correcting. **Two things deliberately not solved.** A crate that never extracts pays nobody, because the rule credits extractors *for an extracted crate* - there is nothing to pay. And a passenger who hides near the exit all night is paid like the carrier: that is the freeloader case, and fixing it would require per-contribution accounting, which is the competition this row exists to forbid. Revisit only if co-op ever becomes public matchmaking, which row 36 does not have. **The tuning lever is data-only, so "tune later" costs nothing:** seven numbers - `ledger.json` rooms (1/3/6/10) and `town.json` landmarks (10/25/50), 105 crates to restore everything - and no code change |
| 60 | **The Ficus is the planter's own tending rig, overgrown by its own success - and it holds rather than hurts.** *"It just wants to hug you and hold on. A plant needs light to live"* | LOCKED | Chris, 2026-10-28 | Closes the one hole in row 47. Every other enemy on that list is a machine doing its job; `THE-NIGHT.md` said *"the Ficus was landscaping, and it has grown"*, where the subject quietly changed from a machine to a plant and the rule stopped applying. **Indoor landscaping is a job, so something does it** - the planter's irrigation, grow-lights and the mechanism that turns planters toward light. The ficus is what that rig has been feeding, unpruned, for years: Chris's *"a robot that got overgrown"*, except it did not overgrow by accident but by succeeding. Six consequences fall out rather than being invented. It explains `wakeRequiresActiveLantern` - a grow-light controller tracks light, and the lantern is the only sun left. It is the purest case of **converge on the brightest position, never the nearest player**: it is not hunting anyone, it is moving a plant toward the sun, and the keeper is holding the sun. It keeps row 47's no-murder boundary exactly - it is repositioning a heavy planter into the brightest spot, which the keeper is standing in. It explains `moveSpeed: 6`, the slowest in the roster, as planter-moving machinery rather than a pursuit robot. It improves `QUESTS.md`'s *"a houseplant until it isn't"* rather than straining it. And the hold is not a new mechanic: `COMBAT.md` already says **an enemy's primary output is a state, not a health bar** - *tagged, restrained, isolated* - and that *a keeper breaks a hold*. **The menace, and why the joke is the horror:** being held is not the damage. The Ficus pins a keeper in the brightest spot in the room with a lit lantern they cannot put down, and then the building arrives. It is a beacon trap wearing a hug. `docs/THE-NIGHT.md`, `docs/COMBAT.md`, `assets/audio/make_cues.py` |
| 61 | **`data/` stays in Roblox studs; Unreal converts only at the boundary, and `LLKUnits.h` is the single conversion authority** for movement, enemy ranges, interaction distances and light radii | LOCKED | Chris, 2026-10-28, closing O9 | *"That preserves the portable balance layer and its tests... No raw x28 anywhere else, and no reauthoring JSON in centimetres."* Raised by M1.1, which could not write a line of movement without it: every spatial number in `data/` is studs, `walkSpeed: 16` is literally Roblox's default humanoid walk speed, and read straight into `MaxWalkSpeed` it is 16 cm/s - a tenth of walking pace, which reads as a broken character controller rather than wrong units. The conversion is one constant, `StudsToCm = 28`; the migration would have been every number in eight files plus the 98 balance assertions that read them. **The second half of the rule is the half that drifts**, so it is enforced rather than stated: `tests/units.test.mjs` fails on any raw conversion outside `LLKUnits.h`, and fails again if the JSON is ever re-authored in centimetres. Both halves were confirmed by breaking them. The cost, accepted: `data/` is permanently in units nobody on the Unreal side thinks in, and M2's six enemies are where that bill arrives - `aggroRadiusDark`, `sightRange`, `wakeRange`, `scanRange` are all studs. `Source/LLK/Public/LLKUnits.h`, `tests/units.test.mjs` |
| 62 | **Relic identity is sticky; taking a relic needs live light every time.** Read it once and you keep the knowledge; lift it and you must be lit | PROPOSED | **Claude, 2026-10-29** - affirmed twice, not yet ratified by Chris in his own words | Row 53 settled that a relic is visible but unreadable in darkness. It did not settle what happens when the lantern goes off *after* a relic has been read, and that gap is the difference between a lived risk and a scanner pulse. **Three behaviours, as Codex summarised them:** dark means you see the object but it is unidentified and cannot be taken; lantern on means readable and interactable; lantern off after identifying means you retain the knowledge while the pickup affordance closes and tells you it needs light. **Why identity is sticky:** it is knowledge the player paid amber for, and charging them again for the same relic would make the lesson a tax instead of a trade. **Why taking is not:** without a live-light gate a crew lights the floor once, goes dark, and loots the whole store at no cost - row 5's trade defeated by a single scouting sweep. With it, light is what the taking costs, every time. **Attribution, deliberately exact.** This was my proposal, not Chris's decision. It was affirmed in the third-criterion correction - *"the code gates the prompt/pickup under live light"* - and again when `62c163a` was described as locked, so it has been endorsed twice; but a design call of mine echoed back by another agent is not the same as the human choosing it, and recording it as LOCKED would launder a guess into canon. **Reversing it is one flag:** `bRequiresLightToTake` on `ULLKRelicComponent`, false. `LLK.Loot.RelicLegibility` asserts the behaviour either way, so the reversal is a visible change rather than a silent one. **And the second channel this produced is the part worth keeping regardless:** `ELLKRelicInteractBlock` distinguishes `Unidentified` from `NeedsLight`, so a prompt can say *needs light* to a player reaching for a relic they already read - row 5 stated by the interface in the exact moment the rule applies to them, which is what row 43 has instead of a tooltip. That satisfies row 16 without an audio cue, per Chris's own correction: the two channels are the world object and the interaction state |
| 63 | **Traversal is improvisation, not parkour: a low vault and a ledge mantle, plus authored climb points - and it comes AFTER the greybox** | LOCKED | Chris, 2026-10-29 | His words, and the ordering is the decision as much as the feature: *"vaulting, mantling, ladders, climbing, squeezing through broken storefronts, getting onto counters or service ledges - those belong in this game. But they need to be built against real store geometry, not the temporary pillar arena."* **The order:** (1) greybox the first department-store floor, (2) a server-authoritative low vault and ledge mantle, (3) **authored** climb points - ladders, escalator rails, maintenance hatches - *"not free climbing everywhere"*, (4) first-person hand and lantern animation plus sound, so movement has weight. **The constraint is the interesting part:** *"'Real' should mean you can improvise escape routes, but not turn into a parkour superhero. A lantern, loot burden, darkness, and a Sweeper behind you should make choosing to vault a counter feel desperate and physical."* So traversal is tuned for the moment it is used in, not for expressiveness - which is the opposite of how most movement systems are built, and it is why free climbing is ruled out rather than deferred: anywhere-climbing turns a desperate choice into a route optimisation. **Why the ordering binds us:** vault heights, mantle ledges and climb-point placement are all measurements of real geometry. Built against the runtime test harness they would encode that harness, and the numbers would be wrong the day M1.5 lands - so this waits on Chris's greybox and nothing about it should be started early. The one thing that can be prepared is a counter and ledge at honest heights in the greybox, so the vault has something to be tuned against |
| 64 | **The escalation contract, in four lines.** Storm Charge permanently increases what the building is AUTHORIZED to do; a director creates peaks and relief within that authority; escalation is caused by choices the crew can identify, never by failing; every emergency state must leave a costly escape decision | LOCKED | Chris, 2026-10-29, after `reports/Retention and escalating dread.md` | His own four lines, settling the one real collision the research found. **The collision:** row 6 makes the meter rise monotonically, and every documented pacing system in the canon does the opposite - Left 4 Dead's Director, Alien Isolation's menace gauge and RE4 all REMOVE threat when player pressure peaks. Valve states it outright: *"Amplitude (difficulty) is not changed, frequency (pacing) is"*, with a mandated 30-45 second Relax phase and a Peak Fade guard so a trough never begins mid-engagement. **His resolution keeps row 6 intact by splitting authority from expenditure:** the meter never falls and governs which procedures exist, how many machines are awake, which routes are sealed; a director decides when that authority is spent. The night only worsens and the pressure still breathes. **Line three is the non-negotiable one and it is already guarded.** Per Creative Assembly, no behaviour unlock in Alien Isolation is keyed to a player death, because escalation triggered by failure is punishment the player cannot diagnose. So Storm Charge may rise from light, theft, depth, alarms, elapsed time, the extraction call and the anchor revive - all chosen - and never from a knockdown or containment. `tests/escalation.test.mjs` fails if the knockdown path so much as references the storm subsystem, and `LLK.Storm.KnockdownDoesNotEscalate` asserts the behaviour; both landed in `c6807d7` before M2.6 could violate either. A property nobody designed falls out of it: containment SLOWS the night, because a downed keeper's lantern is forced off and the lit count drops. **Line four fixes the one rung the evidence rejected.** Lockdown as "exits become a hard holdout" is sustained maximum threat, which Valve names a failure mode and which GTFO demonstrated - its forced alarms were *resented rather than feared*, because the pressure arrived with no lever attached. An escalating meter is only dread while the player holds a lever, so every emergency state keeps a decision in it. **The fiction that implements all four is the four night states:** Routine (observe, block, notice light) -> Containment (tag, restrain, push, isolate, lock routes) -> Emergency (hurt, pin, separate, trigger hazards) -> Lockdown (security response, exits contested). The building escalates its PROCEDURE; the machines never acquire malice, so row 47 is untouched. This is a near-exact match for Alien's staged behaviour-tree unlocks, which is the only documented anti-habituation technique in the record, and *"the machine's task list changed"* is far cheaper to build than *"the machine got stronger"*. **Four corrections Chris made to the report, recorded because they are about evidence quality and they constrain how it may be cited.** (1) *"No precedent anywhere"* for containment-as-failure is too absolute - the defensible claim is that the research found **no close shipped precedent**, which means test it carefully rather than assume it brilliant or doomed. That was my phrasing before it was the report's, and it was wrong. (2) Steam retention percentages are descriptive, not causal: they do not say why anyone stayed. (3) Do not design for 100-hour retention yet - first prove the opening 10-12 minutes make somebody want another run. (4) Friend groups drift, and the answer is cheap - frictionless invites and rejoin, real solo and partial-party play, short sessions - not an endless-content plan. **And four things explicitly deferred out of M2:** the preset editor, weekly modifiers, the difficulty ladder and visible long-term world change. All are good later ideas; building any of them now would distract from proving whether light, risk, containment and extraction are fun at all. Row 63's traversal work sits behind the same gate |

## Money

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 23 | Sell belonging, identity and decoration. Never power, revives, capacity, loot odds, or keeping a haul after a wipe | LOCKED | Chris, handoff; re-read 2026-10-27 | Handoff. `reports/` notes this forfeits real revenue — Robux self-revives are an established Roblox pattern — and judges the forfeiture defensible. **Row 1 makes most of this moot in the best way:** a PC game charges once at the door, so there is no shop to keep power out of. The list stands as a design guardrail - nothing may be sold *inside* the game either - but the revenue it was forfeiting is revenue a price tag gives back. What a paid game costs is **O7** |
| 24 | Everything we ship, we own. A `rbxassetid` is a pointer, not an asset | LOCKED | Chris, 2026-10-20 | "we make our own assets and sounds then to carry." `docs/ASSETS.md` |
| 79 | **The playtest is instrumented before it happens. Measure what the player did, not only what they report feeling - and no rule may ever read the measurement** | LOCKED | Claude, 2026-10-30; scope amended from Chris's 2026-11-14 pivot | **Built because the roadmap already said why.** M4 is the gate - *"Row 3's question answered with data, not opinion: do testers kill their lanterns, bank, and argue for one more room? Four real testers, instrumented"* - and `docs/LANES.md` makes this Claude's with the risk named: *"Row 3's question answered with opinions instead of data. The Roblox A1 slice was written for this and never built."* The roadmap is also specific about why asking is not enough: Grizzard et al. found arousal habituates **before players notice it has**, so a crew reports a run as tense well after it has stopped being so. *"Measure what they did."* **Three numbers for the gate's three questions.** `LitFraction` for whether they kill their lanterns; `RelicsTaken` against `RelicsSecured` for whether they bank; and `CancelCount` with `ExtractionCalledSeconds` for the one that cannot be measured directly - a crew that called at 4:00, cancelled, and called again at 9:30 had the argument. **`ClimaxFraction` is Chris's dock question as arithmetic:** *"whether extraction is a tense decision or twenty seconds of waiting."* A run that is 95% looting had a hold nobody thought about. **Row 75's pause became two numbers** - how often the dock emptied and for how long - which is the one thing no self-report produces accurately, and it is polled rather than listened to because a stall is a condition and nothing broadcasts it. **The load-bearing constraint is that the instrument can never be an input.** A rule that reads how lit a run has been is a difficulty system nobody designed, which is precisely the secret rubber-banding Chris's fifth replayability pillar forbids. So `tests/telemetry.test.mjs` walks the whole module and fails if any gameplay file so much as includes the header - planted in `LLKCharacter.cpp` and it fired - and separately forbids the subsystem from calling any of ten named mutators: it binds delegates and reads getters, and that is all. **It also records nothing about who was playing.** No name, no id, no machine; wall-clock appears in the filename only, since every event is relative to the run's own start. One JSON per run under `Saved/LLKTelemetry/`, which no lane owns and nothing commits, so an instrument cannot dirty a working tree. `LLK.Telemetry.Show` prints it mid-run. `Source/LLK/Public/Run/LLKRunMetrics.h` **2026-11-14:** the crew, banking, dock and cancel metrics above describe the prior raid gate. The rule that observation must be instrumented and never drive gameplay survives. The solo chapter needs new measures of route choice, lantern use, threat response, puzzle completion and whether the player continues; those are not implemented by the old telemetry.  |
| 78 | **A Sweeper announces itself, holds still while it does, and searches where you were rather than where you are. Its decision layer exists before its body** | LOCKED | Chris, 2026-10-30; Claude built it | He chose the Sweeper over the siren for a reason worth keeping: *"The siren is necessary polish, but the Sweeper answers the real question: whether extraction is a tense decision or twenty seconds of waiting."* **Nothing in this game walked until today.** `LLKPerception` has answered who is noticed since M2.4 and had never moved an enemy a centimetre - no pawn, no controller, no patrol. The decision layer is built first because it needs no navmesh, and the navmesh needs Chris's floor. **Row 16 is enforced structurally.** A Sweeper that notices a keeper enters `Telegraph` for the authored `audioTelegraphSeconds` (1.0) and **holds still** until it finishes - it cannot move toward the keeper and cannot touch them while announcing. `tests/enemies.test.mjs` counts the paths into `Pursue` and fails if a third appears, which is how a future edit that skips the announcement gets caught; planted, and three checks named it. **Holding still is Claude's call and is flagged as arguable:** closing slowly would be more menacing and would make the warning worth less, while standing still makes the second a real head start, which is what a warning is for. **Losing you is not forgetting you**, which is what keeps light a gamble rather than a switch: the Sweeper searches the last position it had for `losesTargetAfterSeconds` (declared fallback 3s, since Sweepers author none), never the keeper's current position, and clears that memory when it gives up so it cannot walk to a stale ghost later. Re-acquiring does not re-telegraph, or every corner would buy a free second. **`sweeperContact` was the second authored-and-unread block of the day** (after burden, row 77): three hits at a 1.5s cooldown with a 6s decay, which is what *"weak alone"* means in numbers - four and a half seconds of being touched, and breaking away drains it. **The test caught a real bug in the first decay model**, which is the part worth recording: draining one float continuously drained through the cooldown too, so three hits never stacked and a Sweeper needed NINE touches. It reported *"it takes exactly the authored three ... but it was 9"*. Replaced with an age per hit, which is what `hitDecaySeconds` actually says. **The body followed the same day, stopped at a map-agnostic seam on his instruction:** *"Use the authored Sweeper speed and state machine. Do not invent patrol points, route shapes, collision tuning, or spawn spacing. The dock map should author those."* `ALLKSweeper` is a `ACharacter` that measures, moves and concludes nothing: it reads the roster for the family, `lantern.json`'s `sweeperContact` for the hits, and the light field for how lit the keeper is - brightness at their position, not whether their own lantern is on, so a keeper lit by a teammate is seen from 38 studs. It converts exactly one number (speed, through `LLKUnits`) and authors none of the four he named: the capsule is `ACharacter`'s default, and the route is whatever actors the map tags `LLK.Patrol`, in the order the map makes them. With no tags it holds still and says so once by name; with no navmesh it notices, telegraphs and never arrives, which is the one case that looks like a bug and is not. **No `AIController`, and that is a lane decision rather than a technical one:** `AAIController` lives in `AIModule`, which would be a `LLK.Build.cs` change and therefore Codex's, so the pawn queries a nav path itself with the `NavigationSystem` dependency the map checks already use. Crowd avoidance later is a one-line handoff and the brain does not change. `tests/enemies.test.mjs` guards all four refusals plus the one that would kill row 16 quietly - **the pawn may not set a state itself**, because a pawn that could write `Pursue` could skip the telegraph without touching the tested rule. Planted; it fired. The telegraph sound is still Chris's: `assets/audio/sweeper-telegraph-v1.wav` exists, a `USoundBase` is `Content/` (row 41), and `OnTelegraph` is the seam waiting for it. `Source/LLK/Public/Enemies/LLKSweeperBrain.h`, `Source/LLK/Public/Enemies/LLKSweeper.h` |
| 77 | **A haul has weight, and it was authored for months without being read. Only relics count, the cost caps at three, and light still never costs speed** | LOCKED | Chris's values (row 55); Claude built it 2026-10-30 | `loot.json` has carried `burden.speedPenaltyPerPoint` and `maxSpeedPenalty` since the Roblox project and `FLLKBurdenRules` has had both fields since M0.5, and **nothing in the engine ever read either** - carrying four relics cost exactly nothing. That is the half of row 8 that makes extraction a decision instead of a formality: *"we have enough - call the loud extraction now, defend it, or risk one more store?"* is not a question if the haul is weightless. **His note in the data is narrower than the key names and it is the design:** *"ordinary loot must not make a raid feel sluggish. Only relics impose a small movement penalty; supplies, components, and restoration crates do not."* So the points are relics - the interactor's count already is exactly that - and one relic is one point until something authors a per-relic weight, which would belong in the relic's data rather than here. **0.04 to a cap of 0.12 means the cap is the interesting number:** one relic 4% slower, three 12%, and the fourth free. A crew can always choose to be greedy without becoming unable to run, which is what makes burden a nudge rather than a leash - and the readout says so (`carrying 3 - 12% slower - the next one is free`) because row 5's rule is that the cause is shown beside the consequence. A keeper who is quietly 8% slower blames the controls. **Applied in the one function that assigns a speed**, to walking, sprinting and crouching alike: a sprint that outran its haul would make burden a rounding error, and that regression was planted and named. **Light still never costs speed**, which needed a guard rather than a promise: `CarriedCount` and the lantern now live on the same actor and `ApplyMovementSpeed` is exactly where somebody would add encumbrance. Chris, 2026-10-29: *"Do not add a lantern speed penalty yet."* Rows 72 and 73 price light in visibility and machine attention; a third cost is the one a player would feel without being able to name. `tests/burden.test.mjs` fails if the rule or the speed path ever reads a lantern, and a planted penalty tripped two checks. **One thing the count gained:** a `ReplicatedUsing` notify, because a speed derived from it has to know when it moved - and it is announced on the server too, since a listen server's own keeper never receives its own replication and that keeper is whoever is hosting. `Source/LLK/Public/Loot/LLKBurden.h` |
| 76 | **Extraction speaks in two places and nowhere else: an in-world prompt at the zone, and centre screen only while the climax runs. Calling is a hold on [E]** | LOCKED | Chris, 2026-10-30 | *"It must not become another top-left debug paragraph. Make it contextual... Put the actionable prompt in-world at the zone; reserve centre-screen messaging for the active climax."* He wrote the five lines himself: `Hold [E] - call Lanternhold` at a zone, `RECOVERY INCOMING - 0:08` during the siren, `HOLD THE DOCK - 0:20` during the hold, `RECOVERY HOLDING - return to the dock` when the dock is empty, and `SECURED`. **Placement is a rule, so it is tested like one.** The two slots never both speak: once the climax is running the offer is gone, because a second call is refused as `AlreadyUnderway` and a prompt still offering it would advertise a key that does nothing. An idle run fills neither slot, which is nine minutes of a ten-minute run and the whole of what he asked for. **The empty-dock line carries no countdown, deliberately.** The hold is paused, so a number counting down would be false and a frozen one reads as a broken HUD; the sentence is the instruction instead. And it says HOLDING rather than failing, because row 75 has the rig holding position while the route is unsafe. **The words live in `LLKExtractionReadout`, not in the HUD**, because the readout is a debug HUD today and Chris's real widget later - if the wording and the show-when rules lived in `DrawHUD`, the real widget would start by reimplementing them from a screenshot. `tests/extraction.test.mjs` fails if the HUD ever spells one of the lines itself. **`Hold [E]` had to become true, which was the one piece of scope beyond a readout.** A prompt offering a key that does nothing is worse than no prompt, so the interactor gained a third focus - a casualty, then a relic, then the bay you are standing in - and a server-held confirmation hold, which drops if the keeper leaves the zone or goes down. The hold is a safeguard against a misclick rather than a cost (the cost is the siren, the convergence and the dock), which is why `CallHoldSeconds` is a component property and not authored data; if it ever becomes part of the decision it belongs beside the exit in `loot.json`. **One state was deliberately not invented:** a gated exit - the lift without its breaker - has no line in his five, so the prompt shows and the server refuses by name in the log. A client cannot see the requirement anyway, and writing copy he did not ask for would be putting words in the game's mouth. `Source/LLK/Public/UI/LLKExtractionReadout.h` |
| 75 | **Extraction is a state machine with one price: noise, light and a route. The hold pauses when the route empties and never rewinds** | LOCKED | Chris, 2026-10-30; Claude built it | His instruction: *"Build the rule layer now - call, 8-second siren, selected extraction point, hold timer, cancellation, patrol convergence, success/wipe resolution - but leave the recovery rig and dock geometry for the greybox."* So M3's climax exists as rules before it exists as a place, which is the same order the lantern feel and the map contract were built in. **The shape is the project's usual two halves.** `LLKExtraction` is a pure state machine - `Idle`, `Announcing`, `Holding`, `Secured`, `Failed` - that takes a state, a step and some authored numbers and touches no world; `ULLKExtractionSubsystem` loads the data, counts who is standing on the boarding route, and broadcasts what the pure half concluded. All nine rule groups are asserted in `LLK.Run.Extraction` with no level, which is the only reason they could be asserted at all today. **Row 73 is structural here rather than promised.** The rule layer cannot name the clock - no include, no subsystem, no charge - and `FLLKExtractionAnnounce` deliberately carries two of `extractionCall`'s three fields, so the retired spike has nowhere to be passed even while the key still sits in the JSON waiting for Codex. `tests/extraction.test.mjs` guards that by inspection, the way `escalation.test.mjs` does, because a pure function given no clock would pass a behavioural test on a version that took one. **Row 74 is where the danger comes from.** The call spends its convergence as light: the subsystem adds a distress pulse at the dock for the siren plus the whole hold, so the Warden's brightest-position rule and `LLKPerception`'s 38-studs-when-lit both point at the bay without either of them learning that extraction exists. One number in that is NOT authored and it is Chris's: nothing in `data/` says how bright a recovery rig is, so the caller's own lantern stands in for it, exactly as the anchor revive's pulse does. **The pause is Chris's, locked the same day, and his reasoning closed a hole in what Claude had built.** *"A recovery crew doesn't abandon a dock cycle because you duck behind a shelf; they hold position while the route is unsafe. But the siren, rig lights, and converged patrols persist, so stepping away buys survival time, not a free reset or a safer retry."* The rule in his words: at least one keeper in the extraction zone to advance, an empty zone pauses, a wipe cancels it. **The second sentence is the one that cost code.** The rig's light was lit once at the call for siren-plus-hold seconds, which is a duration a PAUSED hold outlives - so the dock would have gone dark while the extraction was still underway and hiding would have become the safe play, exactly inverting the rule the pause exists for. Fixed by giving `FLLKDistressPulse` an owning `Source` and adding `AddOrRefreshDistressPulse`: the rig re-arms one named pulse every tick while it is underway, stalled or not, and the light runs out one refresh after the operation ends rather than blinking off at the instant of a cancel. `LLK.Storm.DistressPulse` is new and covers a mechanism that had no test at all since row 72 - above all that re-arming REPLACES rather than stacks, since a pulse per frame is sixty lights a second that the Warden's brightest-position search walks. `tests/extraction.test.mjs` guards the duration rule by inspection, because no pure function can hold a rule about how long a light lasts; the lapsing version was planted and both checks named it. **Two refusals worth knowing.** `loot.json`'s sentence *"never zero - an exit that costs nothing is not a decision"* is now a refusal code rather than a comment, and a downed keeper does not hold the route: row 74 is explicit that no driver comes inside to collect anybody. **What is deliberately absent:** no banking. The secured haul is counted and broadcast with its payout and nothing stores it, because there is no vault in the build and inventing one here would be a second owner of the haul. **The zone followed the same day, and Chris scoped it tightly:** *"It should own only the trigger volume and which keepers are currently inside, feeding the state machine's pause/advance rule. No dock mesh, no authored map placement, no recovery-rig visuals yet."* So `ALLKExtractionZone` is a box, an exit id and two overlap handlers; `FLLKZoneOccupancy` holds who is in it with no engine in it at all, which is why `LLK.Run.ExtractionZone` can assert the three ways a hold could advance with an empty bay - a double begin-overlap, a destroyed keeper and a downed one - with no level. The overlap wiring itself needs PIE and is not claimed as tested. **This retired the radius the subsystem had measured for a day.** A sphere cannot describe a bay mouth, and a rule layer doing its own geometry ends up with two of them that disagree; the subsystem now asks the zone, exactly as perception asks an `ILLKVisibilitySource`. The zone reports two numbers on purpose - inside is geometry, standing is the rule - and `tests/extraction.test.mjs` fails if the hold ever reads the wrong one, which was planted and named. Both of `loot.json`'s exits now use one tested mechanic and the greybox supplies their real extents. `Source/LLK/Public/Run/LLKExtraction.h`, `Source/LLK/Public/Run/LLKExtractionZone.h`, `docs/LANTERNHOLD.md` |
| 74 | **Lanternhold's recovery crew extracts you, in a lit recovery rig. They are never an escort NPC** | LOCKED | Chris, 2026-10-30 | He asked the question - *"Side question: Who is extracting us?"* - and the honest answer was that nobody did. `data/loot.json` authored two extraction points, `storm-charge.json` authored the siren and `convergeAllPatrols`, `docs/GAME-THESIS.md` insisted extraction was *"called, announced, converged upon, and held"*, and no document in the repo named an agent who arrives. **His lock:** *"The people monitoring the Lamp Wall see your crew still out. When you call, they commit a truck and themselves to the dock - not a magical extraction button."* **And his guardrail, which is the load-bearing half:** the rig stays on the exterior/service-road side, the driver never enters the playable interior or becomes a health bar, and the player's job is to open and hold the access route while the shutters, bay lamps, siren and the rig's work lights announce activity. Machines converge on that light-and-motion event - *"not because weather changed, but because the building now sees a full recovery operation underway"* - which keeps row 73 intact: the call is enormous locally and still cannot move the clock. **It also explains a number that had been unexplained since it was authored.** `LoadingDock.arrivalSeconds` 20 was a bare defence timer; it is now the time the rig needs to load and seal, so *"you are not defending a helpless driver; you are keeping the only safe boarding route clear"*. The `FreightLift` stays self-operated mall infrastructure rather than a second vehicle - it reaches the recovery side of the building and the same crew meets you there, which is what its 30-second wait and 1.6x payout buy. **The design rule underneath:** *"Your lever is when and where you call, not whether an NPC arbitrarily survives."* Row 64 line three applied to the climax - an escort death is failure the player could not have diagnosed or prevented, and a collapsing route is failure they chose into. No number moves and no system is added: this is fiction that makes existing numbers true. `docs/LANTERNHOLD.md`, `docs/THE-STORE.md` |
| 73 | **The clock means weather alone. Nothing a player does moves it. The Warden stays at 700 and its arrival band moves to 660-720s. And the types are named Zone Pressure, so "Storm" stops pretending to be the universal mechanic** | LOCKED | Chris, 2026-10-29 | Three locks, closing out rows 70 and 72. **One: the extraction call loses its spike.** *"Clock means weather alone. Remove extractionCall.stormChargeSpike too. Calling extraction already has the right price: siren, visible activity, and patrol convergence. A radio call cannot accelerate the weather."* That was the last priced cause, so the whole spike machinery is gone - `AddSpike`, `ApplySpike`, `GetSpikeAmount`, `AddSpikeAmountForTest` and the `ELLKStormSpike` allowlist. **The allowlist is not empty, it is absent, which is stronger.** Its own doc comment had argued that the right shape for row 64 line three was to make failure-triggered escalation inexpressible rather than merely detectable; the strongest form of that turned out to be having no expression at all. `Advance` is now the only function in the project that writes the meter and it takes nothing but a delta, so row 6 no longer needs defending against a negative spike and `tests/escalation.test.mjs` guards an absence instead of a list - it counts the expressions that add to the meter and fails if there is ever more than one. Verified by planting a second one. **Two: the Warden stays at 700 and the band moves.** *"At the flat rate, it arrives at 11:40 - late in the 10-12 minute run, but still before the 780-second ceiling and with enough time for a last extraction call. The old 540-660 band belonged to the retired lantern multiplier."* Which is the right read: the band described a NORMALLY LIT crew, and row 72 abolished the idea of a lit crew having a different night from anyone else. `tests/balance.test.mjs` had been left failing on exactly that line between rows 72 and 73 rather than quietly retuned, and it is green now. **Three: the types are Zone Pressure.** `ULLKZonePressureSubsystem`, `ULLKZonePressureData`, `FLLKZonePressureSnapshot` - further than the `Pressure` Claude proposed, and better for his reason: *"'Storm' remains the mall's authored pressure source and stage fiction; it stops pretending to be the universal mechanic. Solar Output can later use the same clock without a semantic lie."* So the word Storm does not disappear; it moves out of the type system and into the mall's data, where it is true. **The rename is still Codex's**, because `ULLKStormChargeData` is a reflected type read by `LLKEditor`'s importer, and the two dead JSON keys go out with it - `Tools/import_data.py` validates each block with an exact key-set match, so removing a key without the importer moving in the same commit fails the data contract. `docs/HANDOFF-CODEX-ZONE-CLOCK.md` |
| 72 | **One pressure clock per run, never two. It is zone-authored. Light never changes its rate; light creates only local consequences. The Anchor Revive is re-priced as a local distress pulse** | LOCKED | Chris, 2026-10-29 | His lock, in his order, and he chose to do it before the greybox for the right reason: *"It is a small decision with a large blast radius; the greybox should teach the correct rule, not a rule we know we are retiring."* **What landed in code the same day.** The rate is flat: `GetCurrentRate` returns `BaselineRatePerSecond` and nothing else, and `LanternMultiplier`, `WardenMultiplierFrom`, `GetCurrentMultiplier` and `GetCurrentWardenMultiplier` are deleted rather than left returning 1 - a multiplier that exists and always answers one is a multiplier somebody re-couples. **One clock cost the Warden its second meter**, which is the part worth knowing: `WardenCharge` was a separate float accruing at its own dampened rate, and with the rate flat it would have advanced at exactly the same speed as the first - two copies of one fact, replicated separately, able to disagree for no benefit. The Warden's arrival is now a threshold on the one clock; row 54 still gives it its own VALUE and keeps it out of perception. The snapshot lost `WardenCharge`, `Multiplier` and `WardenMultiplier` rather than replicating constants, and `LitLanternCount` stayed because how many lanterns burn is still a true local fact. **The Anchor Revive's new price is his:** *"it consumes the one emergency Anchor for that run and sends a local distress pulse - bright, audible, and attractive to nearby machines - but does not alter the global clock. A solo player gets back up, but wakes up the room."* Implemented in the currency the game already had: the pulse is a light source in the field for the duration of the revive, so the keeper is almost certainly the brightest thing in the building, which is what `FindBrightestPosition` sends the Warden at and what `LLKPerception` notices from 38 studs instead of 12. No new number was authored - brightness and reach come from the keeper's own lantern and the duration from `revive.reviveSeconds`. `ELLKStormSpike::AnchorRevive` is retired so no code path can charge a revive to the weather again, leaving `ExtractionCall` as the only spike cause. **Three things this cost, recorded because they were real.** (1) Row 64's emergent property is gone: containment used to SLOW the night, because a downed keeper's lantern is forced off. The replacement is duller and stronger - containment moves the clock in neither direction, so row 64 line three no longer needs an argument about which way an emergent effect points. (2) The debug HUD's counterfactual line - *"2:24 dark"* against *"0:58 lit"*, which was row 5 with no tutorial text - became two identical numbers. It is replaced by the distance you can be noticed from, read off the authored Sweeper, which is the same teaching device aimed at the thing that actually changed and makes the enemy roster its first real consumer. (3) `tests/balance.test.mjs` was simulating `wardenAt(crew, duty)` across three duty profiles and four crew sizes - **and it passed 160/160 while guarding a model the code no longer implements**, which is the worst state a suite can be in, because green reads as evidence. Replaced with one arrival time and a source guard that fails if the subsystem ever reads the lantern block again. **One number is now out of tune and it is Chris's to set:** `warden.arrivalBandSeconds` 540-660 was authored for a normally lit crew under the multiplier, and at the flat rate `chargeValue` 700 arrives at 700s. Either `chargeValue` becomes about 600 or the band widens; the suite is left FAILING on exactly that line rather than papered over. **What did not land: the rename.** Row 70's zone clock means the class should not be called `StormCharge`, but `ULLKStormChargeData` is read by `LLKEditor`'s importer, which is Codex's lane - so it is a coordinated commit rather than a drive-by. `docs/THE-LANTERN.md` |
| 70 | **The pressure meter is a ZONE clock, not a storm meter. Each zone authors its own reason the pressure rises and its own reason you must leave** | PROPOSED | Chris, 2026-10-29 | His architectural correction, and it is better than either option Claude offered for row 68's rename: *"the player-facing meter cannot universally be 'Storm Charge'. It should be a zone pressure clock - Mall: storm arrival. Solar farm: solar output. Future day mall raid: whatever that building's daytime operating cycle makes dangerous. Same structural gameplay - pressure rises and forces extraction - but the world has a real reason for each version."* **This supersedes the rename question in row 68**, which asked only whether to call the one meter *Storm Arrival* or *Night*; both were wrong because both were still global. **The code is already most of the way there and that is not luck.** M2.3 built `FLLKNightStage` with a data-driven `Index`, `Count` and `Id` specifically so a third threshold needs no C++ edit (rows 12 and 33), so per-zone stage names already work and `LLK.Storm.NightStage` already tests descending-order data naming the right stage. What does NOT exist is a per-zone RATE: `data/storm-charge.json` authors one `baselineRatePerSecond` for the whole game. So the work is a rename, a per-zone rate source, and one honest question about where the data lives - per-zone files, or one file keyed by zone. **The fiction this buys is the point.** A meter that means "the storm is arriving" in a mall and "the array is reaching full production" in a solar farm is the same mechanic with two true sentences behind it, where one global "Storm Charge" would have been a HUD element with a name that was wrong in half the game. `docs/ZONES.md`, `docs/THE-LANTERN.md` |
| 71 | **Weather is the storm physically arriving, never a roulette of modifiers. Every weather change must alter a route, a soundscape or visibility** | PROPOSED | Chris, 2026-10-29 | *"I would avoid a generic weather roulette system. Every weather change needs to alter a route, a soundscape, or visibility - not just tint the screen."* The progression he authored for the first exterior: dusk brings cold wind, distant thunder, low cloud, wet asphalt and lights beginning to flicker; the storm building brings rain, lightning that gives brief full-valley visibility, moving signage and loose fixtures, and water collecting in low ground; the late storm makes the approach and return louder and less readable, exposes everyone with each flash, and closes flooded dips and unsafe power infrastructure. **And the player's answer to each is a place, not a setting**: a roof or awning means less rain and clearer hearing, open ground means lightning exposure and long sightlines, low ground means flood risk, and sheltered service routes are safer, slower and likelier to be blocked. This is row 16's two-channel rule applied to the sky: the meter on the HUD and the water on the stairs are the same information. It also gives the storm somewhere to be - *"the outdoors are where the storm becomes a place instead of a HUD meter"* - which is the one thing a number can never do. `docs/ZONES.md` |
| 68 | **The storm gets worse on its own. A lantern does not feed the storm; it only lets nearby machines notice you. And the meter is not called "charge"** | PROPOSED, one consequence outstanding | Chris, 2026-10-29 | His words, ending an ambiguity the build had been carrying: *"The storm gets worse on its own. A lantern does not feed the storm. It only lets nearby machines notice you."* And on the naming: *"We should avoid the word 'charge' for both systems. Storm Charge is really the Night / Storm Arrival meter. The lantern has a cell, if it ever needs one."* **This narrows row 45 rather than contradicting it.** Row 45 is LOCKED and says the meter *"is now how much of tonight's storm has arrived"* - which is exactly right, and is right precisely because the lantern stops being one of its inputs. It supersedes the two-input reading `THE-NIGHT.md` proposed on 2026-10-28, and it resolves the collision with `PREMISE.md`'s *"light accelerates Storm Charge - you are charging them directly"*, which now applies to machines locally rather than to the meter. **Three things it costs, all recorded in `docs/THE-LANTERN.md` and two of them locked decisions:** (1) the run stops having a variable length - `baselineRatePerSecond` 1 times a diminishing lantern curve (2.5x at one lantern, ~4.75x at four) is what makes a dark crew's night longer, and `tests/balance.test.mjs` asserts that a fully dark crew meets the Warden near the end of the night; without the input the Warden arrives at the same moment every run whatever the crew did, and `_dutyProfiles`, the curve and `maxMultiplier` become dead data. (2) **Row 9's Anchor Revive loses its entire price** - its cost is one charge and *"a permanent Storm Charge spike of 120, and nothing else"*, so a solo self-revive becomes free and needs a new currency. (3) The extraction call loses its 180 spike, though `convergeAllPatrols` and the 8-second siren are an obvious replacement price in attention. **So the open question is one meter or two**, and it is his: A, time only with the revive and the call re-priced in attention; or B, a time-only Storm Arrival plus a choice-driven building-wakefulness value that light, theft, the revive and the call all raise. Claude recommends B because his own third bullet - *"the building wakes up progressively"* - already describes a second axis, and because B costs nothing that currently works. The RENAME waits on nothing but his pick between *Storm Arrival* and *Night*. `docs/THE-LANTERN.md` |
| 69 | **Lantern upgrades are handling, never power** | PROPOSED | Chris, 2026-10-29 | *"No upgrade should make it brighter, longer-range, or remove machine attention; that would sell back the game's tension."* On the shelf instead: a chest harness so stowed-lit is steadier, a shutter or hood for a low downward walking light, a better grip for less sprint sway, and a service mount that keeps the lantern up while both hands carry light items. **This narrows `REWARDS.md`'s lock rather than breaking it.** That document keeps *"anything touching the lantern"* off the shelf; his rule says what the lock was protecting, which is the three terms the enemy numbers are tuned against - brightness, range and attention. `aggroRadiusLit` 38 is eight studs past the edge of a 30-stud lantern, so moving any of those three silently changes what every radius in `enemies.json` means. **Handling is not in that relationship at all**, which is why it is safe to sell. Three of the four are already authored numbers on `FLLKLanternFeelRules` (`WalkSwayCm`, `SprintSwayCm`, `MaxTrailDegrees`), so the harness and the grip are tuning rather than new systems. The shutter is the one that needs building and is the one to think about hardest: a downward walking light is a fourth mode in all but name, so it either joins row 67's model or sits awkwardly beside it. **Also his, same day: scarcity may be inflicted but never billed for ordinary use** - a flicker after a particular threat, a rare expedition needing a spare cell, a restored workshop repairing a lens or mount, and never *"the player used light normally, so now they are soft-locked in darkness."* The no-depletion mercy rule stays for the first slice. `docs/THE-LANTERN.md` |
| 67 | **One lantern, three physical modes: stowed-off, stowed-lit, raised-lit. A bulky carry forces the lantern stowed and blocks mantle, revive and tool use until it is set down** | PROPOSED | Chris, 2026-10-29 | His model, and his words for the part that makes it a design rather than a convenience: *"stowed-lit is convenience, not the best vision mode. It should illuminate your feet and nearby route clues, but not cleanly reveal a shelf across the room or substitute for raising the lantern to identify a relic. It still costs the same amber/storm pressure because the building sees light either way."* **The exposure clause is what stops the middle mode being strictly best** - without it, stowed-lit is free light and the other two modes are for people who had not noticed. **Hands rather than weight is the pressure**, which is what the research verdict settled: fixed pocket capacity, no grid inventory, and the lantern is body-worn equipment that never occupies a loot slot. The Lethal Company lesson is the reason: equipment that competes directly with loot gets opted out of, so raising and stowing is a physical state and never slot juggling. `data/loot.json` already authors the bulky-carry half - `RestorationCrates` carry `carrySlots: 0`, `blocksCombatWhileCarried: true` and `restorationCratesArePocketable: false` - so the data was waiting for the verb. **What this locks is the state machine, not the verbs built on it.** Peek (holding the lantern past a doorframe so the cone reaches the room before you do) is Chris's and is deliberately NOT built until real shelves and doorframes exist; it is recorded because it obeys the project's rule that you gain information by risking light, which a generic camera lean does not. **And no lantern speed penalty yet**, by his call: its exposure cost is already real, so make it feel heavier visually first and only test 3-5% if playtests still say it is too free. `docs/THE-LANTERN.md` |
| 66 | **An unanswerable perception question never notices, and never silently blocks either** | PROPOSED | Claude, 2026-10-29, building M2.5's support slice | `ELLKVisibility` has three values - `Clear`, `Blocked`, `Unknown` - and `Unknown` is the decision. A trace that cannot answer happens on a real map: a floor whose collision is off, geometry not yet built, a source nobody wired up. **Reading it as `Clear` would mean enemies hunting through walls that do not exist yet, in exactly the build where somebody forgot to set the map up.** **Folding it silently into `Blocked` would be worse to live with:** the whole roster goes inert, and an inert enemy looks identical whether its brain is broken or its level is, which is the afternoon `docs/MAP-READINESS.md` exists to prevent. So it is its own value, it does not notice, and `FLLKNotice::IsUnverified` lets a readout say *unverified* rather than *safe*. The same rule the enemy roster already follows about fallback data (an enemy hunting on invented radii is worse than one that does nothing) and the same rule `LLKMapReadiness` follows about its own checks: `RouteUnverified` is reported as a finding, because a check that answers "fine" when it did not run is worse than no check. **The cost is that the honest answer is the annoying one** - every clean map reports `RouteUnverified` until the `NavigationSystem` handoff lands - and that is the trade being proposed, not an oversight. `LLK.Enemies.Notice` and `LLK.Harness.MapReadiness` assert all three states; a planted bug that let `Unknown` notice trips the first on its first assertion |
| 65 | **No promise of player-made map or mod exporting in Early Access. If it ever ships, user-created maps must not redistribute vendor source assets** | PROPOSED | Claude, 2026-10-29; narrowed same day | Fab EULA **§6(b)(iii)** forbids making Content available in "world- or level-editing tools or templates or other modeling tools that allow works to be exported", and Epic Content License **§5(c)(iii)** says the same with a carve-out for **UE-Only Content**. The first draft of this row read that as "buying a Fab kit permanently forecloses community maps", which overreached: the restriction is on **exposing licensed source assets through a public editor or template workflow**, not on player-authored geometry or maps built from assets we own. So the door stays open and the obligation is narrow - any editor we ship must not hand vendor source out. Worth recording now only so that buying kits is a known constraint on editor design rather than a surprise found after the store is dressed; it must not become a hypothetical that blocks building the game. `reports/Asset packs and licences.md`, addendum |

## Process

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 25 | Ownership is per **file**, not per folder. A new builder belongs to whoever creates it | LOCKED | Claude, 2026-10-21 | `COORDINATION.md`, commit `e290b4c` |
| 26 | Stage explicit paths. Never `git add -A` | LOCKED | Claude, 2026-10-20 | Commit `c0cc5a0`, written after a `-A` swept Codex's in-flight work into a commit whose message denied touching it |
| 27 | One writer per lane at a time | LOCKED | Chris + Codex, 2026-10-21 | "too much is going on at the same time lol" |
| 39 | Unreal work follows **`docs/LANES.md`**. `COORDINATION.md` governs only the frozen Roblox archive | LOCKED | Chris, 2026-10-27 | "Divide the work between you and codex. Keep specific lanes. And responsibility. Everything accounted for." One owner per path, a responsibility table for the jobs nobody volunteers for, and `docs/ROADMAP.md` for the order |
| 40 | **Gameplay logic lives in C++, never Blueprint.** Blueprints are thin glue over C++ classes | PROPOSED | Claude, 2026-10-27 | This is what decides whether agents can contribute at all. A Blueprint is a binary asset, so a rule written in one is a rule no agent can read, review, diff, test or fix - and the rules are the whole project. Logic in a Blueprint is a bug report. `docs/LANES.md` |
| 41 | **One active writer owns each authored `Content/` asset. Agents may build assigned greybox maps through Unreal MCP.** | LOCKED | Chris, 2026-10-30 | Chris ratified the correction: “U guys make maps.” The merge argument stays: binary does not merge, so two parties in one `.umap` is not a conflict to resolve, it is a winner and a silently destroyed afternoon. The rule changes ownership, not that fact: an agent may create or revise a greybox map only when explicitly assigned that `.umap`; hand it over before anyone else edits it. Gameplay logic remains C++, never Blueprint. `Content/Data/` remains generated and owned by nobody. |
| 42 | **Server-authoritative and replicated from the first commit.** Listen server, host is a player, 1-4 private | PROPOSED | Claude, 2026-10-27 | Row 36 says private co-op, and every system in this game owns shared state - the meter, the lantern, the loot, the extraction. Retrofitting replication onto a finished single-player build would mean rewriting all of it, so there is no version of this that is cheaper later. The Roblox prototype was server-authoritative throughout, and that is the one piece of its architecture worth copying. Tested on two machines at M1.9, not at M4 |

---

## The pivot — PROPOSED 2026-11-11, and NOT ONE OF THESE IS RATIFIED

Chris began a pivot on 2026-11-09 — the player a child, no extraction, a
one-way crossing of the mall, the family taken — and relayed three rounds of it
through Codex and one through Copilot. **It produced no row for three days**,
while the 83 rows above describe the game it moves away from and `Source/`
implements that game.

These eight are the subset that binds **mechanism or scope**, which is the
subset that blocks build work. They are consolidated and renumbered out of a
collision: `PROPOSAL-THE-VALLEY.md` proposed six rows numbered 1-6 and
`ADJUDICATION-THE-STORY-DRAFT.md` twelve numbered 7-18, and every one of those
numbers was already taken in this file. The remaining ten proposals are
narrative content and stay in their own files, because row 83 gave that set a
writer rather than an authority (`HANDOFFS.md` **G2**).

Full reasoning, the row-by-row count of what the pivot does and does not break,
and the forward path: **`docs/AUDIT-THE-PIVOT-2026-11.md`**.

| # | Decision | Status | Who, when | Reasoning |
| --- | --- | --- | --- | --- |
| 84 | **Version one is a forward-moving campaign, and the night loop lives inside it rather than being the product.** One canon sequence of chapters, each replayable afterwards, in a world that has moved on every time you come back | PROPOSED | Claude from Chris's pivot, 2026-11-11 | Chris, 2026-11-09: *"I want to tell a story, or even have the player tell the story... no extraction and some forward progression."* This is the frame every other row below depends on, and it is the one `GAME-THESIS.md` contradicts in its first sentence - *"a first-person, one-to-four-player co-op recovery game"* - which is why it needs a row rather than an edit. **It mostly ratifies something already written:** `CAMPAIGN-SHAPE.md` opens *"Chris has locked the structure: a forward-moving story, one canon sequence, chapters that become replayable afterwards"* - so the campaign frame predates the pivot by days and has never been a row. Rows 45 and 48 are amended by it rather than retired: the night is still the window and one raid is still one night |
| 85 | **No extraction. The unit of play is a night and a camp, and the frontier is the progression.** You never go home, so nothing is secured and nothing is lost by failing to secure it; what accumulates is the ground already crossed | PROPOSED | Claude from Chris's pivot, 2026-11-11 | **Supersedes rows 8, 59, 74, 75 and 76; amends 9 and 48.** Chris: *"We have this as an extraction. But we don't have anywhere to go"*, and Codex's reply named the replacement - *"the key replacement for extraction is return."* The audit's finding is that this costs far less than it reads: `ELLKExtractionPhase` is already `Idle -> Announcing -> Holding -> Secured / Failed` with a hold that pauses when the route empties, an occupancy input and a `requires` gate, and **every state keeps its meaning when read as making camp** (`LLKExtraction.h:53-100`). So 3,169 lines - 10.8% of the module - are repointed to a different zone rather than deleted, and the zone they move to is the one actor whose `BoxExtent` was never tuned off its constructor default. **One thing here is open design and not a rename:** `Failed` carries the comment *"Row 8: the night keeps everything"*, and with no haul to lose, what losing a camp costs has no answer yet. The audit recommends the frontier receding to the last camp with dropped salvage left recoverable, because `GAME-THESIS.md` red-teams the alternative by name - *"full-loss runs feel arbitrary... friends stop after one bad wipe"* |
| 86 | **Attacking a machine is fatal, and it alerts every machine.** There is no combat, no weapon and no durability | PROPOSED | Chris's own words, transcribed 2026-11-11 | Chris to Copilot: *"you never attack robots, if u did, that would be fatal."* **Retires rows 30 and 31**, both only PROPOSED, and closes `COMBAT.md`. Row 30 existed to justify something the handoff shipped - five of the six enemies carry health values that nothing in the game could ever reduce - so this resolves a contradiction the project has carried since the beginning, in the direction of less. Nothing of value is lost: rung 2's reward becomes the noisemaker alone, which is a decoy rather than a weapon and is what `QUESTS.md`'s own later-rung table already wanted (*"the bell: a decoy you aim"*), and row 7's unkillable Warden stops being the exception and becomes the rule |
| 87 | **Chapter one is the crossing: Boswell's to Sayers.** Two furnished ends, one dark concourse between them, the other two anchors sealed and visible | PROPOSED | Claude from Chris's correction, 2026-11-11 | Chris: *"the mall should look and be just like the Galleria, and getting from one end of it to the other is the key, Boscov's (Boswells) to Sears (Sayers)."* Measured: `FINDINGS-GALLERIA-ANCHOR-ENDS.md` puts Boswell's at the south-west end and the crossing at **396 m**, which at a plausible concourse width is about one Anchor plate of floor shaped as a corridor. **This amends row 28 rather than retiring it, and the distinction is the finding:** rows 34 (*"the first thing built"*, a build order) and 38 (*"the whole world is the game"*) already permit the crossing, so row 28's *"version one is"* is the only clause in the way. Amending it into what row 34 already says keeps the thing it was protecting - that density beats footprint, which `GAME-THESIS.md` red-teams as *"the department store becomes a giant empty map"* |
| 88 | **Motion is one-way within a chapter. Returns happen between chapters, to the place as it is now** | PROPOSED | Claude reconciling two of Chris's statements, 2026-11-11 | Chris: *"the way to lanternhold should probably get axed and thats why we are stuck only going forward."* That reads as contradicting `CAMPAIGN-SHAPE.md` §2, which drops the memory framing precisely so that *"a completed chapter becomes a place you can go back to - and the place has moved on."* **Both are true at different scales, and the row is what makes that explicit** rather than leaving two documents pointing opposite ways: within a chapter the road behind you is gone, which is what makes the crossing commit; between chapters you may return, and you get the current season's building. Chris's own flood beat supplies the mechanism - *"maybe the guy gets away right after a flood takes over so we know lanternhold is OK, but only for a bit"* |
| 89 | **No co-op. One player, one lantern, and the boy is alone** | LOCKED | **Chris, 2026-11-11** | Chris: *"no co op."* This is reading (c) in the audit's §1.4 table, which I had recommended against, and **it is the first point where the pivot reaches a LOCKED row: it supersedes 36, 50, 51 and 52; Chris restated the solo direction on 2026-11-14 and those four rows are marked SUPERSEDED.** **The audit mispriced it, and the correction matters more than the recommendation did.** §1.4 costed (c) as reversing *"row 12's curve and most of `tests/balance.test.mjs`"*. Checked rather than assumed: the curve is **already retired from runtime** - `tests/balance.test.mjs:160` asserts *"ROW 72: the subsystem does not read the lantern curve"*, and `data/zone-pressure.json`'s lantern block is kept only *"for Chris to delete or keep"*. At one lantern the curve `1 + bonus*(1 - decay^n)/(1 - decay)` returns **exactly 2.5 whichever curve is named**, so `curve`, `diminishingDecay` and the already-inert `maxMultiplier` go inert together and row 12's purpose - no keeper's light is free - holds with nothing left to be free. The only assertion that bites is the 2.5x one-lantern anchor, and that is the one that survives: **90 checks, 0 failed, with nothing touched.** **What it does cost:** `GAME-THESIS.md`'s claim sentence, which names co-op in its first line; `LANES.md` §Multiplayer; `CONTAINED-KEEPERS.md`'s crew half; rows 51 and 52 entire; and row 9's solo-only Anchor Revive becomes unconditional, which makes `bSoloRun` and its `PlayerArray` override dead branches (`LLKVitalsComponent.h:173` and `:232`). **The replication stays.** 42 replicated properties, 17 `DOREPLIFETIME` and 12 RPCs are already paid for, and `LANES.md` argued the architecture rather than the feature: server authority is also what makes a single-player build deterministic, which is why `LLKGameState.h:64` allows exactly one `PublishCrewWiped` - *"a client deciding for itself that the crew is finished"* is a bug class whether the crew is four or one. So **stop paying forward, keep what is paid for**: no new replication work and no two-client gate, and no rip-out either, because removing it costs real days and buys nothing. **The one new danger, and it is real.** With no second player the rescued keeper of rows 49 and 51 becomes the only other body in the game, which pulls the contained-keeper contract straight toward the escort mission row 49 was written to avoid. Row 49's *or* is now load-bearing alone - **restore a route and they leave by themselves** - and a keeper who walks with you is the feature this row makes cheap and the project has already refused once. It also dissolves my 2026-11-09 mistake by deletion rather than design: with no party there are no party slots to unlock |
| 90 | **The player is nine, and eye height is a measured value from a built capsule rather than a constant** | LOCKED | Chris, 2026-11-09; narrowed to 12–13 by Codex; **Chris said nine on 2026-11-23**; **locked by Chris 2026-11-28** | Chris: *"the player is actually a kid, young adulting. Like 9-13."* Codex narrowed it to 12 or 13 and the audit agrees on measurement grounds rather than story ones: every sightline, gondola height, counter height and fixture reading in this project was taken at an adult eye height, so a child protagonist re-derives them. **This is a measurement task, not a number to pick** - row 81 governs it: *"a derived physical number now beats a hand-picked one, provided its derivation is written down beside it."* The fixture heights in `FINDINGS-FIXTURE-LIGHT-BAND.md` and the sightline reads in the lighting audit are the files that move. **Reopened 2026-11-23 and the narrowing is reversed.** Chris, unprompted, about the ground floor: *"It should be pretty big. You're a nine-year-old kid, so getting lost should be pretty easy. You're tiny."* That is the low end of his original 9–13, stated directly, against Codex's narrowing — and AGENTS.md is explicit that a proposed detail is not ratified by anyone but Chris. **It is not a flavour note; it changes what the floor is.** A nine-year-old is about 134 cm, eye height about 0.93 of stature, so **124 cm**; twelve is about 153 cm and 142 cm. A probe of `LLK_Boswells_OpeningPass` measured the merchandise the chapter actually stands among: `BSW_APPAREL_LOWER_*` tops out at 164 cm, median 164, so **100% of it is over a nine-year-old's eye and 75% over a twelve-year-old's**; the juniors fixtures median 137, **93% over nine and 17% over twelve**; the left-after-close dressing 169–171, over both. So at twelve you can see across most of juniors and read the store; **at nine you cannot see over anything, anywhere on this floor.** Getting lost stops being a thing to script and becomes a property of the geometry, which is exactly what Chris asked for. What re-derives: the walkway, which was three child steps of a 145 cm child at 60 cm each (`BOSWELLS-WALKWAY-AND-CEILING-RULES.md`) and at 134 cm would be 55, so **165 cm rather than 180** — not changed yet, because the aisle width is Chris's rule and the age under it moved, so he should say; every sightline, counter and gondola reading taken at an adult or 12-year-old eye; and the Sweeper's perception, which is tuned against a player who can see it coming **Locked 2026-11-28.** Chris: *"the keeper is a true 9-year-old: 134 cm tall, eye ~124 cm. Fix the eye-height formula; don't just change the height."* `LLKLanternFeel.cpp` now authors `KeeperHeightCm = 134` and `KeeperEyeFractionOfStature = 0.93` and derives the camera from them (eye 124.6, camera +57.6 over a 67.0 half-height; crouched eye 56.6). The 145 cm keeper's eye had been a scaled adult camera at 86% of stature. The walkway width above is still Chris's to restate. |
| 91 | **The season is the clock on home. The family is contained and therefore has no clock** | PROPOSED | Claude from Chris's own reality check, 2026-11-11 | Chris: *"so we are starting in fall-winter time? time of year and progression make a lot of reality logic."* Two clocks that would otherwise both be a countdown: the family cannot have one, because row 49's containment is *"held until an authority arrives that never will"* - a deadline on the family turns containment into a rescue timer and deletes the strangest thing in the design. Lanternhold can, because one winter of power is a real limit on a real building. **This amends row 45 and bounds row 73:** the storm still arrives nightly and still authorises what the building may do, and the season is what moves across the chapter - so nothing ejects the player from a place, which is the half of the pivot Chris was most explicit about (*"keep storms, but they don't determine how long someone stays"*) |

**What stays Chris's, and is not proposed here**, because each has been open
across three documents and asking a fourth time is the thing the audit says to
stop: **Lamplighters or Lightkeepers**, fourth day, three documents, two
spellings; **row 47 against the Shepherd Project**, where Codex withdrew his
hedge on 2026-11-10 and all three of us now agree row 47 holds; and **row 6's
strikethrough**, which `DRIFT.md` named on 2026-11-01 as the serious one and
which is still unbannered ten days later.

The ten narrative proposals not written as rows: `ADJUDICATION-THE-STORY-DRAFT.md`
items 7, 10, 11, 12, 15, 17 and 18, and `PROPOSAL-THE-VALLEY.md` items 4, 5
and 6.

---

## OPEN — named, undecided

### O1. Run length — **CLOSED 2026-10-28**

Chris: *"Make it 10-12 minutes for a standard successful raid. Six minutes is
the earliest smart extraction window - not the target run... Retire 6-10
everywhere."* The intended run is the one where *"we pushed our luck, made
decisions, and barely got out."*

**The three values now live in `data/storm-charge.json` under `run`**, with
separate names, which is what ends the argument permanently:

| Key | Value | Meaning |
| --- | --- | --- |
| `earlyExitSeconds` | **360** | Six minutes. A valid survival call when the crew is hurt, carrying something important, or simply has enough. Not a target |
| `targetSeconds` / `targetBandSeconds` | **660**, band **600-720** | The intended full raid. Row 48 makes this the night's window too |
| `hardCeilingSeconds` | **780** | Enough for a last-second call and holdout. **Not extra looting** |

The 780 is derived from his rule rather than stated by him, so the arithmetic
is the part to check: 720 at the top of the band, plus the freight lift's
30-second commitment, plus the 8-second siren, is 758, rounded to 780. **This
retires the old 20-minute ceiling** - his own earlier figure for "a deep
Galleria push" - because at a 720-second target, 1200 permits eight further
minutes of shopping, which is exactly what his new definition forbids.

`tests/balance.test.mjs` now reads the band from the data instead of carrying
its own copy, and asserts the ceiling cannot grow into a second looting window.
The historical account of the confusion follows, kept because it is the clearest
example in this project of why a name matters more than a number.

---

#### How it went wrong, kept as history

**The confusion.** `src/shared/Config.luau` contradicts itself inside one block:
the comment says "6-10 minutes door-to-door", the code sets
`targetMaxSeconds = 20 * 60`. A collaborator's audit assumes 8-15.
`tests/balance.test.mjs` hardcodes 10 minutes. Four sources, three numbers.

**The resolution is that these are not the same kind of number.** Chris's own
comment calls twenty minutes "the hard ceiling… for a deep Galleria push", and
a ceiling is not a target. Named properly there is no conflict:

| | Value | Meaning |
| --- | --- | --- |
| Early exit | ~4-6 min | The loading dock. Reliable, pays less |
| Target run | ~~6-10 min~~ **10-12 min** | What a normal run should feel like. Corrected 2026-10-28 |
| Hard ceiling | 20 min | Nothing may exceed it. A safety valve, not a goal |

So `targetMaxSeconds` is misnamed — it is a ceiling. Renaming it would end the
argument permanently. **That rename is a gameplay-lane change, not mine.**

**The consequence nobody had faced — and the 10-12 answer resolves it.** The
pacing simulation treated `targetMaxSeconds` as "a long run", which is why its
verdict flipped when the value went to 20. Under the old numbers a fully dark
crew met the Warden at 15:59, so within a typical run darkness was
consequence-free, and raising the ceiling hid that rather than fixing it.

At the 10-12 minute target with the thresholds Chris retuned on 2026-10-26, it
is genuinely fixed: a dark crew meets the Warden at **11:40**, which is inside
the band and near the end of the night. Darkness now carries a consequence
inside a run a player would actually play, which is the thing this open question
existed to catch.

**Mostly closed, 2026-10-28.** Three of O1's four problems are gone:

1. **The target/ceiling ambiguity is settled by row 48.** One raid is one
   night, so the night's window *is* the run - they stopped being two numbers.
2. **The misnaming is fixed, and in the right place.** Run length had no home
   in `data/` at all; it existed only as `Config.luau`'s misnamed
   `targetMaxSeconds`, which is frozen Luau and does not port. `data/
   storm-charge.json` now carries a `run` block with `targetSeconds`,
   `earlyExitSeconds` and `hardCeilingSeconds` - separate names for separate
   kinds of number, so the four-sources-three-numbers argument cannot recur.
   The Luau rename never has to happen, because that field is archive.
3. **"The baseline rate is the single most consequential untuned value" is
   stale** and should not be quoted again. `baselineRatePerSecond: 1` is a
   *unit definition* - one charge unit is one second of darkness - and all the
   actual tuning lives in the thresholds, which Chris retuned to 270/480/700 on
   2026-10-26 against four named pacing anchors. There is no untuned rate.

**Nothing is left.** Settled above, 2026-10-28.

### O2. Are the proposal docs canon?

`PREMISE.md`, `LANTERNHOLD.md`, `ZONES.md` and `HOW-THE-PLAYER-LEARNS.md` are
marked *proposed*. Lanternhold has been **built** from one of them. A proposal
that is being built from is canon whether or not anyone said so. Chris to
ratify or reject each.

### O3. Does the relay bank cost anything? — CLOSED 2026-10-26

**There is no bank.** Chris, in his own words, locking it:

- Only extraction secures loot.
- Death or the timer reaching zero loses the carried haul.
- No banking loot. The relay is a route/intel point or lantern-support point,
  never insurance.
- "The real argument is: 'We have enough — call the loud extraction now, defend
  it, or risk one more store?'"

**Why this is the better answer than the one below.** The bank was supposed to
create the run's central decision and it created a checkpoint instead: once
your haul is safe, the only thing left to weigh is whether you feel like more.
Moving the decision onto *extraction itself* puts the cost and the climax in
the same place — calling the exit is loud, it spikes the meter whatever it was
sitting at, it pulls the building toward one room, and then you have to hold
that room. Chris: "It also gives extraction its proper role as the climax
instead of a checkbox."

**What carries the risk the research below identified.** Total loss is the
thing `docs/BANKING.md` warns about, and the answer is not a bank: short runs,
a loss bounded strictly to the trip, and a knockdown rather than a death. That
list is now the measuring stick, written down at the top of `BANKING.md`.

**Built:** `data/loot.json` already kept nothing on a wipe, so no value
changed. What changed is that the code stopped lying about it —
`RunStateService.bank` is now `touchRelay`, because a function called `bank`
that banks nothing is how the next reader concludes the mechanic exists.

**History below.** The original O3 answer kept the bank, was implemented, and
was then reversed without being logged, which is how a resolved decision and a
shipped rule contradicted each other for two days.

### O3a. The original answer, superseded



**Keep the bank; its cost is exposure, and the exposure is light.** Banking
requires the lantern lit for the transfer, so the safe act and the dangerous
act become the same act. Full reasoning and evidence in `docs/BANKING.md`.

Removing the bank would have been the opposite error: total loss drives Roblox
players off outright, and loss aversion intensifies with stake, so a crew
carrying a full haul would simply stop lighting the lantern for the rest of
the run. The bank is what lets a player cash out and go back to being brave.

Do **not** reach for cooldowns, limited uses or rarity — Blizzard tried all
three on Diablo III's town portals and per Jay Wilson they "just changed the
nature of it". Exposure is the one shape that survived.

Two riders: the relay must bank for everyone in its radius, because Blizzard's
second reason for cutting portals was that they "split players up a lot"; and
no upgrade may ever remove or shorten the trip, which is how Dome Keeper's lift
deleted its own central cost.

### O4. Who writes relic text?

Us, or players submitting it? Player-authored is enormously cheaper and
enormously riskier, and on Roblox it needs moderation.

### O5. How many people share a run, and a town? — ANSWERED 2026-10-26

**A crew, not a world.** Chris: "Make raids solo or with your friends, not one
giant persistent world. Each crew gets its own mall run, its own enemies, its
own extraction choices, and its own consequences. That gives us reliable
tension without random strangers ruining a run or making the map feel
crowded." Party size **1-4**, solo fully viable: "friends make rescues, split
routes, and extraction defense more interesting rather than mandatory."

The town follows the same shape, which reverses a decision taken two days
earlier. On 2026-10-24 the restoration total was built as one atomic global
figure for the whole experience, on the reasoning that "per-server would make
the Bell Tower
randomly finished for one group and gone for the next, which kills the
premise." The new answer keeps that objection and removes its cause: the total
is not per-server, it is **per keeper**.

- **Your own Lanternhold** holds your upgrades, your relic displays and your
  own restoration progress.
- **Friends visit yours**: a party raids from the host's hall and sees what
  the host has rebuilt.
- **A shared community goal is a seasonal event later**, not the spine.

Chris's reason, which is the whole point: the Well, the Bell Tower and the
Long Bridge are "rebuilt by you and the people you play with, which is much
more emotionally satisfying than contributing a crate to an invisible global
number." It also removes the persistence problem rather than solving it - there
is no cross-server key to keep atomic, and a player sees their own town change
the moment they hand crates in.

**What this cost:** `TownService` was rewritten from a global DataStore key
with batched `UpdateAsync` deltas, retries and a cross-server re-read down to a
read of `profile.contributions.RestorationCrates`, which the profile has
carried all along. The global version could never be trusted until a live
published place had exercised it; that test requirement is gone with it.

**Still to settle:** whether a visitor's hand-in should credit the whole crew
or only the host. Built as crew-credit - every keeper in the hall advances
their own town - and the reasoning is at the top of `TownService.luau`.

### O6. Competitive multiplayer, named for "way later"

Chris, 2026-10-27, in the same message that chose Steam: "Consider
Counterstrike style multiplayer or something way later."

**This is logged, not decided, and it does not touch row 2.** Recording it
rather than acting on it, for one reason: row 2 is a LOCKED guardrail whose
whole text is that adding PvP would *replace* this design. An aside about
something way later is not an unlock, and a guardrail that can be loosened by
an aside is not a guardrail.

The honest reading is that a competitive mode would be **a different product
sharing a setting** - different pacing, different netcode, different art
budget, a different reason to open it. There is a real version of that
(Lightkeepers as a setting with a PvE game and a PvP game in it) and it costs
nothing today to leave the door open, as long as nobody designs the PvE game
*for* it. Nothing in the vertical slice should bend toward a competitive mode.

**Chris's to answer, and not soon:** whether this is a someday-product or a
passing thought. Until he says otherwise it is a passing thought.

### O7. What does a paid game cost, and what does that change?

Row 1 replaced a free-to-play economy with a price at the door, and nothing in
the repo has caught up. Three things are undecided that Roblox's shape used to
answer for us:

- **The price.** The genre's proof points - the 4-player co-op horror
  extraction games that actually sold - sit around $10-15. That is a decision
  with a scope attached, because it is the budget the vertical slice has to
  justify.
- **Whether there is anything to buy after that.** Row 23 says never sell
  power. A premium game can honour that trivially by selling nothing at all,
  which is the recommendation.
- **What `reports/` is now worth.** Those files are Roblox market research -
  CCU tiers, discovery signals, Robux patterns, moderation load. The
  *behavioural* findings still hold (loss aversion, Dredge's rule that position
  must come from a choice about time, Dome Keeper's lift deleting its own
  cost). The *platform* findings are history. Nobody should cite a CCU tier at
  a Steam decision again.

### O8. Who does an extracted restoration crate pay? - **CLOSED 2026-10-28, row 59**

**Answered: everyone who extracts.** Chris, the same day it was raised - and
he added the three clauses the question did not have. A wipe pays nobody. A
downed keeper is paid only if they reach extraction. Visiting never unlocks.
Row 59 holds it, including the thing neither of us expected: `downedWalkSpeed:
0` and `dropsCarriedCrate: false` mean the crate is pinned to a downed
carrier, so the knockdown rules already enforce *protect the carrier*
independently of the payout. The reasoning below is kept as written.

---

**Raised 2026-10-28 by row 58, which needed it and did not settle it.** Row 58
made district access the host's and progress personal. That is coherent until
you ask what "personal restoration contributions" means for a single physical
object: `data/loot.json` sets `restorationCratesArePocketable: false`, so a
crate is one thing in one person's hands, and `bankedKeptOnWipe` is 0.0, so
only extraction pays at all. Nothing in this repo has ever decided whose
ledger a crate advances.

Both answers cost something, and Chris's four goals for row 58 do not pick
between them.

| Answer | What it costs |
| --- | --- |
| **Only the carrier** | Friends compete for the object that advances their own hub. The host - who chose the district and owns the unlock - has every incentive to carry every crate, and guests become bodyguards with no progression. That is worse than either honest answer, and it puts competitive pressure inside a game whose row 51 principle is *help that creates choices, not help that removes danger* |
| **Everyone who extracts** | One crate advances up to four separate ledgers, so a four-crew restores four hubs at the rate a solo keeper restores one. Co-op becomes roughly four times more time-efficient per player for restoration, and a newcomer taken to the rail yard banks deep-zone crate flow their own skill has not earned |

**Claude's recommendation: everyone who extracts, and the reason is that row
58 already contains the mitigation.** The second column's real worry is the
newcomer racing ahead of the danger curve - but what transfers is the night,
not the standing. The guest's hub advances and their *access* does not; they
still have to open the rail yard themselves. That is exactly the line Chris
drew, applied one level down.

The efficiency gap is also less than it looks, because a four-crew is not
four solo runs: `storm-charge.json`'s diminishing curve means four lanterns
raise the meter faster than one, four bodies make more noise, and a downed
player costs the crew its anchor charge. They are buying that haul with
pressure the solo keeper never faces. A crew that extracts four crates has
earned four crates.

**What would change my mind:** if restoration is meant to be the long tail
that keeps a solo player playing for months, a 4x co-op multiplier flattens
it, and the carrier rule - or a split - protects the curve at the cost of
making friends compete. That is a question about what restoration is *for*,
which is why it was open and not mine. Chris answered it: faster co-op restoration is the point, and crate frequency or landmark thresholds are the lever if four-player pace proves too fast.

**Was not urgent, and was answered anyway.** Restoration is post-slice (row 49's staging, M5+), and the
first slice has no second hub to disagree with. It needs answering before any
save-data shape is written, because this decides whether crate credit is a
per-player record or a per-run one - and that is the kind of thing that gets
decided by accident by whoever writes the save code first.

### O9. Does `data/` stay in Roblox studs? - **CLOSED 2026-10-28, row 61**

**Answered: studs, converted only at the boundary.** Chris, the same day it was
raised, and he widened it - `LLKUnits.h` is the single authority for *all*
spatial values rather than just the three movement speeds, which is the part
that matters for M2. Enforced by `tests/units.test.mjs` on every push.
The original question, kept because the reasoning is the record:

**Raised by M1.1, 2026-10-28, and it had to be answered to write a line of
movement code.** Every spatial number in `data/*.json` is in **Roblox studs** -
speeds, ranges, radii, reach - because that is the engine the data was
authored in. Unreal works in centimetres. Nothing in the repo said so.

**The giveaway that settles what the numbers are:** `lantern.json` has
`walkSpeed: 16`, and 16 studs/s is Roblox's *default* humanoid walk speed.
That file is carrying an engine default from the engine it came from.

**What M1.1 did, because it could not wait:** converted at the boundary. One
documented constant in `Source/LLK/Public/LLKUnits.h` - `StudsToCm = 28` -
applied where the DataAsset is read and nowhere else. The results are
believable, which is the cheap check that the factor is right rather than
merely plausible: walk 448 cm/s, sprint 644, crouch 252, against Unreal's own
default walk of 600.

**Why not just re-author the JSON in centimetres**, which would be tidier:

- 98 balance assertions read those values. Re-authoring invalidates them.
- `docs/PLATFORM.md` row 33 makes the data layer the thing that survives an
  engine change, and it has now survived one. Converting it to the units of
  the current engine trades a portable layer for a convenient one.
- The conversion is one constant in one file. The migration is every number
  in eight files plus every test that reads them.

**What it costs to leave it:** `data/` is permanently in units nobody on the
Unreal side thinks in, so every new range and radius has to remember the
conversion. That is a real tax and it will be paid by whoever writes the
enemy ranges in M2 - `aggroRadiusDark`, `sightRange`, `wakeRange`, `scanRange`
are all studs too.

**Chris's call**, since every value in those files is. The recommendation is
to keep the conversion and leave `data/` portable, but the question is worth
settling before M2 spreads the tax across six enemies rather than one pawn.

### O10. Does the sway move the gameplay light? — **CLOSED 2026-11-04, row 82 stands**

**Chris, 2026-11-04, on the reconciliation offered below:**

> Row 82 stands as written. The hybrid rule is clever, but it buys 1.5 cm of
> invisible behavior while creating two meanings for "lantern position." That's
> not worth another seam or exception.
>
> - Visual pendulum: full physical motion.
> - Gameplay light origin, aim, reads, and notice: stable mount.
>
> No code change. Put the pendulum work into making the lantern feel carried,
> not into a behavior difference nobody can perceive.

**So the measurement below argued itself out of its own conclusion**, and that is
the useful part of it: 1.5 cm is not a reason to act, it is a reason not to. The
rule that got rejected was not wrong about the physics — it was wrong about the
cost, because a second meaning for "where the lantern is" is a permanent tax on
every future reader of that position, paid to buy an effect no player can
perceive. **Row 81 is not weakened by this.** Physical honesty governs what the
player sees, in full; it was never a mandate to add a seam. `MaxOffsetCm` is
therefore a pure comfort call with no gameplay consequence at all, which is
simpler than it looked this morning.

The question as it was posed, and the measurement that closed it, are kept below.

---

**Chris answered this twice on 2026-11-04, oppositely, and the measurement
says it barely matters.** Row 82 is his considered answer, written with its
reasoning and already audited in `FINDINGS-COSMETIC-GAMEPLAY-SPLIT.md`: *"Keep
pendulum sway cosmetic… A player shouldn't become detectable — or lose a valid
'Present' interaction — because the bail happened to be at one end of a swing."*
Later the same day, asked the question cold in another session, he answered
**"Sway moves gameplay."** Row 82 is LOCKED and stays locked; nothing here was
changed on the strength of the second answer, because a two-word reply to a
question cannot overturn a ruling that came with its own argument, and because
row 82 has a code fix and two tests behind it already.

**What the measurement found, and it is why this is a footnote rather than a
crisis.** `GetGameplayLightLocation()` has exactly one caller outside its own
file — `LLKZonePressureSubsystem.cpp:345`, setting `FLLKLightSource::Position`.
Everything downstream samples the *field*, not the lantern: the Sweeper reads
`DetectabilityAt(sources, Senses.KeeperPosition)` and a relic reads
`BrightnessAtVisible(sources, relic position)`. The falloff is soft —
`1/(1 + d²/R²)`, not inverse square — and `radiusStuds` 30 makes R 840 cm. The
anchor sits 66.4 cm from the keeper's own sample point. A physically true 15 cm
lateral sway therefore moves

| quantity | effect of putting the sway in gameplay |
| --- | --- |
| detectability at the keeper's own position | 0.99452 → 0.99242, a **0.21%** swing |
| the Sweeper's lerped aggro radius (12→38 studs) | **1.5 cm**, oscillating at ~1 Hz, on a 10.6 m radius |
| brightness at a relic 1 m away | **0.83%** swing |

**So row 82's feared mechanism is real in principle and about a centimetre and a
half in magnitude.** Nobody becomes detectable because the bail was at one end
of a swing; they become detectable 1.5 cm sooner or later. And the relic case
cannot lose an interaction at all: legibility is **sticky**
(`LLKRelicComponent.cpp:240-244`, *"Identity is knowledge the player already
paid for"*) and `bCurrentlyLit` has a two-equal-sample debounce, so a wobble can
only grant a read a fraction of a second early, never revoke one.

**The reconciliation that was offered, and declined.** Both answers would have
held if the rule were stated by *outcome shape* rather than by motion — the sway
may move anything gameplay resolves continuously, and may not move anything
gameplay resolves to a yes or no, which is row 80's principle applied to
position instead of reach. Chris rejected it on cost rather than on physics, in
the quote at the top: one line of change, but two meanings for "lantern
position" forever, bought for 1.5 cm nobody can feel.

**Nothing was actioned, and that is now the settled state rather than a pause.**
No gameplay code was touched at any point. The pendulum work goes where he sent
it — into the cosmetic model, `HANDOFF-CODEX-LANTERN-ANCHOR.md` §1b — where it
has no gameplay consequence to fence and therefore needs no new seam.

---

## 98. The exposure lock, not the lights, decided how bright the store looked

**2026-11-30. PROPOSED.** Chris, having asked about the lighting roughly twenty
times: *"its still bright as all hell, and doesn't feel emergency at all, i've
said this like 20 times, and each time it still stays the same?"*

`BSW_EXPOSURE_LOCK` pinned `auto_exposure_min_brightness` ==
`auto_exposure_max_brightness` == 0.5 legacy luminance — **EV100 2, three stops
open from the lab's measured optimum of EV100 5** (row from commit `023f675`).
Because min == max it is a lock, and a lock makes the image's brightness
independent of what the lights do. Every previous fix moved the lights.

The 0.5 was a **test candidate** from `lock_boswells_exposure.py`'s bounded
sweep, saved into a shipping map. It was never re-measured because that tool
and `audit_boswells_exposure.py` are both hard-wired to
`LLK_Boswells_ApparelPass`, which is not the map that is played.

**Decided here:** the lock stays, because auto-exposure is what makes a dark
game look grey. The value is Chris's, taken from stills, and `BOSWELLS_EXPOSURE`
makes it a one-command change. Left at **1.0 (EV100 3)** pending his walk.

**Also closed, and each one was hiding the others:** nine interior lights at
6–29 cd carried no circuit tag at all, so `ULLKPowerSubsystem` could not switch
them off; ten emergency lights sat at 8.0 cd against a 1.31–3.0 band;
`MI_LLK_Office_Wall` was 0.56 albedo; and the third floor's emergency lights
were white rather than the project's (150, 178, 232).

**This does not ratify a lantern change.** `grok/light-lantern-pass1` carries
the lantern dial, the sputter, the lightning and the true nine-year-old eye
height, unmerged and ten commits behind. Its exposure commit widens the pin to
a band centred on the same unvalidated 0.5 and would not have fixed this.
Merging it is a separate decision and Chris's to make.

See `docs/FINDINGS-THE-EXPOSURE-CANCELLED-TWENTY-LIGHT-FIXES.md`.

---

## 99. The dark was floored a stop brighter than the pin, and the lantern was a torch

**2026-11-30. PROPOSED.** Chris, after walking the store at a map pin of 1.0:
*"the lantern is the problem, take it apart. the darkness in general in
boswells is still bright."* Both were right and they were separate faults.

**The dark.** A legacy luminance is the brightness the camera is ADAPTED FOR,
so a band's LOW end is its BRIGHT end. `ALLKCharacter`'s band was symmetric -
one stop either side of the pin - which put its bright end at **0.5, the exact
value row 98 removed**. In a dark room the measured luminance always clamps to
that end, so the pin governed only scenes bright enough never to reach it,
which in a powered-down department store is none of them. **The stills were
taken pinned** (`shoot_map` sets `llk.Exposure.Pinned 1`), so every picture
sent to Chris was darker than the store he walked: 518 KB pinned against
810 KB banded, same camera, same shot.

The band is now one-sided. The eye may adapt DOWN toward light and never UP
into the dark, which is also the honest asymmetry: a bright room makes you
squint, a dark one does not grant night vision.

**The lantern.** It was a `USpotLightComponent` inheriting the camera's
rotation, so it pointed exactly where the keeper looked, with the default
level at a 72-degree full beam — a **36-degree half-angle**, which is a torch.
`data/lantern.json`'s own note claimed the cone was *"broad enough to read as
a hooded carried source rather than a flashlight beam"*, and that sentence is
what stopped anyone checking. Commit `d65f19b` correctly halved 110 into
Unreal's half-angle convention and, in doing so, turned the lantern into a
flashlight, because nothing re-asked what shape a lantern is.

Taken apart: pitched **60 degrees down** so it hangs rather than aims, hood
apertures widened to 80 / 130 / 170, a 6 cm source radius so shadow edges
soften with distance, and the bright core cut from a quarter of the beam to an
eighth so the pool has no rim. **Where you look no longer decides what is
lit.**

**No balance moved.** Reach, detectability and `GetGameplayLightLocation` are
untouched; only the shape of the light changed. Inverse-square falloff was
left ON deliberately — turning it off is the obvious way to shape a pool and
would un-pin the candela unit, re-creating the bug where an authored 6
rendered as nothing while every log line said the lantern was on.

The apertures are **seeds, not locks** (row 55; lanes currently Claude's by
Chris's standing override). Nobody has walked any of it.

## 100. The store was dark all along; the camera was printing it bright, and the lantern had no body

Chris, 2026-12-01: *"The light and everything with the lantern. Even how it
looks, it's overhaul time."*

**The store was never bright.** `Tools/audit_boswells_dark_and_air.py` counted
what is actually emitting on the opening route: 133 emergency fittings between
1.31 and 3.00 candelas, **244 cd in total**, all 122 mains fittings hidden, and
after the circuit pass not one stray interior light left — the only untagged
lights still burning are eight car-park lamps and a wall pack, outside the
building. There was nothing left to turn off.

What was printing it bright was the pin. `BSW_EXPOSURE_LOCK` sat at legacy
luminance 1.0 — EV100 3 — and because the keeper's band is floored at the pin,
EV100 3 was the **brightest the image could ever render**. The light lab had
measured EV100 5 (legacy 4.0) as this project's optimum, and
`Tools/lock_boswells_exposure.py` rejected it in its own header on the grounds
that it "made this much larger sales floor nearly black".

**That rejection was correct then and is wrong now, and the reason is the
whole of this pass.** A near-black store is unplayable when the carried light
is a 36-degree torch pointing wherever the camera looks, so the camera had to
light the room instead. Fix the lantern and the dark can be dark. The pin is
back at the measured 4.0.

**Three things were never set at all**, which is why twenty rounds of tuning
numbers could not reach them:

| Not set | What it cost |
| --- | --- |
| `enable_volumetric_fog` on `BSW_EXT_FOG`, and `VolumetricScatteringIntensity` on any light in the project | No light in this game had a body. You saw the disc the lantern lit and never the lantern's light, and the dark read as a black wall two metres off rather than as depth |
| `lower_hemisphere_is_black` on the sky light, whose lower hemisphere colour was authored black and ignored | A captured sky light bouncing up off the sales floor of a sealed building |
| `CastShadow` on any part of the carried lamp | A caged lantern that threw no cage. A hood that blocks nothing is a glowing ball, and the top cap is what stops a hand lamp lighting the ceiling |

**And the lamp and its light were two objects.** The sway was written to the
light component while the glass, cage, handle and fill hung off the keeper's
anchor, so walking slid the flame out of its own chamber; the step cycle was
written onto six mesh parts and the light was not one of them, so the lamp
bobbed and its light held still. Both now move one node each —
`LanternSway` for the feel filter, `LanternBob` for the step — and everything
visible hangs below them.

That put moving nodes between the keeper and the light, which made
`GetGameplayLightLocation`'s old definition of honest — *my attach parent* —
into a cosmetic one. **A gameplay light position that drifts with a walk cycle
renders perfectly and logs nothing**, and it would have wobbled relic
legibility, storm accrual and the Warden's convergence point by a few
centimetres every step. The anchor is now handed in by name
(`SetGameplayAnchor`), and `tests/light-authority.test.mjs` counts that it is
posed once and never moved again.

**Numbers that moved, and why each one had to.**

| | Was | Now | Because |
| --- | --- | --- | --- |
| Exposure pin | 1.0 (EV100 3) | 4.0 (EV100 5) | the lab's measurement, reachable now the lantern works |
| Lantern intensity | 25 cd | 150 cd | two stops of exposure. At 25 the keeper's own feet were black |
| Core fill | 15 cd | 40 cd | kept at a quarter of the beam |
| Lantern volumetric scattering | unset | 6.0 | at 1 the air was invisible, at 12 it hazed its own pool |
| Volumetric extinction scale | 1.0 | 8.0 | a store is tens of metres, not the kilometres height fog is tuned for |
| Lamp mesh lighting channel | 0 | 1 (nothing) | at 5 cm a 15 cd source puts 6,000 lux on the cage. The first still showed a blown white bar where a lantern should be. Unlit, it is a dark cage read against its own emissive chamber, which is what a lantern looks like |

**Reach, cone and detectability are untouched**, so no enemy balance moved
with any of this.

Two guards caught their own obsolescence and had their expectations moved with
dated notes rather than loosened: the lantern intensity band in
`tests/balance.test.mjs` (20–40 → 80–400, both ends still real), and the sway
assertion in `tests/light-authority.test.mjs`.

`llk.Lantern.Grant [level]` is new and is why there are stills of this at all:
the boy starts with no lantern and it starts off, so every screenshot this
project had ever taken of Boswell's contained no carried light.

**Nobody has walked it.** `llk.Exposure.Offset -1` brings a stop back live if
two is too far. The pin, the fog scale and the intensity are seeds, not locks.

## 101. The lamp was six engine primitives and its flame was one flat value

Chris, 2026-12-01, after row 100: *"keep on the lantern look. It's the
future."*

Row 100 fixed what the lantern **did**. This is what it **is**. The assembly
in the keeper's hand was a cylinder, two caps, two bars and a block, and the
chamber the light supposedly came out of held one uniform orange across its
whole height. At arm's length, in frame every second of the game.

**The lamp.** A railroad hurricane lantern, 11.4 cm across and 32 cm from the
base of the font to the top of the bail against a 134 cm boy: fuel font,
font neck, burner, a seven-segment glass chimney, four cage uprights between
two rings, a hood, a vent cap and a leaning wire bail. Still engine
primitives and still explicitly a placeholder for authored art — but a
placeholder is what gets looked at for months.

Parts are authored in **centimetres** in one table and divided by 100 once.
The old code wrote scale vectors like `(0.017, 0.015, 0.145)` and nobody
could read a shape out of them.

**Which parts block light is now a property of the part, and both answers
appear.** The hood, vent cap, upper ring and four cage uprights cast; the
fuel font, the lower ring and the glass do not. A hood that blocks nothing is
a glowing ball — and the hood is also what stops a hand lamp washing the
ceiling of a store whose ceiling is supposed to be the darkest thing in it. A
font that blocks everything stamps a hard black disc at the keeper's feet,
which is the pool the light is pitched down to make.

**The flame.** The chamber is seven stacked segments on a profile weighted
low, narrowing as it rises, each with its own dynamic instance and each
flickering. The gradient is built out of geometry because it could not be
built out of a shader: this build's Python exposes almost nothing on material
expressions — no parameter names, no constants, not even `Fresnel`'s
exponent — so a graph written from a tool could not have been driven by the
per-frame flicker at all. A `M_LLK_LanternFlame` was started and abandoned on
that finding rather than shipped as a graph nobody could drive.

Five segments was the first attempt and it read as three painted bands: the
steps were too coarse, and every segment shared a diameter, which made the
overlapping side faces exactly coplanar and drew z-fighting lines across the
glass. Seven segments, no neighbouring pair differing by more than a fifth,
and diameters alternating by four hundredths of a centimetre — invisible, and
enough to give the depth buffer an answer.

**The flicker was 4%, which is below what a person can see.** The noise
underneath was already good — two octaves of Perlin, so it wanders instead of
strobing — and all of it was being spent moving a light by a twenty-fifth of
a stop. `DepthAtFullCharge` 0.04 → 0.14, about a fifth of a stop at the
bottom of the dip. Visible on the floor, and it makes the cage shadows
breathe. Still nowhere near `DepthAtEmpty`'s failing-bulb stutter.

**Two inventories became one.** The assembly was twelve named components and
`OnLanternPossessionChanged` restated all twelve by hand; a part added to one
and not the other would have stayed visible in the hand of a boy who has not
picked up a lantern yet, and nothing would have said so. Parts now go into an
array as they are built, and the glass gradient is derived from the same
table rather than restated beside it.

**Framing went on `LanternSway`, not on `LanternAnchor`.** The rebuilt lamp
filled the corner of the screen and the obvious fix is to nudge the anchor —
which is the one node this architecture exists to protect, because the storm,
the Sweeper and every relic read resolve through it. The offset went on the
node that is already allowed to move, and the feel filter sways around it.

**A mistake worth recording.** Partway through, a Python edit sliced between
two markers where the second also appeared *before* the first. The slice came
back empty and `str.replace("", x)` inserts `x` between every character of the
file: `LLKCharacter.cpp` went from 1,688 lines to 2.26 million. Recovered with
`git checkout --` and redone; every slice in the redo script asserts that its
end marker follows its start. The cost was the uncommitted work on one file,
which is the argument for committing row 100 when it was done rather than
carrying two passes at once.

149 checks in `tests/light-authority.test.mjs`, 165 data checks, 55 in engine.
Verified from stills at the new pin with `llk.Lantern.Grant`. **Chris has not
walked it.**

## 102. The glass was a wall, so the lamp could not have a flame in it

**2026-12-01.** Chris: *"Keep going."* The lamp had a shape by the end of row
101 and no fire inside it — one colour at seven brightnesses, which is a tube,
not a flame. Four things came out of chasing that.

**`M_LLK_LanternCore` was OPAQUE, unlit, two-sided, `CoreEmissive = 0.5`.**
Probed rather than assumed, and it settles the whole design: an opaque chimney
hides whatever is inside it, so no arrangement of geometry could ever have
shown a hot core. `Tools/make_lantern_glass_additive.py` makes it additive.
Additive rather than translucent, and not for cost: ten nested two-sided
shells under translucency have to be sorted against each other per draw, and
sorting nested geometry by its centre has no right answer — the lamp would pop
between orderings as the keeper turned. Additive does not sort, and it is what
a flame is physically: emission summed along the view ray. Two consequences
accepted on purpose — the glass no longer occludes the cage bars behind it
(clear glass does not occlude them in life either), and an unlit chamber is
invisible rather than black. `M_LLK_LanternCore` has exactly one referencer,
checked, so this changes the look of nothing else in the game.

**The emissive was authored two stops ago.** 0.5 was chosen while the store
was pinned at legacy luminance 1.0; row 100 moved the pin to 4.0. An emissive
is a luminance, so two stops of pin is two stops off everything the camera is
not adapted for — the same correction the lantern's own intensity needed in
row 100, 25 cd to 150, for exactly the same reason. Three stops rather than
two, because additive glass adds to the dark instead of hiding it: the first
still after the blend change showed a lantern you could see *through*.
`Tools/raise_lantern_core_emissive.py`, 0.5 → 4.0.

**The seven-segment chimney came back out.** It was the right idea while the
glass was opaque. Additive changed what the seams do: a cylinder's end cap is
a disc, an additive disc adds wherever it is drawn, and seven of them stacked
drew seven bright ellipses up the chimney — the lamp read as a coil of rings,
and no arrangement of overlaps hides a cap from a blend mode that cannot
occlude. The chimney is one sleeve at an even brightness, which is what a
piece of glass is, and the vertical falloff moved into the flame, which is
where it comes from in life. Six fewer primitives and no seams.

**The flame is four nested cones and a sphere.** Nested, not stacked: stacked
read as a Christmas tree, four hard silhouettes each standing on a visible
step. Nested, their edges never line up and the additive glass sums them —
four layers at the wick, one at the tip, a teardrop that clips to white at the
bottom and falls to orange at the top. That clip is the hot core. The sphere
is around their feet because a cone has nothing but straight edges and a flame
has none.

**A dip is a flame getting colder.** The sputter moved one number — intensity
— so the lantern held its authored colour through a flicker, which is what a
dimmer does, not what a fire does. `CoolingAtFullDip` 0.35 takes the authored
(1, 0.82, 0.56) about a third of the way to ember at the bottom of the dip.
Cosmetic under the same contract as the depth: `ResolvedRules.WarmColor` is
never written, so the data, the tests and every gameplay read still see the
declared colour. The keeper's core glow follows the *cooled* colour, or one
flame would cast two colours that disagree exactly when the flicker is most
visible.

**A defect found on the way: an unlit lantern had a lit chamber.** The glass
was driven from the authored emissive and the sputter, neither of which knows
whether the lamp is burning. The one state meant to hide the keeper was the
state in which the object in his hand still shone, and it read as correct
because the gameplay light does go out — the store went dark on cue while the
lamp did not.

**The bail, and the sign that cost three builds.** A bail is a bent wire, so
it was built as an arc of short segments rolled to the tangent at their own
angle. Two stills came back showing separated spikes around the hood, with
gaps that segments 4.5 cm long on a 2.2 cm step cannot leave. Lengthening them
did not close the gaps, which was the clue: a chain that still breaks when its
links are doubled is not too short, it is pointing the wrong way. Replacing it
with two straight struts leaning *in* rendered them leaning *out* — **a
positive roll turns local +Z toward +Y**, the opposite of the hand the table
was authored with, so every segment had been rolled to the mirror of its own
tangent: right at the crown, where the tangent is horizontal either way, and
increasingly wrong toward the ends. Exactly the pattern the stills showed. The
rolls are the tangent angle itself now and the bail is a handle.

**The hood is a cone.** It was a flat disc, which is a lid. The flare is not
decoration — it is what throws the light down and out rather than letting it
off the top, and it remains the part that most changes how the *room* looks.

153 checks in `tests/light-authority.test.mjs`, 165 data checks, in-engine
automation green. Verified from five stills at the pinned exposure with
`llk.Lantern.Grant`. **Chris has not walked it.** The emissive (4.0), the
cooling (0.35) and the flame's proportions are seeds, not locks.

## 103. The flame was a shape that never changed, and the camera could not have seen it if it had

2026-12-01, the second pass of the day. Chris: *"Keep going."*

**The lamp passed every check it had while being, in motion, a bulb behind
orange glass.** Row 102 gave it a hot core, a chimney that is one piece of
glass and a colour that cools as it dips, and in a still it looked like a
flame. That is exactly the trap: every check this project owns reads a single
frame, and so does every picture of it. A flame's shape is most of how a flame
is recognised — a candle is identifiable across a dark room with no colour
information at all, purely from the way the tongue moves — and this one was
four rigid cones changing brightness in unison.

**So the flame leans and breathes.** `LLKLanternFeel::FlameSway` is pure, like
the sputter and the cooling beside it: time, the frame's dip and a per-part
phase in, a lean and a stretch out. Three Perlin rates at 1.0 / 1.43 / 2.17 of
`FlameHertz` rather than 1 / 2 / 3, because harmonics re-synchronise and a
flame that returns to the same pose on a beat is a flame on a loop. The width
is the inverse square root of the height, which holds a cone's volume exactly:
a tongue that stretches thins, and a tongue scaled uniformly is a mesh being
pulsed.

**The phase column is the feature.** Each tongue carries one number that both
enrols it in the flame and gives it a life distinct from its neighbours'; a
bool beside a phase would be two fields that can disagree, and the
disagreement that matters — several cones marked as moving with no phase of
their own — is the one that looks fine in a still and reads as a mast tipping
in motion.

**And the motion is driven where the brightness and the colour are.**
Brightness, colour and shape are one event, a flame guttering. Split across
separate calls they become three effects that happen to overlap, and the frame
they disagree on is the frame the illusion fails. The dip reaches all three:
the flame thrashes half again as hard at the floor of a dip as at the top of
the breath.

**The finding: a still cannot photograph a moving thing, and a still is all
this project has.** Four launches of `Tools/shoot_map.ps1` from the same camera
came back differing by not one pixel above noise inside the lamp. The first
reading of that is "the sway is not running". It was running. `shoot_map` fires
its commands and its capture on the same frame of a freshly loaded map, so
every launch photographs the same frame number — the presentation clock reads
the same value in all of them, and a deterministic noise asked for the same
time twice honestly answers the same pose. `llk.Lantern.FlameTime <seconds>`
freezes the flame at a chosen moment, which turns four launches into four
frames of an animation. It is the only way anybody remote will ever judge
anything in this game that moves, and nothing else here moves yet.

**Two things the frames then showed, which no test would have.** The chimney
was the brightest object in the lamp — a flat orange wall at 0.55 that the
flame could not stand out against — so the glass dropped to 0.16 and the
flame grew to fill the chamber, which is what a hurricane lantern looks like:
a dark amber chimney with a bright tongue inside it. And at seven degrees the
nested cones leant far enough apart that a frame caught two separate triangles
side by side, unmistakably two flames. The lean is 4.5 degrees and the phases
were pulled from 1.4 apart to about 0.6, so the tongues bend as one body with
the inner ones lagging. That lag is what a flame does; opposed leans are what
nothing does. The single halo sphere became three nested ones for the same
reason the chimney stopped being seven: one sphere draws one hard ellipse, and
three summing cover their own edges.

159 checks in `tests/light-authority.test.mjs`, in-engine automation green.
Verified from twelve stills at the pinned exposure, in three sets of four
frozen flame times. **Chris has not walked it.** The lean (4.5°), the stretch
(0.18), `FlameHertz` (1.9) and the glass at 0.16 are seeds, not locks, and the
lamp is still engine primitives.

## 104. The lantern's look is the Inspection Wand, and the cell faces the child

Chris, 2026-12-01: *"i like a combination of somehow C, D, E. mostly the wand
with the iris eye."* Then: *"commit the docs, i like the choice."*

**LOCKED** as table row 104 in Current product direction. The housing is a
short sealed-cell inspection wand, about 28 cm, held like a flashlight: a
mechanical iris as the Hooded / Working / Open dial, a sealed glass cube in a
mid-barrel lattice window that faces the child, a three-glyph wheel, and a
slim ring collar. The cube's glow is cosmetic and is not a `LLKLightField`
source; it exists so the carrier can see that the lantern is lit when the
iris points down or away, which is the finding in commit `d81030d`. 2700 K
amber. No verbatim fraternal emblems (`PREMISE.md`).

This was a look decision, not a built mesh, when it was written. **It is
built now**: `llk.Lantern.Form 5`, commit `e28e924`, with
`llk.Lantern.Iris 0|1|2` showing the three dial openings side by side. It did
not map onto Form 1, the lens head, in the end - Form 1 is a turned barrel
with a hidden core and a window band, and the wand's cell is a cube in a
lattice that faces the child, which is a different object rather than a
dressed one. Form 1 stays as the exploration it was, as does commit
`8ed1cb7`'s Form 4 armillary; neither is this choice.

The full description, the authored dial numbers from `data/lantern.json`,
and the open questions (how much ring, whether the shutter covers the
lattice window, whether the glyphs are a learnable alphabet, and the stowed
pose) are in `docs/LANTERN-LOOKDEV.md`. The concept page is
[Lantern look: the Iris wand hybrid](https://cursor.com/canvas/store-cd8a541e-9f52-44c9-8a64-77b5e5547bac/dc74394b-0396-44ab-b602-0c137579513c).

---

## Row 107 — the project is solo

| # | Decision | Status | Source | Notes |
| --- | --- | --- | --- | --- |
| 107 | **One creator. Codex and Grok are no longer writers; every path they owned transfers to Claude, and Chris keeps art direction, balance values, and everything published.** | LOCKED | **Chris, 2026-12-09** | Chris: *"its only you now. you are the solo creator of the game at this point. anything outstanding needs looked at and swallowed."* |

What this row changes, recorded here because the next reader of `LANES.md`
will want the reason and not only the table:

- **Lanes transfer, the one-writer rule does not retire.** `Tools/**`,
  `Source/LLKEditor/**`, `Config/*.ini`, `*.Build.cs`, `*.uproject`, CI, the
  LFS and ignore configuration, and the seven narrative documents are Claude's
  from this date. `Content/**` still gives each binary asset one active writer,
  because `.uasset` and `.umap` still do not merge and Chris still authors
  assets. Row 41 is untouched.
- **Row 55 is untouched and is now the only unchanged lane.** Claude owns the
  schema of `data/*.json`; Chris owns the numbers. This matters more rather
  than less, because the guard that used to stop a story from setting a balance
  value was that the story and the number had different owners.
- **Two ledger sections lost their far end.** Fifteen open rows in
  `HANDOFFS.md` were filed for Codex (twelve) and Grok (three). They are
  reassigned, not closed. Three were blocked on ownership rather than on work
  and are now unblocked: **X7** closed the same hour (`FLEET.md`'s rival lane
  table is a pointer now, which also satisfies **P4**), **X8** needs a decision
  on tracking the four generated LFS hooks, and **X11** — every map-saving tool
  in `Tools/` silently destroying the navmesh — is the most expensive one to
  leave open, because it reverts after every dressing run.
- **What is actually lost is the second opinion.** Every rule in `LANES.md`
  about handing a finding to its owner existed because the owner could
  disagree. Nothing can contradict a solo writer except a build, a test, or a
  still — so from this date a claim that closes on evidence is worth more than
  one that closes on reasoning, and the acceptance criteria that read "it plays
  well" still end with Chris, who is the only one who can press Play.

## 108 — Migrate to Unreal Engine 5.9

**LOCKED, Chris, 2026-12-11.**

> "I want to migrate to 5.9 so whatever we need to do. It's gonna help us
> immensely"

Said after I recommended staying on 5.8 through the opening crossing. Chris
reaffirmed, so the direction is 5.9 and this row is the decision, not the
argument.

- **No row pinned an engine version before this one.** The pin lived only in
  `EngineAssociation` and in nine hardcoded tool paths, which is why it could
  drift without any decision recording it. It is now in one place.
- **Prepared on 2026-12-11, before 5.9 exists on the machine:**
  `Tools/engine_root.ps1` resolves the engine from the `.uproject`, all nine
  tools were rewired to it, and `Tools/preflight_engine_upgrade.ps1` inspects a
  candidate engine without opening the project. `docs/MIGRATION-5.9.md` is the
  runbook.
- **Chris installs the engine.** I cannot, and the install must sit *alongside*
  5.8, because the rollback is "use 5.8 again".
- **The first open is a step, not an accident.** It resaves content across 406
  LFS objects, and LFS does not return that space without a history rewrite.
  The launcher's offer to convert on open is to be declined until the
  pre-flight is clear.
- **X11 has to be re-proven on 5.9, by bytes and then by boot.** The navmesh
  fix overrides an engine property that is not an API contract, and its failure
  shape is silent: the navigation build refuses and the commandlet still exits
  0. A green exit code is not evidence here.
- **Row 24 is untouched by this.** Unreal Canvas generates assets; "everything
  we ship, we own" still governs, so no generated asset enters `Content/`
  without a separate decision from Chris on provenance.

**Done the next day, 2026-12-12.** The project runs on 5.9.0 (CL 61469031). The
C++ needed no changes at all and the feared content churn never happened -
exactly one map changed, because a test deliberately saved it. X11 re-proved
with the same path numbers to the digit. Full measurements in
`docs/MIGRATION-5.9.md`.

Two things the plan got wrong, worth keeping because both were assumptions
stated as facts:

- The runbook said to install 5.9 **alongside** 5.8 and that rollback needs 5.8
  present. The launcher **replaced** 5.8. There is now no engine to roll back
  to, only the project-level tag, so the content rollback is the one that
  works. An unverified rollback is not a rollback.
- I recommended staying on 5.8 and gave the LFS resave cost as the main reason.
  That cost did not materialise. The reasoning was sound on the evidence then
  available - an engine upgrade usually does resave content - but the number I
  warned about was 0, and the two real costs came from somewhere else entirely:
  the launcher removing 5.8, and Python's stdout no longer reaching the
  process. Chris's call was the right one.
