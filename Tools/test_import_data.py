#!/usr/bin/env python3
"""Black-box checks proving the data importer goes red for contract drift."""
from __future__ import annotations

import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "data"
IMPORTER = ROOT / "Tools" / "import_data.py"

def copy_data() -> Path:
    root = Path(tempfile.mkdtemp()) / "data"
    shutil.copytree(SOURCE, root)
    return root

def invoke(directory: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run([sys.executable, str(IMPORTER), "--data-dir", str(directory)], text=True, capture_output=True, check=False)

def modify(directory: Path, filename: str, change) -> None:
    path = directory / filename
    value = json.loads(path.read_text(encoding="utf-8"))
    change(value)
    path.write_text(json.dumps(value), encoding="utf-8")

def must_fail(label: str, filename: str, change, excerpt: str) -> None:
    directory = copy_data()
    modify(directory, filename, change)
    result = invoke(directory)
    if result.returncode == 0 or excerpt not in result.stderr:
        raise AssertionError(f"{label}: wanted {excerpt!r}; stdout={result.stdout!r}, stderr={result.stderr!r}")
    print(f"PASS {label}")

def main() -> int:
    result = invoke(SOURCE)
    if result.returncode:
        raise AssertionError(result.stderr)
    print("PASS valid data")
    manifest_dir = Path(tempfile.mkdtemp()) / "payloads"
    emitted = subprocess.run([sys.executable, str(IMPORTER), "--data-dir", str(SOURCE), "--emit", "--output", str(manifest_dir)], text=True, capture_output=True, check=False)
    if emitted.returncode:
        raise AssertionError(emitted.stderr)
    manifest = json.loads((manifest_dir / "asset-manifest.json").read_text(encoding="utf-8"))
    headers = "\n".join(path.read_text(encoding="utf-8") for path in (ROOT / "Source" / "LLK" / "Public" / "Data").glob("*.h"))
    expected_tables = {"DT_Enemies", "DT_LootTiers", "DT_LedgerRooms", "DT_LedgerRungs", "DT_Relics", "DT_WorkshopUpgrades", "DT_TownLandmarks"}
    expected_assets = {"DA_ZonePressure", "DA_Lantern", "DA_LootRules", "DA_WorkshopRules"}
    if {item["asset"] for item in manifest["DataTables"]} != expected_tables or {item["asset"] for item in manifest["DataAssets"]} != expected_assets:
        raise AssertionError("asset manifest no longer names the eleven generated outputs")
    for item in manifest["DataTables"]:
        pattern = rf"USTRUCT\([^)]*\)\s*struct\s+{re.escape(item['rowStruct'])}\s*:"
        if not re.search(pattern, headers):
            raise AssertionError(f"manifest row struct is not a reflected DataTable declaration: {item['rowStruct']}")
    for item in manifest["DataAssets"]:
        pattern = rf"UCLASS\([^)]*\)\s*class\s+LLK_API\s+{re.escape(item['class'])}\s*:"
        if not re.search(pattern, headers):
            raise AssertionError(f"manifest DataAsset class is not a reflected declaration: {item['class']}")
    loot_asset = next(item for item in manifest["DataAssets"] if item["asset"] == "DA_LootRules")
    if loot_asset.get("keyedObjectFields", {}).get("extraction") != "key-to-id-array":
        raise AssertionError("loot extraction must promote object keys into FLLKExtractionPoint.Id")
    storm_asset = next(item for item in manifest["DataAssets"] if item["asset"] == "DA_ZonePressure")
    if storm_asset.get("derivedFields", {}).get("thresholds") != ["darkSeconds", "regularUseSeconds", "oneLanternSeconds"]:
        raise AssertionError("storm threshold timing fields must remain writer-derived from value")
    def all_keys(value):
        if isinstance(value, dict):
            yield from value.keys()
            for child in value.values(): yield from all_keys(child)
        elif isinstance(value, list):
            for child in value: yield from all_keys(child)
    unreal_keys = set()
    for path in (manifest_dir / manifest["unrealPayloadDirectory"]).glob("*.json"):
        unreal_keys.update(all_keys(json.loads(path.read_text(encoding="utf-8"))))
    reflected_bools = set(re.findall(r"(?:TOptional<bool>|bool)\s+(b[A-Z]\w*)\s*(?:=|;)", headers))
    missing_bools = sorted(reflected_bools - unreal_keys)
    if missing_bools:
        raise AssertionError(f"Unreal payload is missing reflected boolean property key(s): {', '.join(missing_bools)}")
    unprefixed_bools = {name[1].lower() + name[2:] for name in reflected_bools}
    leaked_bools = sorted(unprefixed_bools & unreal_keys)
    if leaked_bools:
        raise AssertionError(f"human-facing boolean key(s) leaked into Unreal payload: {', '.join(leaked_bools)}")
    print("PASS manifest matches the reflected Unreal contract")
    must_fail("unknown gameplay keys are errors", "lantern.json", lambda value: value["movement"].__setitem__("sprintSped", 99), "unrecognised key(s): sprintSped")
    directory = copy_data()
    directory.joinpath("keepers.json").write_text("{}", encoding="utf-8")
    result = invoke(directory)
    if result.returncode == 0 or "unrecognised contract file(s): keepers.json" not in result.stderr:
        raise AssertionError(f"unknown data file: stdout={result.stdout!r}, stderr={result.stderr!r}")
    print("PASS unknown data files are errors")
    must_fail("missing gameplay keys are errors", "zone-pressure.json", lambda value: value["warden"].pop("effect"), "missing required key(s): effect")
    must_fail("lantern levels out of dim-to-bright order are errors", "lantern.json", lambda value: value["light"]["levels"].reverse(), "ordered dim to bright")
    must_fail("a default lantern level that names nothing is an error", "lantern.json", lambda value: value["light"].__setitem__("defaultLevel", "Blinding"), "is not among")
    must_fail("unknown enums are errors", "zone-pressure.json", lambda value: value["lantern"].__setitem__("curve", "freeLight"), "unknown enum value")
    must_fail("enemy family shapes are errors", "enemies.json", lambda value: value["Warden"].__setitem__("health", 1), "unrecognised key(s): health")
    print("All importer contract tests passed.")
    return 0

if __name__ == "__main__": raise SystemExit(main())
