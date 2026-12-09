"""Compare actual native Door bounds/CV/NW fields and vertex words to the JAR."""
import argparse
import importlib.util
import json
import os
from pathlib import Path
import re
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(value)
    return value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path, required=True)
    parser.add_argument('--work-dir', type=Path, required=True)
    args = parser.parse_args()
    c = module('door_native_capture', HERE.parent / 'controller/capture.py')
    p = module('door_native_inputs', ROOT / 'tests/tools/client/test_picking.py')
    provenance = json.loads((HERE / 'provenance.json').read_text())
    c.ensure(provenance['status'] == 'PASS' and provenance['profiles'] == 40 and
             provenance['ordinary_fresh_vms'] == 2, 'retained original cohort')
    c.ensure(all(c.digest(HERE / name) == value for name, value in provenance['files_sha256'].items()), 'retained product/input pins')
    expected = (HERE / 'selected.txt').read_text(encoding='ascii').splitlines()
    c.ensure(len(expected) == 40 and all(s.startswith('DOOR\t') for s in expected), 'complete original rows')
    executable = args.executable.resolve(strict=True)
    args.work_dir.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix='door-geometry-', dir=args.work_dir.resolve()))
    for name, data in p.RESOURCES.items():
        path = output / 'resources' / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    p.authored_world(output / 'world')
    inputs = [executable, *(HERE / name for name in provenance['files_sha256']), HERE / 'provenance.json', Path(__file__).resolve(),
              ROOT / 'tests/client/gameplay/door_geometry.c', ROOT / 'tests/client/world/test_picking.c',
              *sorted((ROOT / 'src/client/render/blocks').glob('*'))]
    before = {str(path): c.digest(path) for path in inputs if path.is_file()}
    report = dict(status='FAIL', inputs_before=before, original_profiles=40,
                  scope='Exact bounds, all primitive CV/NW fields and 11520 emitted words from 32 dispatch and 8 direct calls; buffer identities and own untouched backing checked on each side. No native query trace/GL/gameplay/performance claim.')
    try:
        receipt = c.capture([str(executable), str(output / 'resources'), str(output / 'world'),
                             str(HERE / 'profiles.txt')], output, 'native', 100, os.environ.copy(), output)
        report['capture'] = receipt
        c.require_success(receipt, empty_stderr=True)
        lines = (output / receipt['stdout_file']).read_text(encoding='ascii').splitlines()
        actual = [s for s in lines if s.startswith('DOOR\t')]
        report['actual_rows'] = actual
        report['mismatches'] = [dict(index=i, native=a, original=b) for i, (a, b) in enumerate(zip(actual, expected)) if a != b]
        c.ensure(actual == expected, 'native/original Door rows differ: ' + str(report['mismatches'][:1]))
        match = re.fullmatch(r'Source Door geometry: ([1-9][0-9]*) checks; 40 genuine World/NW calls and cleanup', lines[-1] if lines else '')
        c.ensure(match is not None, 'native calls and checked cleanup completed')
        report.update(status='PASS', checks=int(match[1]), exact_emitted_words=11520)
    finally:
        report['inputs_after'] = {path: c.digest(Path(path)) for path in before}
        (output / 'run.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
        c.ensure(before == report['inputs_after'], 'replay input changed')
    print('PASS: 40 exact original Door rows; ' + str(output / 'run.json'))


if __name__ == '__main__':
    main()
