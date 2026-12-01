"""Run one CI shard while keeping CTest dependencies and fixtures together."""

import argparse
import json
from pathlib import Path
import subprocess


def partition_tests(tests, shard_count):
    names = [test["name"] for test in tests]
    parents = dict.fromkeys(names)
    fixtures = {}

    def find(name):
        while parents[name] is not None:
            name = parents[name]
        return name

    def join(left, right):
        left, right = find(left), find(right)
        if left != right:
            parents[right] = left

    for test in tests:
        name = test["name"]
        for entry in test.get("properties", ()):
            prop, values = entry["name"], entry["value"]
            if prop == "DEPENDS":
                for dependency in values:
                    if dependency in parents:
                        join(name, dependency)
            if prop in ("FIXTURES_REQUIRED", "FIXTURES_SETUP", "FIXTURES_CLEANUP"):
                for fixture in values:
                    join(name, fixtures.setdefault(fixture, name))

    # Stripe in registration order so nearby variants of a test spread out.
    shards = [[] for _ in range(shard_count)]
    assignments = {}
    for index, name in enumerate(names):
        shard = assignments.setdefault(find(name), index % shard_count)
        shards[shard].append(name)
    return shards


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--config")
    parser.add_argument("--count", type=int, required=True)
    parser.add_argument("--shard", type=int, required=True)
    parser.add_argument("--parallel", type=int, required=True)
    args = parser.parse_args()
    if not 1 <= args.shard <= args.count:
        parser.error("--shard must be between 1 and --count")

    build = args.build.resolve()
    ctest = ["ctest", "--test-dir", str(build)]
    if args.config:
        ctest.extend(["-C", args.config])
    inventory = subprocess.check_output(ctest + ["--show-only=json-v1"], encoding="utf-8")
    tests = json.loads(inventory)["tests"]
    selected = partition_tests(tests, args.count)[args.shard - 1]
    selection = build / "test-shard.txt"
    selection.write_text("".join(name + "\n" for name in selected), encoding="utf-8")
    print(f"Shard {args.shard}/{args.count}: {len(selected)} of {len(tests)} tests", flush=True)
    return subprocess.call(ctest + [
        "--tests-from-file", str(selection), "--parallel", str(args.parallel),
        "--no-tests=error", "--output-on-failure",
    ])


if __name__ == "__main__":
    raise SystemExit(main())
