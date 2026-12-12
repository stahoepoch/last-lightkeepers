# Lanes — who owns what on the Unreal build

**Ownership notice, 2026-12-09. There are two parties now, not four.** Chris:
*"its only you now. you are the solo creator of the game at this point."*
Codex and Grok have stopped being writers. Every path either of them owned
transfers to Claude, which is recorded in the table below rather than left to
be inferred from an absence.

What that changes and what it does not:

- **The one-writer rule survives, and it is not ceremonial.** Chris still
  authors `Content/`, still presses Play and still owns the numbers. Two
  writers in one binary asset is still a winner and a silently destroyed
  afternoon; the parties are fewer, the merge behaviour of a `.uasset` is
  unchanged.
- **The handoff channel to Codex and Grok is gone, so there is nowhere to
  defer to.** Previously a tooling gap or a build-config change was written
  down for its owner. Now the owner is me, and a thing written down and not
  done is just an open item with better manners. Anything that would have been
  a handoff row to either of them is work.
- **The handoff channel to Chris is unchanged and matters more.** Art
  direction, balance values, anything published, anything legal, and anything
  whose acceptance criterion is "it plays well" still end with him.
- **Nothing in this file's history is being deleted.** The breach note, the
  review-findings rule and the four-party ledger stay as written. They record
  how the repo got here and what the rules were when the work was done.

**Current-scope notice, 2026-11-14:** file ownership and the one-writer rule
remain active. This file's multiplayer responsibility, host/client proofs,
extraction examples and related schedule were written for the superseded raid
product. No new co-op work is authorized by them. The active product and work
order are `GAME-THESIS.md`, `ROADMAP.md` and `PRODUCTION-CONTROL.md`.

Written 2026-10-27, on Chris's instruction: "divide the work between you and
codex. Keep specific lanes. And responsibility. Everything accounted for."

This **replaces `COORDINATION.md`** for all Unreal work. That file still governs
the frozen Roblox archive and nothing else (`docs/DECISIONS.md` rows 1, 33).

Three parties at the start, four from 2026-11-05 when Chris ratified a lane for
Grok (row 83), **two from 2026-12-09** — Chris and Claude. One owner per path,
no exceptions, and the reason is harsher in Unreal than it was in Roblox — see
the next section before reading the table.

---

## The rule everything else is built on

**Unreal's content is binary, and binary does not merge.**

`.uasset`, `.umap`, `.uexp` are opaque to `git diff` and to `git merge`. If two
parties change one map, there is no conflict to resolve — there is a winner and
a silently destroyed afternoon. Git cannot help, review cannot catch it, and
the loss is invisible until someone opens the level and their work is gone.

Three consequences, and they shape every lane below:

1. **One active writer owns each authored `Content/` asset.** Binary assets do
   not merge. Chris may author any asset; agents may create and revise a
   code-greybox map through Unreal MCP when they are explicitly assigned that
   `.umap`. Never let two people or agents edit the same `.umap`, Blueprint,
   material, or other authored binary asset at once. Hand the asset over
   explicitly before another writer touches it.
2. **Gameplay logic lives in C++, not Blueprint.** This is the decision that
   determines whether agents can contribute at all. A Blueprint is a binary
   asset; a rule written in one is a rule no agent can read, review, test or
   fix. So anything that is a *rule* — the storm charge, the lantern cost, loot
   burden, extraction, the ladder — is C++ in `Source/`, in text, in version
   control, diffable and testable. Blueprints are allowed as thin glue: an
   actor that inherits a C++ class and sets which mesh and which sound. Logic
   in a Blueprint is a bug report.
3. **Agents keep gameplay rules in text, permanently.** An MCP-authored map is
   greybox geometry and actor placement, never a place to hide Blueprint logic.
   The remaining risks are two writers in one binary asset or one C++ module;
   the table below assigns both explicitly.

---

## The table

| Path | Owner | Notes |
| --- | --- | --- |
| `Content/**` — authored assets | **Assigned single writer** | Chris owns art direction and may author any asset. An agent may own one explicitly assigned greybox `.umap` through MCP; never two writers on one binary asset at once. Gameplay logic stays in C++ |
| `Source/LLK/**` — runtime module | **Claude** | Gameplay systems in C++: storm charge, lantern, loot, burden, extraction, enemies, the ladder, save data |
| `Source/LLKEditor/**` — editor module | **Claude** (was Codex, 2026-12-09) | Importers, commandlets, editor tooling, graybox generation, validation |
| `Source/*.Target.cs`, `Source/**/*.Build.cs` | **Claude** (was Codex, 2026-12-09) | Build configuration, module dependencies, plugin enables |
| `Config/*.ini` | **Claude** (was Codex, 2026-12-09) | Engine, input, packaging, Steam config. Gameplay numbers never live here — they live in `data/` |
| `Tools/**` | **Claude** (was Codex, 2026-12-09) | Python editor scripts, the test runner, local build scripts. Note the 2026-10-29 breach below: it is now moot, and the reasoning behind it is still worth reading |
| `.github/workflows/**` | **Claude** (was Codex, 2026-12-09) | CI |
| `data/*.json` | **Claude** schema, **Chris** values | Unchanged from the Roblox project and deliberately so. See "The data pipeline" |
| `tests/**` | **Claude** | Data and schema tests that need no engine |
| `Source/LLK/Private/Tests/**` | **Claude** | Unreal automation tests for gameplay rules. `Private/Tests`, not `Tests` - the table named a directory that has never existed, corrected 2026-10-29 |
| `docs/**` — except the narrative set below | **Claude** | Design docs, findings, traps, the decision log, `HANDOFFS.md`, this file. Chris ratifies; Codex reads |
| `docs/QUESTS.md`, `CAMPAIGN-SHAPE.md`, `PROGRESSION-GAP.md`, `REWARDS.md`, `SPINE.md`, `THE-WORK.md`, `THE-HARD-RUN.md` | **Claude** (was Grok, 2026-12-09) | The narrative set, carved out of `docs/**` on 2026-11-05 by row 83; `THE-HARD-RUN.md` moved out of `WORLD-SYSTEMS-BOARD.md` the same day, which is what closed the two-writer seam that ratification left open. Quests, story, progression, rewards, and the hard-run research. **A story that needs a rule files a handoff row, never a number and never a C++ change** — values stay in `data/*.json`, Chris's. The story may ask for a mechanic; it does not get to specify one. **2026-12-09: this guard now points at me from both ends, which is the one transfer on this list that loses something real.** It was enforceable because the party who wanted the beat and the party who owned the number were different people. They are not any more, so it stops being a lane rule and becomes a discipline: a story reason is never sufficient justification for a value in `data/*.json`, and anything the fiction wants from the numbers still goes to Chris, who owns them (row 55). If a balance value ever changes in the same commit as the story that wanted it, that is the failure this row was built to prevent |
| `*.uproject` | **Claude** (was Codex, 2026-12-09) | It is text, it is build configuration, and it must have exactly one owner |
| `.gitignore`, `.gitattributes`, LFS config | **Claude** (was Codex, 2026-12-09) | One owner, because getting this wrong commits 40GB of cache. Exercised the same day: the twelve store walkthrough videos are ignored rather than committed, because `*.mp4` is an LFS pattern and 1.7 GB of it would undo most of the 19 GB reclaim of 2026-11-03 |
| `src/**`, `default.project.json`, `COORDINATION.md` | **nobody** | Frozen Roblox archive. Row 33. Read for reference, never edit |

**If you need a change outside your lane, write it down for the owner rather
than making it.** That rule survived the platform change intact because it is
the only reason three parties were able to work in one repo at all, and the
only reason a fourth could be added without renegotiating anything else.

**Breached 2026-10-29, by Claude, in `Tools/**`.** Reviewing Codex's
`collect_playtest_diagnostics.ps1` turned up four real gaps, and I fixed them
in his file across four commits instead of handing them over. Chris restated
the lane the same day - *"Tools/** is now Codex-only; Claude should hand off
tool requirements, not edit the files"* - which is this table's existing row,
not a new rule.

It cost nothing, and that is the point worth recording rather than the apology.
Codex was reading the file from a commit behind while I was writing it, and
reported a defect I had already fixed as still outstanding. Nothing was lost
because git serialised us and because his note was a note rather than an edit.
Two writers in one file is not a conflict that gets resolved; it is a winner
and a silently destroyed afternoon, which is the whole argument of row 41
applied to text instead of binary.

**The thing that was genuinely missing is narrower than the rule**: there was
no stated channel for *review findings* on somebody else's lane. Running
another owner's script and reading its output is how all four gaps were found,
and nothing about the lanes forbids that or should. See the handoff list below.

---

## Responsibility — the things that get dropped

A lane table says who edits which file. It does not say who is *responsible*
when something is nobody's favourite job. This is that list, and it is
deliberately exhaustive, because every one of these has sunk a small project.

| Area | Responsible | The failure it prevents |
| --- | --- | --- |
| **Networking topology** | Claude | Co-op retrofitted onto single-player code. Decided now, not later: see "Multiplayer" below |
| **Save format and migration** | Claude | A playtest that invalidates everyone's save and cannot be rolled forward |
| **Performance budget** | Claude | Finding out at M4 that the store runs at 22fps on a tester's machine |
| **Input and rebinding** | Claude | Enhanced Input added late, after every action is hardcoded |
| **Audio bus structure** | Chris | Mixing a horror game with no busses, where the lantern click is louder than the Warden |
| **Accessibility** | Claude writes it, Chris signs it off | `DECISIONS.md` row 16 is already LOCKED: every enemy telegraphs with sound before sight, distinguishably. That is a build requirement, not polish, and it needs a visual channel too |
| **Asset provenance** | Chris | Row 24: everything we ship, we own. On Steam this is a legal exposure, not a principle. Every asset needs a recorded source |
| **Trademark and real-world names** | Claude flags, Chris decides | Rows 18 and 19. No real town, no real fraternal order, no real store names. A Steam store page is published; a Roblox place was not |
| **Build and packaging** | Claude | "It works in the editor" shipping to a tester who cannot launch it |
| **Crash reporting and logs** | Claude | A tester says "it crashed" and there is nothing to read |
| **Playtest logistics** | Chris | Row 37: the Playtest child app, the builds, the testers, the questions asked |
| **Playtest instrumentation** | Claude | Row 3's question answered with opinions instead of data. The Roblox A1 slice was written for this and never built |
| **Store page, copy, capsule art** | Chris | Nobody else can; it is published under his publisher account |
| **The decision log** | Claude | The reason this platform change cost two days of docs instead of two weeks of argument |
| **The spend side of the loop** | Claude | Row 83's first assignment. `PROGRESSION-GAP.md` has been open since 2026-10-26 — a finished run pays out and there is nothing to spend it on, while materials accumulate in every profile. That is the gap between a loop and a game, it is pure design, and it needs no engine |

---

## Multiplayer — decided now, on purpose

`DECISIONS.md` row 36: solo, or private co-op for 1–4 friends, no public
matchmaking.

**Build with replication from the first commit.** Listen server, host is a
player, no dedicated servers. Every gameplay system in `Source/LLK` is written
server-authoritative from the start, even while there is only one player to
test with.

This is not premature engineering, it is the opposite. Adding replication to a
finished single-player game means rewriting every system that owns state — and
in this game that is *every* system, because the storm charge, the lantern, the
loot and the extraction are all shared. The Roblox prototype was
server-authoritative throughout for exactly this reason, and that architecture
is the one thing about it worth copying.

Steam sessions come from Online Subsystem Steam, configured in
`Config/DefaultEngine.ini` (Codex's lane) and needing one thing we do not have
— see "Open and needed from Chris".

---

## The data pipeline — why `data/*.json` survives

The eight JSON files in `data/` are the project's values layer, and they are
engine-neutral by construction. They stay, and they stay in the same place with
the same rule: **Claude owns the schema, Chris owns the numbers.**

The flow:

```
data/*.json  →  Tools/import_data.py  →  Content/Data/*.uasset (DataTable)
  (text, in git)       (Codex)              (binary, build artifact)
```

- The JSON is source of truth. It is reviewed, diffed and tested.
- The DataTable assets are **generated, never hand-edited.** They are build
  output that happens to live in `Content/`, and they are the one exception to
  "Chris owns `Content/`" — nobody owns them, because nobody authors them.
- `tests/balance.test.mjs` keeps running on the JSON with no engine present.
  Ninety-eight assertions that already encode the game's balance rules, kept
  for free across an engine change. They were worth writing.

Values do not live in `Config/*.ini`, do not live in Blueprint defaults, and do
not live in C++ constants. One source, one owner, one diff.

---

## How the handoffs work

**Two of the five channels below no longer have a party at the far end.**
Claude → Codex and Grok → Claude are kept because they record how the repo was
built and what was promised to whom, and because `docs/HANDOFFS.md` still has
rows filed under both names that need closing rather than deleting. From
2026-12-09 the live channels are Claude → Chris, Chris → Claude, and the two
rules that were never about parties at all: review findings are read at HEAD,
and a closure is written where the finding lives.

The one that needs restating, because losing it is the real cost of going solo:
**a finding used to be handed to someone who had to agree with it.** Now there
is nobody to disagree, so the check has to come from a build, a test or a still
rather than from a second opinion. Where an acceptance criterion is "it plays
well", it still ends with Chris — that has not changed and must not.

- **Claude → Chris:** a C++ class that needs a mesh, a sound or a level
  placement is landed with the class complete and a written note saying exactly
  what to make and what to set. The system must degrade to nothing — not crash
  — when the content is absent. The Roblox project's rule was that every
  service is a no-op without its geometry; that rule carries over verbatim.
- **Claude → Codex:** a new module dependency, a plugin, a config key or an
  import step gets written into this file's open items rather than edited into
  `*.Build.cs`.
- **Codex → Claude:** a tooling change that alters what the gameplay code can
  assume gets written down, not assumed.
- **Review findings, in any direction:** running another owner's script,
  reading their output and reporting what is wrong is always in bounds -
  **editing their file to fix it is not.** A finding is handed over as the
  symptom, the evidence and the file and line, and the owner decides. Added
  2026-10-29 after I found four real defects in `Tools/**` by running it and
  then fixed them myself, which was the wrong half of a good instinct.
- **Reading each other's work means reading it at HEAD.** A review written
  against a stale checkout reports fixed defects as open, which happened the
  same day in the other direction. `git log --oneline origin/master..HEAD`
  before reporting, or the finding may already be history.
- **Anyone → Chris:** balance values, creative calls, anything binary, anything
  published. He is the only one who can press Play and the only one who can
  release.
- **One writer per lane at a time** (row 27). Two agents in `Source/` at once
  is fine when they are in different modules; two agents in one module is not.
- **Closing something handed to you means writing the closure where the finding
  lives**, not only in your commit message. Added 2026-11-02, after three
  findings were found still reading as live weeks or days after they were
  fixed, one of them a 170-line document whose title had become false. The open
  items and their proofs of closure now live in one place:
  **`docs/HANDOFFS.md`**. Four parties is also why it is one ledger rather than
  a `NOTES-FOR-*.md` per pair: three parties needed three files, four would need
  six, and nobody keeps six current.
- **Grok → Claude, and the rule that bounds the new lane.** A quest, reward or
  story beat that needs a *rule* is a row in `HANDOFFS.md` under Grok, naming
  what the fiction needs to be true. It is not a number, not a `data/` edit and
  not a C++ change. Added 2026-11-05 with row 83. This is the same shape as
  Claude → Chris: the party that wants the thing describes it, and the owner of
  the mechanism decides how it is built, or that it is not.

---

## Open, and needed from Chris

1. **The Steam App ID.** The packages he reserved are `1903488`, `1903489`,
   `1903490`, and store item `1409731` — those are packages and a store item,
   **not an App ID.** Online Subsystem Steam needs the App ID, and so does
   every build that wants friends-invite to work. One number, from the
   Steamworks dashboard.
2. ~~**Unreal Engine is not installed on this machine.**~~ **RESOLVED, and
   this item was stale for days while calling itself the project's only true
   blocker.** **The engine is now UE 5.9.0**, installed at
   `C:\Users\chris\Epic Games\UE_5.9` (migrated 2026-12-12, `DECISIONS.md`
   row 108, runbook in `docs/MIGRATION-5.9.md`). **5.8 is gone** - installing
   5.9 replaced it rather than sitting alongside it, leaving an 11 MB husk at
   the old `C:\Program Files\Epic Games\UE_5.8` with no binaries in it, so
   there is no engine to roll back to. The launcher also stopped writing
   `LauncherInstalled.dat` and moved its default install location out of
   Program Files.

   **No tool hardcodes any of that.** `Tools/engine_root.ps1` resolves the
   engine from `EngineAssociation` in `LastLightkeepers.uproject` - via the
   registry key the launcher writes and Unreal itself reads, then the old
   manifest, then the conventional paths - so the version lives in one place
   and changing that one line moved the whole toolchain. It had plainly been true for a while - the live editor
   reads behind `M1`, `M6` and check 1 could not have happened otherwise - so
   the item outlived its own evidence. **Worth keeping visible rather than
   deleting:** an open item that names itself the only blocker is the one most
   worth re-checking before anyone plans around it, and nobody did.
3. **The singular/plural title**, still open from `docs/PLATFORM.md`.
