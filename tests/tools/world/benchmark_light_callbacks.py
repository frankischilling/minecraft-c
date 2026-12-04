"""Run the changed-light benchmark and check the full nine-Chunk result."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

from benchmark_light_drain import author, require
import test_source_saving as saving


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('artifacts', type=Path)
    args = parser.parse_args()
    executable = args.executable.resolve(strict=True)
    args.artifacts.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix='changed-light-', dir=args.artifacts.resolve()))
    author(run, saving)
    print(run, flush=True)
    with (run / 'native.stdout').open('wb') as stdout, (run / 'native.stderr').open('wb') as stderr:
        subprocess.run([executable, run], cwd=run, stdout=stdout, stderr=stderr,
                       timeout=180, check=True)
    rows = [json.loads(line) for line in (run / 'native.stdout').read_text(encoding='utf-8').splitlines()
            if line.startswith('{')]
    require([row['sample'] for row in rows] == list(range(7)), 'seven ordered samples')
    expected = {'callbacks': 1536, 'trace': 'ff79ed401420ea83', 'before_planes': 'fcc45b030fe6983b',
                'after_planes': '7190a3529c46963b', 'gets': 43465, 'more': 0}
    for row in rows:
        require(all(row[k] == v for k, v in expected.items()), 'changed-light result or callback order')
        require(row['elapsed_ns'] > 0 and row['thread_cycles'] >= 0, 'native timing')
    print('All seven changed-light drains matched the reference.')


if __name__ == '__main__':
    main()
