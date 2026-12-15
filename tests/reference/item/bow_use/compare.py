"""Compare direct native Bow/ammo observations with the original finite packet."""
import argparse
import copy
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True
import packet as P
import observation as O


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec); spec.loader.exec_module(value)
    return value


def reject(call, message):
    try: call()
    except (ValueError, KeyError, TypeError): return 1
    raise ValueError('negative control admitted: ' + message)


def controls(finite):
    count = 0
    for mutate in (
        lambda v: v.pop(), lambda v: v[0].update(case=False), lambda v: v[0].update(call=False),
        lambda v: v[0]['before'].update(selected=True), lambda v: v[0]['before'].update(dirty=0),
        lambda v: v[0]['before']['item_random'].__setitem__(0, '0001000000000000'),
        lambda v: v[0]['before']['main'][0].update(bow=1), lambda v: v[0]['before']['main'][0]['value'].update(count=True),
        lambda v: v[0]['before'].update(extra=0), lambda v: v[15].update(exception_frames=[]),
    ):
        altered = copy.deepcopy(finite['raw_runs'][0]); mutate(altered)
        count += reject(lambda: O.raw_rows(altered), 'typed raw observation')
    captured = P.load(P.HERE / 'capture-receipt.json')
    for mutate in (
        lambda v: v.update(status='PASS'), lambda v: v.update(calls_per_vm=True),
        lambda v: v['ordinary'][0].update(exit=True), lambda v: v['ordinary'][0].update(output_overflow=True),
        lambda v: v['input_after_sha256'].pop(next(iter(v['input_after_sha256']))),
        lambda v: v['helper_after_sha256'].pop(next(iter(v['helper_after_sha256']))),
    ):
        altered = copy.deepcopy(captured); mutate(altered)
        count += reject(lambda: P.receipt(altered), 'capture preservation or completion')
    pins = P.load(P.HERE / 'source-pins.json')
    for mutate in (lambda v: v.pop(), lambda v: v.append(copy.deepcopy(v[0])), lambda v: v[0].update(sha256='0' * 64)):
        altered = copy.deepcopy(finite['code_runs'][0]); mutate(altered)
        # Removing the last code need not remove a required dependency, so
        # explicitly remove QZ for the missing-code control.
        if len(altered) + 1 == len(finite['code_runs'][0]): altered = [v for v in finite['code_runs'][0] if v['class'] != 'qz']
        count += reject(lambda: O.code_records(altered, pins), 'executing Code binding')
    native = copy.deepcopy(finite['rows'])
    for row in native:
        if row['pc'] is None: row['pc'] = 0
    O.compare(finite['rows'], native)
    for mutate in (
        lambda v: v.pop(), lambda v: v[0].update(case=False), lambda v: v[0].update(step=False),
        lambda v: v[0].update(returned=1), lambda v: v[0].update(pc=True), lambda v: v[0].update(extra=0),
        lambda v: v[1]['after']['ammo_one'].update(count=1), lambda v: v[1]['after'].update(inventory_same=1),
        lambda v: v[1]['after']['item_random'].__setitem__(0, '0000000000000000'),
        lambda v: v[1]['after']['sounds'][0].update(pitch='00000000'),
        lambda v: v[1]['after']['publications'][0].update(chunk_contains=False),
        lambda v: v[1]['after']['publications'][0]['arrow']['dimensions'].__setitem__(0, '00000000'),
        lambda v: v[1]['result'].update(same_input=False), lambda v: v[15].update(pc=55),
        lambda v: v[18].update(exception='IO'), lambda v: v[20].update(returned=False),
        lambda v: v[24]['after']['main'][0]['value'].update(count=0),
    ):
        altered = copy.deepcopy(native); mutate(altered)
        count += reject(lambda: O.compare(finite['rows'], altered), 'native state, identity or failure prefix')
    original_trace = finite['traces'][0][1]; original_row = finite['raw_runs'][1][1]
    for mutate in (
        lambda v: v['return_arrow']['random'].__setitem__(0, '0000000000000000'),
        lambda v: v['return_arrow']['motion'].__setitem__(0, '0000000000000000'),
        lambda v: v.update(call=False),
    ):
        altered = copy.deepcopy(original_trace); mutate(altered)
        count += reject(lambda: O.trace(altered, original_row), 'actual constructor stream and arithmetic')
    altered = copy.deepcopy(finite['traces'][0][15])
    frame = next(frame for event in altered['events'] if event['kind'] == 'EXCEPTION' for frame in event['frames'] if frame['class'] == 'qz')
    frame['pc'] = True
    count += reject(lambda: O.trace(altered, finite['raw_runs'][1][15]), 'typed actual exception frame PC')
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--work-dir', type=Path)
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    finite = P.read(); negatives = controls(finite)
    if args.self_test:
        P.need(args.executable is None and args.work_dir is None, 'self-test arguments')
        print('Original Bow packet: 28 calls, four VMs,', negatives, 'negative controls')
        return
    P.need(args.executable is not None and args.work_dir is not None, 'executable and isolated work parent required')
    executable = args.executable.resolve(strict=True)
    parent = args.work_dir.resolve(); parent.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix='bow-use-comparison-', dir=parent))
    support_path = P.ROOT / 'tests/reference/client/player_statistics/support.py'
    support = module('bow_native_resources', support_path)
    capture_path = P.SUPPORT['capture.py']; capture = module('bow_native_bounded_capture', capture_path)
    resources = output / 'resources'; support.resources_at(resources)
    game = output / 'game'; game.mkdir()
    inputs = [executable, support_path, capture_path, *P.SUPPORT.values(), *[P.HERE / n for n in (*P.ORIGINAL, *P.PROCESSING)],
              P.HERE / 'compare.py', P.HERE / 'provenance.json', P.HERE / 'capture-receipt.json', P.HERE / 'finite.json',
              *[p for p in sorted(resources.rglob('*')) if p.is_file()]]
    def fingerprint(path):
        if path != executable: return P.digest(path)
        result = hashlib.sha256()
        with path.open('rb') as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b''): result.update(block)
        return result.hexdigest()
    before = {str(path): fingerprint(path) for path in inputs}
    report = {'schema': 'BOW_USE_COMPARISON_V1', 'status': 'FAIL', 'input_before_sha256': before, 'negative_controls': negatives}
    try:
        receipt = capture.capture([str(executable), str(resources), str(game), str(P.HERE / 'profiles.tsv')], output, 'native', 180, os.environ.copy(), game)
        report['native'] = receipt; capture.require_success(receipt, empty_stderr=True)
        stdout = (output / receipt['stdout_file']).read_text(encoding='utf-8')
        actual = [O.loads(line[len('BOW_NATIVE '):]) for line in stdout.splitlines() if line.startswith('BOW_NATIVE ')]
        O.compare(finite['rows'], actual)
        report.update(status='PASS', calls=28, completed_calls=23, source_exception_prefixes=5,
                      scope='Exact direct QZ/IX selected inventory, identity, Player/Item/World Random, sounds, deterministic Arrow and insertion states plus five actual source exception caller prefixes. Gaussian-derived Arrow motion/angles, own constructor entropy, absolute IDs and normal diagnostic PCs remain unpaired. No controller, tick, GUI or natural gameplay qualification.')
    finally:
        report['input_after_sha256'] = {str(path): fingerprint(path) for path in inputs}
        unchanged = before == report['input_after_sha256']
        if not unchanged: report['status'] = 'FAIL'
        (output / 'comparison.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n')
        P.need(unchanged, 'all native comparison inputs stay unchanged')
    print('Original/native Bow: 28 calls, five exception prefixes,', negatives, 'negative controls; report=' + str(output / 'comparison.json'))


if __name__ == '__main__': main()
