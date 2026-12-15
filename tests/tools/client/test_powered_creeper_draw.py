"""Exercise the charged Creeper shell and texture scroll with authored resources."""
import argparse
import importlib.util
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, required=True)
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix="powered-creeper-", dir=args.work_dir.resolve()))
    authored = load("powered_creeper_authored", Path(__file__).with_name("test_creature_draw.py"))
    assets, world = out / "assets", out / "world"
    authored.authored_assets(assets)
    authored.authored_world(world)
    png = load("powered_creeper_png", Path(__file__).with_name("test_startup.py")).authored_png
    power = assets / "armor/power.png"
    power.parent.mkdir()
    power.write_bytes(png(64, 32, lambda x, y: ((x * 11) & 255, (y * 19) & 255,
                                               ((x + y) * 7) & 255, 255)))
    environment = os.environ.copy()
    environment["ALSOFT_DRIVERS"] = "null"
    for name in ("APPDATA", "HOME", "XDG_DATA_HOME", "XDG_CONFIG_HOME", "XDG_CACHE_HOME"):
        directory = out / name.lower()
        directory.mkdir()
        environment[name] = str(directory)
    command = [str(args.executable.resolve(strict=True)),
               str(ROOT / "tests/client/startup/fixtures"), str(assets), str(world), str(out)]
    result = subprocess.run(command, cwd=out, env=environment, capture_output=True, timeout=300)
    (out / "native.stdout").write_bytes(result.stdout)
    (out / "native.stderr").write_bytes(result.stderr)
    if result.returncode or result.stderr:
        raise AssertionError(f"native failure {result.returncode}: {result.stderr.decode(errors='replace')}")
    match = re.search(rb"Charged Creeper: ([1-9][0-9]*) checks;4 genuine profiles\r?\n$", result.stdout)
    if match is None:
        raise AssertionError("missing completed charged Creeper controls")
    rows = [json.loads(line) for line in (out / "powered.ndjson").read_text().splitlines()]
    if len(rows) != 6 or [row["case"] for row in rows[:4]] != list(range(4)):
        raise AssertionError("incomplete four-profile transport")
    if [row["charged"] for row in rows[:4]] != [False, True, True, False] or \
       [row["batches"] for row in rows[:4]] != [0, 36, 36, 0] or \
       not all(row["returned"] for row in rows[:4]):
        raise AssertionError("charged shell draw results")
    if rows[1]["shift"] == rows[2]["shift"] or \
       rows[4]["visible_shell_pixels"] <= 16 or rows[4]["scrolling_pixels"] <= 16:
        raise AssertionError("visible shell and texture animation")
    if rows[5] != {"failure_prefix_retained": True}:
        raise AssertionError("checked retained failure prefix")
    print(f"Charged Creeper: {int(match[1])} native checks; {out / 'powered.ndjson'}")


if __name__ == "__main__":
    main()
