"""Run one CI shard while keeping CTest dependencies and fixtures together."""

import argparse
import json
from pathlib import Path
import subprocess

from ninja_shard_targets import ninja_shard_targets


def partition_tests(tests, shard_count, costs=None):
    names = [test["name"] for test in tests]
    parents = dict.fromkeys(names)
    if len(parents) != len(names):
        raise ValueError("CTest reported duplicate test names")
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

    assignments = {}
    groups = [find(name) for name in names]
    if costs is None:
        # Spread nearby variants in registration order without timing data.
        for index, group in enumerate(groups):
            assignments.setdefault(group, index % shard_count)
    else:
        group_costs = {}
        for name, group in zip(names, groups):
            group_costs[group] = group_costs.get(group, 0) + costs.get(name, 1)

        loads = [0] * shard_count
        for group in sorted(group_costs, key=group_costs.__getitem__, reverse=True):
            shard = min(range(shard_count), key=loads.__getitem__)
            assignments[group] = shard
            loads[shard] += group_costs[group]

    shards = [[] for _ in range(shard_count)]
    for name, group in zip(names, groups):
        shards[assignments[group]].append(name)
    return shards


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--config")
    parser.add_argument("--count", type=int, required=True)
    parser.add_argument("--shard", type=int, required=True)
    parser.add_argument("--parallel", type=int, help="Build or test concurrency (required for testing)")
    parser.add_argument("--costs", type=Path, help="JSON object of test names and positive integer costs")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--build-only", action="store_true", help="Build the selected Ninja targets")
    mode.add_argument("--use-selection", action="store_true", help="Run the tests selected by --build-only")
    args = parser.parse_args()
    if not 1 <= args.shard <= args.count:
        parser.error("--shard must be between 1 and --count")
    if not args.build_only and args.parallel is None:
        parser.error("--parallel is required for test execution")

    build = args.build.resolve()
    ctest = ["ctest", "--test-dir", str(build)]
    if args.config:
        ctest.extend(["-C", args.config])
    selection = build / f"test-shard-{args.shard}-of-{args.count}.txt"
    if args.use_selection:
        selected = selection.read_text(encoding="utf-8").splitlines()
        print(f"Shard {args.shard}/{args.count}: running {len(selected)} selected tests", flush=True)
    else:
        inventory = subprocess.check_output(ctest + ["--show-only=json-v1"], encoding="utf-8")
        tests = json.loads(inventory)["tests"]
        costs = None
        if args.costs is not None:
            costs = json.loads(args.costs.read_text(encoding="utf-8"))
            if not isinstance(costs, dict) or any(
                type(cost) is not int or cost < 1 for cost in costs.values()
            ):
                parser.error("--costs must contain a JSON object of positive integer costs")
        shards = partition_tests(tests, args.count, costs)
        selected = shards[args.shard - 1]
        selection.write_text("".join(name + "\n" for name in selected), encoding="utf-8")
        print(f"Shard {args.shard}/{args.count}: {len(selected)} of {len(tests)} tests", flush=True)

    if args.build_only:
        command = ["cmake", "--build", str(build)]
        if args.parallel is not None:
            command.extend(["--parallel", str(args.parallel)])
        if args.config:
            command.extend(["--config", args.config])
        try:
            plans, executables = ninja_shard_targets(build, args.config, build / "shard-ctest-commands.txt", shards)
            selected_targets = plans[args.shard - 1]
            executable_count = sum(target in executables for target in selected_targets)
            print(f"Building {len(selected_targets)} targets including {executable_count} executables", flush=True)
            if selected_targets:
                command.extend(["--target", *selected_targets])
        except (OSError, ValueError, subprocess.CalledProcessError) as error:
            detail = getattr(error, "stderr", None) or str(error)
            print(f"Building default targets because the shard build plan is unavailable: {detail.strip()}",
                  flush=True)
        return subprocess.call(command)

    return subprocess.call(ctest + [
        "--tests-from-file", str(selection), "--parallel", str(args.parallel),
        "--no-tests=error", "--output-on-failure",
    ])


if __name__ == "__main__":
    raise SystemExit(main())
