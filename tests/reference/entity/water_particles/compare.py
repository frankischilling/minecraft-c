"""Compare prepared water-particle ticks and exercise the native water-entry callback."""

from pathlib import Path
import re
import subprocess
import sys
import tempfile


def main():
    executable = Path(sys.argv[1]).resolve(strict=True)
    expected = Path(__file__).with_name("ticks.txt").read_text(encoding="ascii").splitlines()
    with tempfile.TemporaryDirectory(prefix="water-particles-") as directory:
        root = Path(directory)
        resources = root / "resources"
        (resources / "lang").mkdir(parents=True)
        (resources / "achievement").mkdir()
        (resources / "lang/en_US.lang").write_text(
            "stat.mineBlock=Mine %1$s\nstat.useItem=Use %1$s\n"
            "stat.breakItem=Break %1$s\nstat.craftItem=Craft %1$s\n",
            encoding="ascii",
        )
        (resources / "lang/stats_US.lang").write_text("# Authored fixture\n", encoding="ascii")
        (resources / "achievement/map.txt").touch()
        (root / "game").mkdir()
        result = subprocess.run(
            [str(executable), str(resources), "game"],
            cwd=root, text=True, capture_output=True, timeout=60,
        )
    print(result.stdout, end="")
    print(result.stderr, end="", file=sys.stderr)
    actual = [line.removeprefix("WATER ") for line in result.stdout.splitlines()
              if line.startswith("WATER ")]
    if actual != expected:
        for index, pair in enumerate(zip(actual, expected)):
            if pair[0] != pair[1]:
                print(f"Water tick row {index}\nNative: {pair[0]}\nJava:   {pair[1]}", file=sys.stderr)
        print(f"Compared {len(actual)} native rows with {len(expected)} Java rows", file=sys.stderr)
        return 1
    return 0 if result.returncode == 0 and not result.stderr and re.search(
        r"^PASS: [1-9][0-9]* water particle checks$", result.stdout, re.MULTILINE
    ) else 1


if __name__ == "__main__":
    raise SystemExit(main())
