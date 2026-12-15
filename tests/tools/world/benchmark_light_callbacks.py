"""Run the changed-light benchmark and check the full nine-Chunk result."""
import argparse
import json
from pathlib import Path
import statistics
import subprocess
import tempfile

from benchmark_light_drain import author, digest, inventory, require
import test_source_saving as saving


SCENARIOS = {
    'x-edge': ('ff79ed401420ea83', 'fcc45b030fe6983b', 43465),
    'z-edge': ('8294159b5b4ea883', '15e47e8499580f3b', 38351),
    'mixed-edges': ('3650f6137a95b843', '2bee433b9b7484bb', 42620),
}


def measure(executable, run, scenario):
    authored = author(run, saving)
    command = [executable, run]
    if scenario != 'x-edge':
        command.append(scenario)
    with (run / 'native.stdout').open('wb') as stdout, (run / 'native.stderr').open('wb') as stderr:
        subprocess.run(command, cwd=run, stdout=stdout, stderr=stderr, timeout=180, check=True)
    require((run / 'native.stderr').stat().st_size == 0, 'unexpected native diagnostics')
    after = inventory(run / 'world')
    require(set(after) == set(authored) | {'session.lock'} and
            all(after[key] == value for key, value in authored.items()) and
            after['session.lock']['bytes'] == 8, 'authored files changed')
    rows = [json.loads(line) for line in (run / 'native.stdout').read_text(encoding='utf-8').splitlines()
            if line.startswith('{')]
    require([row['sample'] for row in rows] == list(range(7)), 'seven ordered samples')
    trace, before, gets = SCENARIOS[scenario]
    expected = {'callbacks': 1536, 'trace': trace, 'before_planes': before,
                'after_planes': '7190a3529c46963b', 'gets': gets, 'more': 0}
    for row in rows:
        require(all(row[k] == v for k, v in expected.items()), 'changed-light result or callback order')
        require(row['elapsed_ns'] > 0 and row['thread_cycles'] >= 0, 'native timing')
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('artifacts', type=Path)
    parser.add_argument('--baseline', type=Path)
    parser.add_argument('--rounds', type=int, choices=range(1, 11), default=1)
    parser.add_argument('--scenario', choices=[*SCENARIOS, 'all'], default='x-edge')
    args = parser.parse_args()
    builds = {}
    if args.baseline:
        builds['before'] = args.baseline.resolve(strict=True)
    builds['after'] = args.executable.resolve(strict=True)
    args.artifacts.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix='changed-light-', dir=args.artifacts.resolve()))
    print(output, flush=True)
    scenarios = SCENARIOS if args.scenario == 'all' else [args.scenario]
    hashes = {label: digest(path) for label, path in builds.items()}
    results = []
    for scenario in scenarios:
        medians = {label: [] for label in builds}
        for index in range(args.rounds):
            for label in (reversed(builds) if index % 2 else builds):
                run = output / f'{scenario}-{index}-{label}'
                rows = measure(builds[label], run, scenario)
                results.append(dict(scenario=scenario, round=index, build=label, rows=rows))
                medians[label].append(statistics.median(row['elapsed_ns'] for row in rows))
        print(scenario, 'median ns', {k: statistics.median(v) for k, v in medians.items()})
    require(hashes == {label: digest(path) for label, path in builds.items()}, 'build changed')
    (output / 'report.json').write_text(
        json.dumps(dict(sha256=hashes, runs=results), indent=2) + '\n', encoding='utf-8')
    print(f'All {len(results) * 7} changed-light drains matched the reference.')


if __name__ == '__main__':
    main()
