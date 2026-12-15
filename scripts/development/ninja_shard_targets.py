"""Plan executable builds for single-config CMake Ninja test shards."""

import os
from pathlib import Path
import subprocess


def declared_commands(build, config, command_file):
    reader = Path(__file__).with_name("read_ctest_commands.cmake")
    subprocess.run([
        "cmake", f"-DMC_BUILD_DIR={build}", f"-DMC_COMMANDS_FILE={command_file}",
        f"-DCTEST_CONFIGURATION_TYPE={config or ''}", "-P", str(reader),
    ], check=True, capture_output=True, text=True)
    commands = {}
    for line in command_file.read_text(encoding="utf-8").splitlines():
        name, *arguments = (bytes.fromhex(field).decode("utf-8") for field in line.removesuffix("\t").split("\t"))
        if name in commands:
            raise ValueError(f"Duplicate generated command for {name}")
        commands[name] = arguments
    return commands


def default_inputs(query):
    lines = iter(query.splitlines())
    if next(lines, None) != "all:" or next(lines, None) != "  input: phony":
        raise ValueError("Ninja has no standard CMake all target")
    targets = []
    for line in lines:
        if line == "  outputs:":
            break
        if not line.startswith("    "):
            raise ValueError("Unexpected Ninja all target input")
        targets.append(line[4:].removeprefix("|| ").removeprefix("| "))
    if not targets or line != "  outputs:":
        raise ValueError("Ninja reported an incomplete default build")
    return targets


def target_registry(registry, build):
    outputs = {}
    executables = set()
    for line in registry.splitlines():
        target, rule = line.rsplit(": ", 1)
        path = Path(target)
        if path.is_absolute() and path.is_relative_to(build):
            path = path.relative_to(build)
        outputs[os.path.normcase(path.as_posix())] = target
        if "_EXECUTABLE_LINKER__" in rule:
            executables.add(target)
    return outputs, executables


def command_targets(arguments, build, outputs):
    targets = set()
    for index, argument in enumerate(arguments):
        # A driver can consume a path, -Dvar=path, label=path, or a CMake list.
        for value in (argument, argument.partition("=")[2]):
            for item in value.split(";"):
                path = Path(item)
                if not path.is_absolute() or not path.is_relative_to(build):
                    continue
                output = outputs.get(os.path.normcase(path.relative_to(build).as_posix()))
                if output is not None:
                    targets.add(output)
                elif path.suffix.lower() == ".exe" or (
                    index == 0 and item == argument and not path.is_file()
                ):
                    raise ValueError(f"CTest executable is missing from Ninja's graph: {path}")
    return targets


def partition_build_targets(test_shards, commands, build, outputs, defaults, executables):
    if {name for shard in test_shards for name in shard} != commands.keys():
        raise ValueError("CTest inventory and generated command names differ")

    common = set(defaults) - executables
    required = [
        {target for name in shard for target in command_targets(commands[name], build, outputs)}
        for shard in test_shards
    ]
    # Build standalone executables even if all the tests omit them.
    unassigned = sorted(executables.intersection(defaults).difference(*required))
    count = len(test_shards)
    return [
        sorted(common | targets | set(unassigned[index::count]))
        for index, targets in enumerate(required)
    ]


def ninja_shard_targets(build, config, command_file, test_shards):
    cache = (build / "CMakeCache.txt").read_text(encoding="utf-8").splitlines()
    if "CMAKE_GENERATOR:INTERNAL=Ninja" not in cache:
        raise ValueError("Selective shard builds require single-config Ninja")
    tool = ["ninja", "-C", str(build), "-t"]
    registry = subprocess.check_output(tool + ["targets", "all"], encoding="utf-8")
    outputs, executables = target_registry(registry, build)
    defaults = default_inputs(subprocess.check_output(tool + ["query", "all"], encoding="utf-8"))
    commands = declared_commands(build, config, command_file)
    plans = partition_build_targets(test_shards, commands, build, outputs, defaults, executables)
    return plans, executables
