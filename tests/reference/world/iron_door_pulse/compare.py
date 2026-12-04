"""Archive-free original/native Iron Door pulse comparison and rejection controls."""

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


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    value = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(value)
    return value


def rejected(call):
    try:
        call()
    except (ValueError, KeyError, TypeError):
        return 1
    raise ValueError('negative pulse control admitted')


def controls(finite):
    count = 0
    for mutate in (
        lambda v: v.pop(),
        lambda v: v[0].update(step=False),
        lambda v: v[0]['before'].update(time=False),
        lambda v: v[0]['before'].update(loaded=1),
        lambda v: v[0]['before'].update(selected_empty=1),
        lambda v: v[0]['before']['cells'][0].__setitem__(3, True),
        lambda v: v[0]['before']['world_random'].__setitem__(0, '0001000000000000'),
        lambda v: v[0]['before']['player_random'].__setitem__(1, 0),
        lambda v: v[0]['before'].update(extra=0),
        lambda v: v[1]['before']['cells'][0].__setitem__(3, 0),
    ):
        value = copy.deepcopy(finite['raw_runs'][0])
        mutate(value)
        count += rejected(lambda: P.raw_rows(value))
    captured = P.load(P.HERE / 'capture-receipt.json')
    for mutate in (
        lambda v: v.update(status='PASS'),
        lambda v: v.update(calls_per_vm=True),
        lambda v: v['ordinary'][0].update(exit=True),
        lambda v: v['debugger'][0].update(output_overflow=True),
        lambda v: v['input_after_sha256'].clear(),
        lambda v: v['helper_after_sha256'].clear(),
    ):
        value = copy.deepcopy(captured)
        mutate(value)
        count += rejected(lambda: P.receipt(value))
    pins = P.load(P.DOOR / 'source-pins.json')
    pins['classes'].update(P.load(P.HERE / 'source-pins.json')['classes'])
    for mutate in (
        lambda v: v.clear(),
        lambda v: v.append(copy.deepcopy(v[0])),
        lambda v: v[0].update(sha256='0' * 64),
    ):
        value = copy.deepcopy(finite['code_runs'][0])
        mutate(value)
        count += rejected(lambda: P.code_records(value, pins))
    native = copy.deepcopy(finite['rows'])
    for row in native:
        row['pc'] = 0
    P.compare(finite['rows'], native)
    for mutate in (
        lambda v: v.pop(),
        lambda v: v.reverse(),
        lambda v: v[0].update(step=False),
        lambda v: v[0].update(pc=True),
        lambda v: v[0].update(returned=1),
        lambda v: v[0].update(result=False),
        lambda v: v[0].update(exception='NATIVE'),
        lambda v: v[0].update(extra=0),
        lambda v: v[0]['after']['scheduled'][0].__setitem__(4, 21),
        lambda v: v[0]['after']['events'].reverse(),
        lambda v: v[0]['after']['events'][2].__setitem__(6, '00000000'),
        lambda v: v[0]['after']['cells'][1].__setitem__(4, 1),
        lambda v: v[6]['after']['world_random'].__setitem__(0, '0000000000000000'),
        lambda v: v[6]['after'].update(membership=1),
        lambda v: v[6]['after'].update(loaded=False),
        lambda v: v[3]['after'].update(time=20),
    ):
        value = copy.deepcopy(native)
        mutate(value)
        count += rejected(lambda: P.compare(finite['rows'], value))
    value = copy.deepcopy(finite['traces'][0][0])
    value['call'] = False
    count += rejected(lambda: P.trace(value, finite['raw_runs'][1][0]))
    value = copy.deepcopy(finite['traces'][0][0])
    value['events'][0]['sequence'] = False
    count += rejected(lambda: P.trace(value, finite['raw_runs'][1][0]))
    value = copy.deepcopy(finite['traces'][0][2])
    value['events'][0]['value']['arguments'] = [True]
    count += rejected(lambda: P.trace(value, finite['raw_runs'][1][2]))
    value = copy.deepcopy(finite['traces'][0][6])
    next(
        e['value']
        for e in value['events']
        if e['value']['kind'] == 'ENTRY'
        and P.key(e['value']['site']) == ('oi', 'a', '(Lfd;IIILjava/util/Random;)V')
    )['site']['descriptor'] = '(Lfd;IIILjava/lang/Object;)V'
    count += rejected(lambda: P.trace(value, finite['raw_runs'][1][6]))
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--work-dir', type=Path)
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    finite = P.read()
    negative = controls(finite)
    if args.self_test:
        P.need(args.executable is None and args.work_dir is None, 'self-test arguments')
        print('Iron Door pulse packet: eight calls, four VMs,', negative, 'negative controls')
        return
    P.need(
        args.executable is not None and args.work_dir is not None,
        'executable and work parent required',
    )
    exe = args.executable.resolve(strict=True)
    parent = args.work_dir.resolve()
    parent.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix='iron-door-pulse-', dir=parent))
    support = module(
        'pulse_native_resources', P.ROOT / 'tests/reference/client/player_statistics/support.py'
    )
    capture = module(
        'pulse_native_capture', P.ROOT / 'tests/reference/client/controller/capture.py'
    )
    resources = output / 'resources'
    support.resources_at(resources)
    game = output / 'game'
    game.mkdir()
    inputs = [
        exe,
        *[P.ROOT / n for n in (*P.ORIGINAL, *P.PROCESSING)],
        *[
            P.HERE / n
            for n in (
                'class-names.txt',
                'source-pins.json',
                'capture-receipt.json',
                'finite.json',
                'provenance.json',
            )
        ],
        *[p for p in sorted(resources.rglob('*')) if p.is_file()],
    ]

    def fingerprint(path):
        if path != exe:
            return P.digest(path)
        h = hashlib.sha256()
        with path.open('rb') as f:
            for block in iter(lambda: f.read(1024 * 1024), b''):
                h.update(block)
        return h.hexdigest()

    before = {str(p): fingerprint(p) for p in inputs}
    report = {
        'schema': 'IRON_DOOR_PULSE_COMPARISON_V1',
        'status': 'FAIL',
        'input_before_sha256': before,
        'negative_controls': negative,
    }
    try:
        rec = capture.capture(
            [str(exe), str(resources), str(game), str(P.HERE / 'profiles.tsv'), 'pulse'],
            output,
            'native',
            180,
            os.environ.copy(),
            game,
        )
        report['native'] = rec
        capture.require_success(rec, empty_stderr=True)
        prefix = 'IRON_DOOR_PULSE_NATIVE '
        rows = [
            P.loads(line[len(prefix) :])
            for line in (output / rec['stdout_file']).read_text(encoding='utf-8').splitlines()
            if line.startswith(prefix)
        ]
        P.compare(finite['rows'], rows)
        report.update(
            status='PASS',
            calls=8,
            scope=P.SCOPE
            + ' All declared before/after fields and complete ordered callback words compare exactly; normal diagnostic PCs remain unpaired.',
        )
    finally:
        report['input_after_sha256'] = {str(p): fingerprint(p) for p in inputs}
        unchanged = before == report['input_after_sha256']
        if not unchanged:
            report['status'] = 'FAIL'
        (output / 'comparison.json').write_text(
            json.dumps(report, indent=2) + '\n', encoding='utf-8', newline='\n'
        )
        P.need(unchanged, 'all executed comparison inputs unchanged')
    print(
        'Original/native Iron Door pulse: eight calls;',
        negative,
        'negative controls; report=' + str(output / 'comparison.json'),
    )


if __name__ == '__main__':
    main()
