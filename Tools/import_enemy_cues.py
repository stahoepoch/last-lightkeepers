"""Seven enemy cues are rendered, committed, licence-clean and unimported.

Chris, 2026-11-29, on what the machines are:

> *"all robots are hostile, they are programmed to do their job, and save
> humanity. thats what makes all robots scary."*

`data/enemies.json` opens with *"Every enemy must telegraph with sound before
sight - that is an accessibility requirement, not polish."* It is not met.
`ALLKWindowWalker::Act` broadcasts `OnTelegraph` and **nothing subscribes**, so
a mannequin wakes and walks at a nine-year-old in total silence; `ALLKSweeper`
plays `/Engine/EngineSounds/1kSineTonePing` under a variable literally named
`TemporaryCue`.

Meanwhile `assets/audio/` holds all seven cues, rendered from arithmetic by
`make_cues.py`, committed, and owned outright. Only four were ever imported -
the Sweeper's three stock cues and the Sayers voice.

**Why they stopped there, which is the actual root cause.**
`assets/MANIFEST.md` said what to do next: *"Not yet uploaded. These have no
`rbxassetid` because nothing has been uploaded - that is an account action and
Chris's to take. Upload, then record the ids in the Shipping table above and
swap them into the rigs."* There are no rigs and no `rbxassetid` in a UE5
build. The next step after rendering these pointed at a platform the project
left on 2026-10-27, so it could never be taken, and the cues have sat in the
repository ever since. The manifest paragraph is corrected in the same commit
as this script.

**Row 41 and why this is not someone else's asset to write.** Row 41 gives each
*authored* `Content/` asset one active writer, and excludes generated assets -
`Content/Data/` is *"generated and owned by nobody."* These are generated: the
master is `make_cues.py`, the `.wav` is today's render, and `make_cues.py`'s own
closing line is the instruction being followed here - *"Import into Content/ and
record the rows in assets/MANIFEST.md before anything references them."* Four
identical files are already imported and wired this way.

It imports only; it wires nothing and saves no map.

    Tools/run_editor_python.ps1 -Script <abs path to this file>
"""

from pathlib import Path
import unreal

# Each cue, and the folder it belongs in. Grouped by family rather than dumped
# in one folder, matching Content/Audio/Sweeper and Content/Audio/Opening.
CUES = (
    ("sweeper-telegraph-v1", "Sweeper"),
    ("window-walker-wake-v1", "WindowWalker"),
    ("stocker-telegraph-v1", "Stocker"),
    ("glimmer-scan-v1", "Glimmer"),
    ("ficus-wake-v1", "Ficus"),
    ("warden-approach-v1", "Warden"),
    ("extraction-siren-v1", "Run"),
)

ROOT = "/Game/Audio"


def require(ok, why):
    if not ok:
        raise RuntimeError("CUES " + why)


def say(message):
    unreal.log("CUES " + message)


project = Path(unreal.Paths.project_dir())
tools = unreal.AssetToolsHelpers.get_asset_tools()

imported = []
already = []
for name, family in CUES:
    source = project / "assets/audio" / (name + ".wav")
    require(source.is_file(), "missing source wav: %s" % source)

    folder = "%s/%s" % (ROOT, family)
    target = "%s/%s" % (folder, name)
    if unreal.EditorAssetLibrary.does_asset_exist(target):
        already.append(name)
        continue

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])

    # Read the asset back rather than trusting the task. An import task that
    # fails is silent; this project has shipped a whole system over an absent
    # thing with a clean log before, and this is the cheapest place to refuse.
    sound = unreal.EditorAssetLibrary.load_asset(target)
    require(isinstance(sound, unreal.SoundWave),
            "import produced no SoundWave at " + target)

    seconds = sound.get_editor_property("duration")
    channels = sound.get_editor_property("num_channels")
    require(channels == 1,
            "%s imported with %d channels; positional audio wants a point "
            "source (docs/ASSETS.md)" % (name, channels))
    say("%-24s -> %-34s %.2fs, mono" % (name, target, seconds))
    imported.append(name)

if already:
    say("already present, left alone: %s" % ", ".join(already))
say("%d imported, %d already there, %d total cues"
    % (len(imported), len(already), len(CUES)))
require(len(imported) + len(already) == len(CUES), "a cue went missing")

# Every cue the roster names must now exist, because the accessibility rule is
# per enemy and a partial import is the state this script exists to end.
for name, family in CUES:
    require(unreal.EditorAssetLibrary.does_asset_exist(
        "%s/%s/%s" % (ROOT, family, name)), "missing after import: " + name)
say("all seven enemy cues are in Content/Audio")
say("DONE - nothing was wired and no map was saved")
