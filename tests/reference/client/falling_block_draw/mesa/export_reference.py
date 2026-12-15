"""Export the retained, completed same-host Linux JVM observations."""

import argparse
import json
from pathlib import Path
import shutil
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import packet as P

SCOPE = ("Four fresh unchanged-original Linux LWJGL 2.9.0 Pbuffer VMs on Mesa26/LLVM21; "
         "alpha8 Pbuffer selection; denied SDK setup probes retained; no observed source-call "
         "network/exec/write attempts; no raster or framebuffer parity claim.")


def write(path, value):
    path.write_text(json.dumps(value, separators=(",", ":")) + "\n", newline="\n")


def stream(path):
    text = path.read_text()
    lines = text.splitlines()
    rows = [P.loads(line.partition(" ")[2]) for line in lines if line.startswith("FALLING ")]
    devices = [P.loads(line.partition(" ")[2]) for line in lines
               if line.startswith("FALLING_DEVICE ")]
    denials = [P.loads(line.partition(" ")[2]) for line in lines
               if line.startswith("FALLING_SETUP_DENIALS ")]
    P.need(len(rows) == 24 and len(devices) == 1 and len(denials) == 1 and
           lines[-1] == "FALLING_COMPLETE profiles=24 network=1 denied_writes=0 exec=2 "
                        "active_network=0 active_execs=0 raw_allocations=0 source_replacements=0",
           "all original rows and exact guarded completion")
    return rows, devices[0], denials[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ordinary", required=True, type=Path)
    parser.add_argument("--passive", required=True, type=Path)
    arguments = parser.parse_args()
    ordinary = arguments.ordinary.resolve(strict=True)
    passive = arguments.passive.resolve(strict=True)
    capture = {"ordinary": P.load(ordinary / "capture.json"),
               "passive": P.load(passive / "capture.json")}
    P.need(capture["ordinary"]["status"] == capture["passive"]["status"] == "PASS",
           "only completed original captures")
    raw, devices, denials, traces, code, hashes = [], [], [], [], [], {}
    inputs = [ordinary / "capture.json", passive / "capture.json"]
    for index, mode in enumerate(("interpreter", "default")):
        folder = passive / mode
        for path in (ordinary / ("ordinary-" + str(index) + ".stdout"),
                     folder / "target.stdout"):
            rows, device, denied = stream(path)
            raw.append(rows); devices.append(device); denials.append(denied)
            inputs.append(path)
        path = folder / "journal.jsonl"
        records = [P.loads(line) for line in path.read_text().splitlines()]
        traces.append([record for record in records if record["event"] == "call"])
        code.append([record for record in records if record["event"] == "code"])
        inputs.extend((path, folder / "target.stderr", folder / "observer.stdout",
                       folder / "observer.stderr"))
    for path in inputs:
        hashes[str(path)] = P.digest(path)
    # These are authored observers only. No original game/SDK class replacements.
    for name, source in (("FallingObservation.java", ordinary), ("FallingJdi.java", passive)):
        shutil.copyfile(source / "producer" / name, HERE / name)
    write(HERE / "capture-receipt.json", capture)
    write(HERE / "finite.json", {"schema": "FALLING_DRAW_MESA_FINITE_V1", "raw_runs": raw,
                                "devices": devices, "setup_denials": denials,
                                "traces": traces, "code_runs": code})
    names = ("finite.json", "capture-receipt.json", "FallingObservation.java", "FallingJdi.java",
             "compare.py", "export_reference.py", "README.md")
    write(HERE / "provenance.json", {"schema": "FALLING_DRAW_MESA_PROVENANCE_V1",
                                    "archive_sha256": P.ARCHIVE_SHA256, "scope": SCOPE,
                                    "files": {name: P.digest(HERE / name) for name in names},
                                    "raw_sha256": hashes})
    # Import by path: the parent also intentionally has a module named compare.
    import importlib.util
    spec = importlib.util.spec_from_file_location("mesa_admission", HERE / "compare.py")
    checker = importlib.util.module_from_spec(spec);spec.loader.exec_module(checker)
    checker.read()
    print("Admitted Linux Mesa:24 calls in four fresh VMs;" + str(HERE))


if __name__ == "__main__":
    main()
